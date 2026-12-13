# AGENTS.md

## Scope

These instructions apply to the entire repository. Keep this file accurate when the board profile,
pin wiring, hardware behavior, or library versions change.

## Project overview

This repository contains Arduino/ESP32 firmware that turns an Anycubic ACE Pro filament dryer into
a standalone dryer controlled by an ESP32-S3.

- Main sketch: `esp32-ace-pro-dryer.ino`
- Target board: `ESP32-S3-DevKitC-1`
- Firmware: Arduino ESP32 core 3.3.12
- Main hardware:
  - Anycubic ACE Pro version 1 (original ACE Pro) through USB CDC
  - SSD1306 128x64 OLED display
  - KY-040 rotary encoder
  - ESP32-S3 built-in RGB LED
- ACE Pro USB identity: VID `0x28E9`, PID `0x018A`
- ACE Pro CDC baud rate: `115200`
- The ACE 2 Pro has not been validated for this firmware.

## Mandatory safety and behavior rules

- Treat this as heater control firmware. Never change heat limits, drying parameters, power-up
  behavior, reboot behavior, or hardware behavior without explicit owner confirmation.
- Do not make changes that can cause continuous or excessive heating or stress the hardware.
- Preserve responsive, non-blocking firmware behavior. Do not add `delay()` to `loop()` or other
  event handlers. Keep slow operations incremental or on the dedicated ACE command task.
- Existing boot/setup delays may exist, but new runtime code must remain event-driven/non-blocking.
- USB exchange must stay on the `aceCmd` FreeRTOS task, not on `loop()`.
- Do not call `AceProClient` directly from UI or display code.
- Pin assignments are authoritative in `config.h`. Any pin change requires explicit owner
  confirmation, an update to `config.h`, wiring documentation, and manual hardware validation.
- Heating limits, drying temperatures/durations, `config.h`, `sketch.yaml`, board profile,
  library upgrades, and power-up/reboot behavior require explicit owner confirmation.
- Documentation-only changes and small behavior-preserving refactors are allowed without changing
  hardware configuration or runtime behavior.

## Read before editing

Read the relevant files before making changes:

- `esp32-ace-pro-dryer.ino`: setup, loop, page navigation, and callbacks
- `config.h`: pin mappings and defaults
- `sketch.yaml`: board FQBN and exact library versions
- `.github/workflows/compile.yml`: CI compile configuration
- `AceProClient.h/.cpp`: USB transport, frame protocol, and response parsing
- `AceProManager.h/.cpp`: reconnect/retry policy and UI-facing result storage
- `AceProJobManager.h/.cpp`: FreeRTOS command-job state machine
- `MainPage.cpp`, `SettingsPage.cpp`, `ProgramSelector.cpp`: user flow
- `README.md`: hardware, setup, remote logging, and command architecture

## Configuration and secrets

- Wi-Fi credentials belong in `config.secrets.h`, which is ignored by Git.
- `config.h` includes `config.secrets.h` when available; otherwise it provides empty placeholder
  Wi-Fi values.
- Never commit secrets, and do not add `config.secrets.h` to Git.
- `WIFI_SSID`, `WIFI_PASSWORD`, and `WIFI_HOSTNAME` are defined by the secret file or placeholders.

## Pin configuration

Current pins are defined in `config.h`:

- Encoder A/CLK: GPIO 4
- Encoder B/DT: GPIO 5
- Encoder switch: GPIO 6
- Encoder VCC: GPIO 7
- Display SDA: GPIO 8
- Display SCL: GPIO 9
- Display I2C address: `0x3C`
- USB D+: GPIO 20
- USB D-: GPIO 19
- RGB LED brightness: 128

Do not alter these values unless explicitly asked and confirmed.

## Board and dependencies

The default profile in `sketch.yaml` is `ESP32-S3-DevKitC-1`.

Exact dependencies:

- ESP32 Arduino core 3.3.12
- Adafruit SSD1306 2.5.17
- Adafruit GFX Library 1.13.0
- Adafruit BusIO 1.17.4
- ESP32RotaryEncoder 1.2.0
- EspUsbHost 2.10.2

Library versions and the board FQBN must remain synchronized with
`.github/workflows/compile.yml`. Changing either requires explicit owner confirmation and a CI
update.

## Coding style

- Use `#pragma once` for headers.
- Prefer `inline constexpr` constants.
- Use `F("...")` for constant strings passed to `Serial` or `Print`.
- Avoid dynamic allocation in tight loops. Prefer stack/static storage on the ESP32.
- Guard optional or noisy debug output when appropriate.
- Use existing class callbacks and state enums rather than introducing a second UI/job mechanism.
- Keep changes small and focused.
- Use unified diffs or small patch-style changes when describing a proposed edit.
- Preserve existing behavior unless the request clearly changes it.

## Architecture

### Main loop and pages

`loop()` updates the display spinner, remote logger, communication indicator, and active page.
Page state is mostly managed by `Page` subclasses and callback functions.

UI handlers queue ACE jobs and process completed results in `loop()`. The code is not safe to assume
that a request returns its result immediately.

### ACE Pro communication

`AceProClient` owns:

- USB CDC host setup and enumeration
- The ACE Pro frame protocol
- Method framing
- CRC validation
- JSON payload parsing

It has no reconnect responsibility. A missing ACE Pro returns `NOT_CONNECTED`, and the link remains
unchanged.

The protocol frame is:

- Header: `FF AA`
- Little-endian payload length
- JSON payload
- CRC16-MCRF4XX
- Terminator: `FE`

Each JSON request contains an incrementing request ID, a method, and params. The existing command
payload helpers generate this JSON. Response JSON is stored in `AceProClient::responsePayload`.

### ACE Pro manager

`AceProManager` coordinates:

- `AceProClient`
- `AceProJobManager`
- Reconnect/retry behavior
- Results returned to UI pages

`callWithReconnect()`:

1. Reopens/restarts USB if the link is down.
2. Sends the command.
3. If the command times out or disconnects, it reopens USB and retries once.
4. Releases the USB host after the command.

The manager intentionally releases the idle USB host after 1 second without activity. The ACE Pro
itself drops the USB link after roughly 3 seconds of inactivity.

### ACE job manager

`AceProJobManager` runs exactly one ACE job at a time on a FreeRTOS task named `aceCmd` at core
priority 1, stack size 8192.

Jobs:

- `NONE`
- `GET_DRYER_INFO`
- `DRYER_STATUS`
- `START_DRYING`
- `STOP_DRYING`

States:

- `IDLE`: another job may be requested
- `RUNNING`: a job is executing
- `RESULT_READY`: the result is waiting to be collected

Important: `take()` is required to consume a result and return the manager to `IDLE`.

If UI code does not call `take…()`, the job remains `RESULT_READY`. In that state,
`isCommandRunning()` is false, but later `request…()` calls are still rejected.

Call `take…()` on every loop pass, before code that starts another command.

### Adding a new ACE command

Use this complete four-layer sequence:

1. Add a method to `AceProClient`.
   - Use `sendAceProMethod(method, paramsJson, operation)` from existing command methods.
   - Pass `nullptr` for commands without params.
   - Parse and validate the JSON left in `responsePayload`.
   - Return `AceProClient::Error`.
   - Do not reconnect in this layer.

2. Add a value to `AceProJobManager::Job` and a matching `request()` case/log name.
   - Only one job may run.
   - Preserve `take()` as the transition back to `IDLE`.

3. Add storage and execution handling to `AceProManager`.
   - Store the typed result or success flag.
   - Handle the job in `_executeJob()`.
   - Run the client method through `callWithReconnect`.
   - Expose `request…()` and `take…()` APIs.
   - `take…()` must require the matching job and `RESULT_READY` state.

4. Wire the UI.
   - Queue the job from a button or event handler.
   - Collect the result in `loop()` on every pass.
   - Never call the client from `loop()` or a click callback.

Keep USB writes and responses out of the Arduino `loop()` thread.

## Dryer behavior

- Selecting `Start` calls `get_status` only. It does not start drying.
- A `Stop` button appears while the reported status says drying is active.
- While on the main page, the firmware requests `get_status` every 10 seconds if no command is
  running.
- The status is not considered valid unless all required fields and the complete frame are present.
- The status fields include current temperature, drying state, target temperature, target duration,
  remaining time, and fan speed.
- The ACE Pro can appear after boot. `AceProManager::setup()` permits setup success even when the
  device is initially absent.
- Communication state is shown in the status bar through `CommunicationIndicator`.

## Program profiles

Current profiles in `ProgramSelector.h`:

| Profile | Temperature | Duration |
|---|---:|---:|
| PLA | 45 C | 4 h |
| PLA+ | 45 C | 4 h |
| PETG | 50 C | 4 h |
| TPU | 55 C | 4 h |
| ABS/ASA | 55 C | 8 h |
| PA/PC | 55 C | 12 h |

The start command sends a duration in minutes and fan speed `50`.

Changing temperatures or durations is a heater-control behavior change and requires confirmation.

## Remote logging

- On setup, Wi-Fi connection is attempted asynchronously and the TCP telnet log server is brought up
  from `RemoteLogger::update()`.
- Remote logging listens on TCP port 23.
- Up to four clients are supported.
- Log lines are timestamped and sent to Serial first, then switch to the remote logger after setup
  requests logging to switch.
- The remote logger keeps the recent message history and includes reboot/panic console history for
  newly connected clients.
- Find the device IP from the Serial log, router DHCP list, or `<hostname>.local`.
- Use Raw/Telnet mode on port 23.

The Serial baud rate is `115200`.

## Reboot and panic logging

`RebootLog` stores recent panic/console output in RTC no-init memory and reports it after reboot.
It distinguishes crash reset reasons from normal reset reasons.

When changing setup or reboot behavior, preserve this diagnostic path and update remote logger setup
as needed.

## Display and input

- SSD1306 OLED: 128x64 pixels, I2C address `0x3C`, SDA GPIO 8, SCL GPIO 9.
- Default encoder range/step:
  - Initial range: 30-80
  - Step: 5
  - Circular values disabled
- Page-specific encoder boundaries are configured with `KnobManager::configure()`.
- Knob turn and click handlers are callbacks. UI pages consume pending events in `loop()`.

## Existing known pitfalls

- Do not assume I2C or USB devices are present.
- Do not leave the ACE job in `RESULT_READY`; always call `take…()` from `loop()`.
- Do not call slow USB methods from `loop()`.
- Avoid blocking waits in runtime UI handlers.
- One existing click handler in `SettingsPage` contains a waiting loop while a command is running.
  Treat this as legacy behavior, not an implementation pattern to copy.
- The project README warns against the `nc-gcode` VS Code extension for header syntax highlighting.
- The main sketch setup waits for Serial, but this boot-only delay should not be reused in runtime
  event handling.
- The remote logger and USB code use shared state/tasks and require care around mutexes, atomics,
  and task notifications.
- `config.h` secrets placeholders are empty, so Wi-Fi logging may fail until a local secrets file
  is created.

## Validation

There is no dedicated native/unit test suite in the repository. For firmware changes, use the
smallest applicable validation:

- Compile the default profile:
  `arduino-cli compile --profile ESP32-S3-DevKitC-1 esp32-ace-pro-dryer.ino`
- Or use the Arduino Maker Workshop build action for `ESP32-S3-DevKitC-1`.
- Review `.github/workflows/compile.yml` when board/library/build behavior changes.
- GitHub Actions runs compile and strict Arduino lint checks on push and pull request.
- For hardware-affecting changes, include manual checks in the PR:
  - boot and reboot behavior
  - USB enumeration and reconnection
  - OLED input/output
  - encoder turn/click behavior
  - Wi-Fi/remote logger behavior
  - ACE dryer status, start, and stop behavior

## Pull request requirements

- Explain the behavior change and affected hardware.
- Include a `How I tested` section.
- Include build results and any manual hardware checks performed.
- Document all pin, board, library, and wiring changes.
- Provide rollback/fallback instructions for behavior affecting heat or USB control.
- Never include Wi-Fi credentials or USB captures containing sensitive data.


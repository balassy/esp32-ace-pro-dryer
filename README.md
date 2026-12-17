# ESP32 ACE Pro Dryer

![Arduino](https://img.shields.io/badge/Arduino-00979D?logo=Arduino&logoColor=white) [![Build](https://github.com/balassy/esp32-ace-pro-dryer/actions/workflows/compile.yml/badge.svg)](https://github.com/balassy/esp32-ace-pro-dryer/actions/workflows/compile.yml)

Turn your Anycubic ACE Pro without modification into a standalone filament dryer with an ESP32.

Since I upgraded my ACE Pro to v2 the v1 was just collecting dust because v1 and v2 cannot work together. So I took an ESP32 and converted it into a standalone dryer. It uses the factory data cable, so there is no need to modify the ACE Pro.

![ESP32 ACE Pro Dryer photo](./photos/hero-with-screen.png)

## How it works

The Anycubic ACE Pro v1 uses a custom cable, but it communicates as an USB device with JSON packages. This device uses an ESP32 board as a USB host to get the ACE Pro's firmware data, current temperature and drying status, start and stop drying.

## Features

Click this link or the image below for YouTube video: https://youtu.be/XvzWjo61Yjg

[![Watch the video](./photos/youtube-screenshot.png)](https://www.youtube.com/embed/XvzWjo61Yjg)


### Main page

![ESP32 ACE Pro Dryer Main screen](./photos/main-page.jpg)

Header:
- In the upper left corner a keep alive indicator shows that the device is working, not frozen (the main `loop` updates it).
- In the middle the current status is shown.
- In the upper right corner an indicator shows when communication happens with the ACE Pro.

Middle:
- Left pane:
  - Heating indicator icon when drying.
  - Current temperature in Celsius reported by the ACE Pro.
  - Target temperature in Celsius  when drying.
  - Bar to show the progress to reach the target temperature.
- Right pane:
  - Remaining time from the heating program in minutes.
  - Elapsed time in percentage from the heating program.

Bottom:
- A primary button to Start and Stop the heating.
- A secondary button to show firmware and network info.

The Main page is updated in every 10 seconds by querying the status of the ACE Pro.

### Settings page

![ESP32 ACE Pro Dryer Settings screen](./photos/settings-page.jpg)

After you clicked the Start button on the Main screen you need to select the drying program. The program defines the temperature and the length of the drying cycle. The same programs are available that you can find in the Anycubic Slicer Next app.

### About page

![ESP32 ACE Pro Dryer About screen](./photos/about-page.jpg)

THe About page shows the type, firmware and boot firmware (in parenthesis) version reported by the ACE Pro.

The bottom line shows the mDNS name of this device and the last octet of its IP address (can be used for remote debugging).

### LED status indicator

The RGB led on the ESP32 board is used to indicate the following statuses:
- Blue: the device is waking up, configuring.
- Green: the ACE Pro is not drying (see the photo below).
- Red: the ACE Pro is drying.

The LED color is set based on the reponse from the ACE Pro.

The brightness of the LED can be set in the `config.h`.

![ESP32 ACE Pro Dryer LED status](./photos/led-status.jpg)

## Hardware 🪛

### Anycubic ACE Pro

> **This app was built with Anycubic ACE Pro version 1 (aka. Original ACE Pro), it was not tested with an ACE 2 Pro.**

The ACE Pro version 1 communicates as a USB CDC device at 115200 baud with `VID=0x28E9` and `PID=0x018A`.

Values returned by the `get_info` method:

```
Device model: Anycubic Color Engine Pro
Firmware: V1.3.863
Boot firmware: V1.0.1
```

### Cables

You need the original data cable that came with your ACE Pro and an USB-C power adapter.

### Components 🔩

- [ESP32-S3-DevKitC-1 microcontroller](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/index.html) (dual USB)
- SSD1306 0.96" OLED display module with 128×64 pixel resolution (GME12864-12)
- KY-040 rotary encoder (with resistors and retaining nut)
- [Molex Micro-Fit 3.0 right-angle header 4 pins in 2 rows (part number 43045-0400)](https://www.molex.com/en-us/products/part-detail/430450400)

### Wiring 🔌

Find detailed wiring and soldering instructions in the [Wiring folder](./Wiring/).

### 3D-printable case

Find the model of the 3D printable case with assembly instructions at https://www.printables.com/model/1955198/.

![ESP32 ACE Pro Dryer 3D printable case](./3D/esp32-ace-pro-dryer-case%20components.png)

The encoder knob is available separately: https://www.printables.com/model/1955086-ky-040-encoder-d-knob-full-length-cover


## Software 💻

### Getting Started 🚀

Install the [Arduino Maker Workshop](https://marketplace.visualstudio.com/items?itemName=TheLastOutpostWorkshop.arduino-maker-workshop) Visual Studio Code extension.

Install the following libraries:
- [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO)
- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)
- [Adafruit SSD1306](https://github.com/adafruit/Adafruit_SSD1306)
- [ESP32RotaryEncoder by Matthew Clark](https://github.com/MaffooClock/ESP32RotaryEncoder)
- [EspUsbHost by Tanaka Masayuki](https://github.com/tanakamasayuki/EspUsbHost)

The exact versions of these libraries used to create this code are visible in the [sketch.yaml](./sketch.yaml) file.

Make sure that the `nc-gcode` extension by `mietek` is not enabled, as it breaks the syntax highlighting for the `.h` header files.

### Configuration

The `config.h` contains the pin configuration and also some global settings, for example the brightness of the RGB led.

The `config.secrets.h` (not included in the repository) contains sensitive values, for example the WiFi configuration used for remote debugging.

### Remote logging

The device connects to the configured local Wi-Fi network and serves live log output to up to four TCP clients on port 23. Use a Telnet client like PuTTY to connect to it.

To connect to the WiFi put `WIFI_SSID` and `WIFI_PASSWORD` in the ignored `config.secrets.h` file; `config.h` uses empty placeholder values when that file is absent. 

The device advertises itself through mDNS using the name set in the `WIFI_HOSTNAME` value in `config.secrets.h` with the `.local` postfix. For example if `WIFI_HOSTNAME` is set to `ace` you can connect to `ace.local:23`. The DNS name is shown in the About page.

You can find the device's assigned IP address in your router's DHCP client list or in the About page. The About page shows only the last octet of the IP address, for example `(.56)` means `x.y.z.56` in your subnet.

## Acknowledgements

Besides the shared library authors huge thanks to the following projects that provided information about the communication protocol and the cable wiring:
- https://github.com/Jupsi/ACEPRO
- https://github.com/printers-for-people/ACEResearch/blob/main/PROTOCOL.md
- https://www.printables.com/model/1696414-snapmaker-u1-ace-pro-adapter-usb-c/remixes#preview.leRQp
- https://www.printables.com/model/1163780-anycubic-ace-pro-usb-a-adapter

The UI was created with the free version of [Lopaka](https://lopaka.app), the project is available here: https://lopaka.app/canvas/65042/125106

## About the author

This project is created and maintained by [György Balássy](https://www.linkedin.com/in/balassy).
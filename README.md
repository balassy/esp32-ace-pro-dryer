# ESP32 ACE Pro Dryer - Work in progress!

Turn your Anycubic ACE Pro into a standalone filament dryer with an ESP32.

![Arduino](https://img.shields.io/badge/Arduino-00979D?logo=Arduino&logoColor=white) [![Build](https://github.com/balassy/esp32-ace-pro-dryer/actions/workflows/compile.yml/badge.svg)](https://github.com/balassy/esp32-ace-pro-dryer/actions/workflows/compile.yml)

## How it works

The Anycubic ACE Pro v1 uses a custom cable, but it communicates as an USB device with JSON packages. This device uses an ESP32 board as a USB host to get the ACE Pro's firmware data, current temperature and drying status, start and stop drying.

## Usage

TBD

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

### Components 🔩

- [ESP32-S3-DevKitC-1 microcontroller](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/index.html) (dual USB)
- SSD1306 0.96" OLED display module with 128×64 pixel resolution (GME12864-12)
- KY-040 rotary encoder (with resistors)
- [Molex Micro-Fit 3.0 right-angle header 4 pins in 2 rows (part number 43045-0400)](https://www.molex.com/en-us/products/part-detail/430450400)

### Wiring 🔌

Find detailed wiring and soldering instructions in the [Wiring folder](./Wiring/).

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

Huge thanks to the following projects that provided information about the communication protocol and the cable wiring:
- https://github.com/Jupsi/ACEPRO
- https://github.com/printers-for-people/ACEResearch/blob/main/PROTOCOL.md
- https://www.printables.com/model/1696414-snapmaker-u1-ace-pro-adapter-usb-c/remixes#preview.leRQp
- https://www.printables.com/model/1163780-anycubic-ace-pro-usb-a-adapter

## About the author

This project is created and maintained by [György Balássy](https://www.linkedin.com/in/balassy).
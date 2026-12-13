# Wiring

The pin configuration is defined in the [config.h](./../config.h) file.

![Wiring](./Wiring.png)

# Micro-Fit Connector Wiring

![Connector Wiring](./Connector-Wiring.png)

# Pin Headers

THe case is designed so the display and the encoder can fit with pin headers, so th edevice can be easily assembled and disassembled. 

But the ESP32 board must be added without pin headers and the wires must be soldered from top. This is because this type of board does not have mounting holes and I did not want to add a PCB just for mounting the board.

# Fritzing Part Sources

- KY-040 Encoder: https://forum.fritzing.org/t/ky-040-rotary-encoder-breakout-board-part/11073
- SSD1306 0.96" 128×64 pixel OLED Display: https://forum.fritzing.org/t/oled-128x64-i2c-monochrome-display-ssd1306-created/1202/17
- ESP32-DevKitC-1 Board: https://forum.fritzing.org/t/esp32-s3-devkitc-1-n8r8/22738/3

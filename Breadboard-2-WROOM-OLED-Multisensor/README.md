# Breadboard 2 – OLED multisensor

[Lab 5 setup and automation](../README.md) · [Firmware](src/main.c) · [Light calculations](src/light.h)

The three modules share an I²C bus. Follow the labels on each breakout.

| Module | VCC | Ground | SDA | SCL | Address |
| --- | --- | --- | --- | --- | --- |
| BME280 | 3V3 | GND | GPIO23 | GPIO22 | `0x76` or `0x77` |
| TSL2561 | 3V3 | GND | GPIO23 | GPIO22 | `0x39`, `0x29` or `0x49` |
| SSD1306 OLED 128×64 | 3V3 | GND | GPIO23 | GPIO22 | `0x3C` or `0x3D` |

## Read the display

The serial monitor lists detected addresses and prints a status for each module at startup. The OLED refreshes about every two seconds. **WIFI CONNECTED** means the board joined the network. **RAINMAKER ONLINE** means it also connected to the RainMaker message broker. Valid readings go to the app about every 15 seconds while online.

**LIGHT** shows lux. **LEVEL** shows the whole percentage sent to RainMaker as **Light intensity**. Full scale is 2048 lux. The calculation rounds down.

| Light | Level | Above 25%? |
| --- | --- | --- |
| 512–532 lux | 25% | No |
| 533 lux | 26% | Yes |
| 2048 lux or more, within sensor range | 100% | Yes |

If the display shows **LIGHT OVER RANGE**, move the flashlight farther away. Dashes mean the reading is unavailable. Invalid readings are skipped, so the app may keep its previous value. If a module is missing at startup, disconnect power before checking the wires and then restart the board.

The [Bosch BME280 driver](src/bosch/) includes its [license](src/bosch/LICENSE).

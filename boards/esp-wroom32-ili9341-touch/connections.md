# ESP32 DevKitC + 2.4" ILI9341 TFT (XPT2046 touch) — Wiring Guide

Bruce firmware port for a classic ESP32 DevKitC (WROOM-32) wired to a generic
2.4"–2.8" ILI9341 240x320 SPI TFT module with XPT2046 resistive touch
(e.g. the common "2.4in TFT SPI 240x320 v1.3" module).

## Display (ILI9341)

| Display pin | DevKitC pin | Note |
|---|---|---|
| VCC | **3V3** | Do **not** use 5V |
| GND | GND | |
| SCK / SCL | **18** | VSPI CLK |
| SDI / MOSI (SDA) | **23** | VSPI MOSI |
| SDO / MISO | **19** | VSPI MISO |
| CS | **17** | |
| DC / RS | **16** | |
| RES / RST | **5** | |
| BL / LED | **32** | Backlight, PWM dimming |

## Touch (XPT2046, same SPI bus)

| Touch pin | DevKitC pin |
|---|---|
| T_CLK | **18** |
| T_DIN | **23** |
| T_DO | **19** |
| T_CS | **4** |
| T_IRQ | not connected |

On modules where the touch pins share the display header (SCK/SDI/SDO used by
both), just tie the touch CS pin (4) to T_CS; the bus lines are already shared.

## Modules

| Module | DevKitC pin(s) |
|---|---|
| SD card CS | **13** (SCK/MISO/MOSI shared with display) |
| CC1101 CS / GDO0 | **14** / **27** (SPI shared) |
| NEO-6M GPS | module TX → **26**, module RX → **25** (9600 baud) |
| I2C (PN532 etc.) | SDA **21**, SCL **22** |
| IR | TX **2**, RX **34** |
| RC522/NRF24 | SPI shared; CS 15 (NRF24 CE 27) |

All module pins can be re-mapped at runtime in **Config > Set Device pins**.

## UI

- Touch screen (calibration runs on first boot)
- BOOT button (GPIO 0): short = Next, double short = Prev, long = Select,
  extra long = Esc

## Flashing

See FLASHING.md. Summary: `esptool --port <port> erase-flash` then
`esptool --port <port> --baud 921600 write-flash 0x0 <factory.bin>`.
The DevKitC's USB-serial (CP210x/CH340) usually shows up as `/dev/ttyUSB0`;
the factory bin includes bootloader + partitions + app.

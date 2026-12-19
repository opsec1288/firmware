# ESP32-C6 dev kit + ST7796 4" 480x320 TFT — wiring guide

Board env for any ESP32-C6 dev kit (ESP32-C6-DevKitC-1 and clones) wired to a
4.0" 480x320 SPI TFT module with the ST7796S driver and XPT2046 resistive touch
(Hosyond MSP4022 / Elecrow MSP4021 and similar). Driver chips on those modules:

- Display: **ST7796S**, 4-wire SPI
- Touch: **XPT2046**, resistive, separate CS on the same SPI bus
- microSD slot on the module shares the same bus (a separate SD module works too)

## Environments

| Env | Flash | Use for |
|---|---|---|
| `esp32c6-st7796` | 8 MB | Genuine ESP32-C6-DevKitC-1 (WROOM-1-N8) |
| `esp32c6-st7796-4mb` | 4 MB | Clones with WROOM-1-N4 |

Check the module shield marking (`N4`/`N8`) or run `esptool.py flash_id`.
A 4 MB build always runs on an 8 MB board; the reverse will not fit.

## Wiring

### Display (Hosyond 4" MSP4022 header)

| Module pin | ESP32-C6 GPIO | Notes |
|---|---|---|
| VCC | 3V3 (or 5V) | Module has its own regulator |
| GND | GND | |
| CS | **18** | TFT chip select |
| RESET | **5** | |
| DC/RS | **4** | |
| SDI (MOSI) | **19** | |
| SCK | **21** | |
| LED | **23** | Backlight (PWM dimming); compact dev kits without GPIO 14 |
| SDO (MISO) | **20** | |

### Touch (XPT2046, same SPI bus)

| Module pin | ESP32-C6 GPIO |
|---|---|
| T_CLK | **21** |
| T_CS | **1** |
| T_DIN | **19** |
| T_DO | **20** |
| T_IRQ | leave unconnected |

### microSD (module slot or separate SD card module, same SPI bus)

| Module pin | ESP32-C6 GPIO |
|---|---|
| SD_CS | **15** |
| SD_MOSI | **19** |
| SD_MISO | **20** |
| SD_SCK | **21** |

### CC1101 (sub-GHz, same SPI bus)

| CC1101 pin | ESP32-C6 GPIO |
|---|---|
| SCK | **21** |
| MISO (SO) | **20** |
| MOSI (SI) | **19** |
| CSN | **10** |
| GDO0 | **11** |
| GDO2 | — (not used) |
| VCC | 3V3 |

### NEO-6M GPS (UART)

| NEO-6M pin | ESP32-C6 GPIO |
|---|---|
| TX | **6** (ESP RX) |
| RX | **7** (ESP TX) |
| VCC | 5V or 3V3 |

### Other defaults (all re-mappable in Config > Set Device pins)

| Device | Pins |
|---|---|
| I2C (PN532, etc.) | SDA **23**, SCL **22** |
| NRF24 | sck 21, miso 20, mosi 19, CS **10**, CE **11** (shares CS/GDO0 with CC1101 — use one at a time) |
| W5500 | sck 21, miso 20, mosi 19, CS **10**, INT **11** |
| IR / one-pin RF | GPIO **0** / **3** |
| Serial (Flipper) / CH9329 BadUSB | RX **2**, TX **3** |
| BOOT button | GPIO **9** (onboard) |
| RGB LED (8 MB env) | GPIO **8** (onboard, DevKitC-1) |

## Notes

- **GPIO12/13 are the native USB port** and GPIO16/17 go to the USB-UART bridge —
  keep them free.
- The C6 has no USB-OTG peripheral, so there is no native BadUSB; use a CH9329
  on the serial pins for USB-HID.
- The single BOOT button drives the UI (short = Next, double = Prev,
  long = OK, extra long = Esc) — the touchscreen is the main input.
- On first boot run Config > Touchscreen > Calibrate for the resistive panel.
- If colors look swapped (red/blue), add `-DTFT_RGB_ORDER=TFT_BGR` to the env's
  build_flags. If the image is mirrored, try `-DTFT_INVERSION_ON` or a different
  `ROTATION`.
- If your kit has no native-USB port wired (bridge only), set
  `-DARDUINO_USB_CDC_ON_BOOT=0` so serial logs go to the bridge port.

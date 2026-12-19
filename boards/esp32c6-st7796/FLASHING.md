# Flashing Bruce on the ESP32-C6 + ST7796 4" TFT board

Two firmware variants exist — flash the one that matches your board's flash chip:

| Firmware | For | Flash usage |
|---|---|---|
| `esp32c6-st7796` | 8 MB flash (genuine ESP32-C6-DevKitC-1 / WROOM-1-**N8**) | ~48 % |
| `esp32c6-st7796-4mb` | 4 MB flash (WROOM-1-**N4** clones) | ~92 % |

A 4 MB build always fits an 8 MB board; the reverse does not. If unsure, run
`esptool.py flash_id` (see below) and look for `Detected flash size`.

Wiring for the display, touch, SD card, CC1101 and NEO-6M GPS is in
[`connections.md`](connections.md) in this folder.

## 0. One-time setup (Parrot OS / Debian / Ubuntu)

```bash
# esptool (any of these)
sudo apt install esptool           # or:
python3 -m pip install esptool

# Full toolchain if you want to build from source (optional — prebuilt .bin files exist)
python3 -m pip install platformio
```

Plug the board in with a **data** USB cable and find the serial port:

```bash
ls /dev/ttyUSB* /dev/ttyACM*
# usually /dev/ttyUSB0 (CH340/N340 bridge on genuine DevKitC-1) or /dev/ttyACM0
dmesg | tail        # shows which device just appeared
```

If you get "permission denied" on the port:

```bash
sudo usermod -a -G dialout $USER   # then log out and back in
```

## 1. Flash with esptool (recommended, uses the prebuilt image)

Grab the prebuilt image for your board:

- 8 MB board → `bruce_esp32c6_st7796_8mb_factory.bin`
- 4 MB board → `bruce_esp32c6_st7796_4mb_factory.bin`

The `*_factory.bin` file is a complete image (bootloader + partition table +
app) and goes to offset `0x0`:

```bash
# 1) check the flash size if unsure which image to use (8MB or 4MB)
esptool --port /dev/ttyACM0 flash-id

# 2) wipe old firmware/partitions (recommended for a clean start)
esptool --port /dev/ttyACM0 erase-flash

# 3) flash the image at 0x0
esptool --port /dev/ttyACM0 --baud 921600 \
    write-flash 0x0 bruce_esp32c6_st7796_8mb_factory.bin

# 4) watch the boot log (CTRL+] to exit)
python3 -m serial.tools.miniterm /dev/ttyACM0 115200
```

Note for esptool v5+ (2025+): `--port`, `--baud` and `--chip` are **global**
options and must come BEFORE the subcommand (`esptool --port X erase-flash`),
not after it. The old spelling `esptool.py erase_flash --port X` no longer
works. Subcommands use dashes too (`erase-flash`, `write-flash`).

If `esptool` can't connect (`Connecting........_____.....` then fails):

1. Hold the **BOOT** button on the dev kit.
2. Press and release **RST** (or unplug/replug USB) while keeping BOOT held.
3. Wait for esptool to say `Connecting`, then release BOOT.

Most DevKitC-1 boards auto-enter download mode, so you normally don't need this.

### Flashing the three parts separately (equivalent)

```bash
esptool.py --chip esp32c6 --port /dev/ttyUSB0 --baud 921600 write_flash \
    0x0 bootloader.bin \
    0x8000 partitions.bin \
    0x10000 firmware.bin
```

Use the `bootloader.bin`, `partitions.bin`, `firmware.bin` from the matching
build folder (`.pio/build/esp32c6-st7796/` or `.pio/build/esp32c6-st7796-4mb/`).

## 2. Flash with PlatformIO (if you cloned the repo)

```bash
git clone https://github.com/<your-fork>/firmware.git
cd firmware
pio run -e esp32c6-st7796 -t upload          # 8 MB board
pio run -e esp32c6-st7796-4mb -t upload      # 4 MB board
```

If the port isn't picked up automatically:

```bash
pio run -e esp32c6-st7796 -t upload --upload-port /dev/ttyUSB0
```

Same BOOT-button trick applies if it won't enter download mode.

## 3. First boot checklist

- The Bruce splash/menu should appear on the 4" TFT within ~10 s.
- If the display is blank: check wiring, especially TFT_BL (GPIO14 backlight).
- If colors look swapped (red/blue), the panel is BGR — tell Bruce in
  *Settings → Brightness & Colors* or change `-DTFT_BGR`/color order in the ini.
- The XPT2046 touch asks for a one-time calibration on first boot; tap the
  corners as instructed. Recalibrate via *Settings* if taps drift.
- Navigation without touch: BOOT button = short press Next, double press Prev,
  long press Select, extra-long press Back.
- Serial console is UART0 (GPIO16/17) at 115200 baud — the dev kit's USB port
  is bridged to it, so `miniterm`/`screen` on the same port shows Bruce's log.

## 4. Module wiring reminders

See [`connections.md`](connections.md). Quick version:

| Module | Bus | Notes |
|---|---|---|
| SD card | shared SPI (SCK 21 / MISO 20 / MOSI 19), CS = GPIO15 | module must be 3.3 V |
| CC1101 | same SPI, CS = GPIO10, GDO0 = GPIO11 | Sub-GHz TX/RX, `SmartRC-CC1101` driver is included |
| NEO-6M GPS | UART1: GPS TX → GPIO6 (Bruce RX), GPS RX ← GPIO7 (Bruce TX) | 9600→38400 baud auto; TinyGPSPlus |

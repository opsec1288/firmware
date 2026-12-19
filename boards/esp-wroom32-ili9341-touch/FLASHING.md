# Flashing — ESP32 DevKitC + ILI9341 touch

Target: classic ESP32 DevKitC (WROOM-32, 4MB flash).

## From the Arduino/PlatformIO source

```
pio run -e esp-wroom32-ili9341-touch
```

Factory image (bootloader + partition table + app, flash at 0x0):
`.pio/build/esp-wroom32-ili9341-touch/firmware.factory.bin`

## esptool (v4 and v5 syntax)

```
# Hold BOOT if needed until "Connecting..." starts, then release
esptool --port /dev/ttyUSB0 flash-id          # confirm chip + 4MB flash
esptool --port /dev/ttyUSB0 erase-flash
esptool --port /dev/ttyUSB0 --baud 921600 write-flash 0x0 firmware.factory.bin
```

Notes:

- The DevKitC's USB-serial chip (CP2102/CH340) is usually `/dev/ttyUSB0`.
  On boards with native USB it is `/dev/ttyACM0`.
- If esptool says "Connecting....____" forever: hold the BOOT button,
  start the command, release once it connects.
- Serial monitor: 115200 baud.
- The image is built for 4MB flash; it also runs on 8MB/16MB boards
  (unused flash is simply not used).

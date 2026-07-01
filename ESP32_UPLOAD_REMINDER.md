# ⚠️ ESP32 Upload Reminder

## Before EVERY upload — do this sequence:

```
Step 1: Hold [BOOT] button (don't release)
Step 2: Press & release [EN/RST] button (while still holding BOOT)
Step 3: Release [BOOT] button
Step 4: Approve the upload command immediately
```

## Why?
This ESP32 DevKit does NOT have an auto-reset circuit.
The chip must be manually put into **download/bootloader mode** before flashing.

## Board Info
- Chip:  ESP32-D0WD-V3 (revision v3.1)
- Port:  COM3
- MAC:   e4:65:b8:20:2f:60
- Flash: 4MB

## Upload Command (esptool manual flash)
```powershell
& "C:\Users\Manibharathy\AppData\Local\Arduino15\packages\esp32\tools\esptool_py\5.3.0\esptool.exe" `
  --chip esp32 --port COM3 --baud 460800 `
  --before no-reset --after hard-reset write-flash -z `
  --flash-mode dio --flash-freq 80m --flash-size 4MB `
  0x1000  "e:\Project-I\<SKETCH>\build\<SKETCH>.ino.bootloader.bin" `
  0x8000  "e:\Project-I\<SKETCH>\build\<SKETCH>.ino.partitions.bin" `
  0xe000  "C:\Users\Manibharathy\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.3.10\tools\partitions\boot_app0.bin" `
  0x10000 "e:\Project-I\<SKETCH>\build\<SKETCH>.ino.bin"
```

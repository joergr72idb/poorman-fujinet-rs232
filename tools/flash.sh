#!/bin/bash
# The finished firmware onto the board, over its USB socket marked UART or COM.
# Overwrites bootloader, partition table, firmware and file system. The nvs and update areas and what lies behind
# the firmware stay, so old settings can survive: see "Install the firmware" in the README. Afterwards: tools/wifi.sh.
#
#   tools/flash.sh [PORT] [BOARD]   PORT defaults to /dev/ttyACM0 (macOS: /dev/cu.usbmodem...)
#                                   BOARD: freenove (default, firmware/bin/) or s3 (firmware/bin-s3/: wired as the
#                                   official FujiNet RS232 S3, UART TX 42, RX 41). The file system is the same for both.
set -e
. "$(dirname "$0")/env.sh"
case "${2:-freenove}" in
    freenove) F="$R/firmware/bin" ;;
    s3)       F="$R/firmware/bin-s3" ;;
    *) echo "unknown board: $2 (freenove or s3)"; exit 1 ;;
esac
esp write_flash 0x0 "$F/bootloader.bin" 0x8000 "$F/partitions.bin" 0x10000 "$F/firmware.bin" 0xA70000 "$R/firmware/bin/littlefs.bin"
echo "done. Next: tools/wifi.sh"

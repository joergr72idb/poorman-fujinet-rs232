#!/bin/bash
# The finished firmware (firmware/bin/) onto the Freenove board, over its USB socket marked UART or COM.
# Overwrites bootloader, partition table, firmware and file system. The nvs and update areas and what lies behind
# the firmware stay, so old settings can survive: see "Install the firmware" in the README. Afterwards: tools/wifi.sh.
#
#   tools/flash.sh [PORT]       PORT defaults to /dev/ttyACM0 (macOS: /dev/cu.usbmodem...)
set -e
. "$(dirname "$0")/env.sh"
F="$R/firmware/bin"
esp write_flash 0x0 "$F/bootloader.bin" 0x8000 "$F/partitions.bin" 0x10000 "$F/firmware.bin" 0xA70000 "$F/littlefs.bin"
echo "done. Next: tools/wifi.sh"

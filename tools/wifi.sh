#!/bin/bash
# The Wi-Fi network for the FujiNet, over the same USB socket as tools/flash.sh.
# Asks for the name and the password; they go onto the board only, the working copy is deleted at the end.
# It writes the board's file system (web interface and settings) anew: settings made on the web page are lost.
#
#   tools/wifi.sh [PORT]        PORT defaults to /dev/ttyACM0
#
# The ESP32 only knows 2.4 GHz networks.
set -e
. "$(dirname "$0")/env.sh"
export PLATFORMIO_CORE_DIR="${PLATFORMIO_CORE_DIR:-$B/platformio}"
MK="$PLATFORMIO_CORE_DIR/packages/tool-mklittlefs/mklittlefs"
if [ ! -x "$MK" ]; then
    echo "first run: getting mklittlefs"
    [ -x "$B/venv/bin/pio" ] || { python3 -m venv "$B/venv"; "$B/venv/bin/pip" install -q platformio; }
    "$B/venv/bin/pio" pkg install -g -t "platformio/tool-mklittlefs@1.203.210628" > /dev/null
fi
IFS= read -r -p "Wi-Fi name (2.4 GHz): " SSID
IFS= read -r -s -p "Password (not shown): " PASS; echo
[ -n "$SSID" ] || { echo "no name, nothing written"; exit 1; }
umask 077; W="$(mktemp -d "$B/wifi.XXXXXX")"; trap 'rm -r -- "$W"' EXIT
FS=(-s $((5696*1024)) -p 256 -b 4096)
"$MK" -u "$W/data" "${FS[@]}" "$R/firmware/bin/littlefs.bin" > /dev/null
{ tr -d '\r' < "$R/firmware/fnconfig.ini"
  printf '\n[WiFi]\nenabled=1\nSSID=%s\npassphrase=%s\n' "$SSID" "$PASS"; } > "$W/data/fnconfig.ini"
"$MK" -c "$W/data" "${FS[@]}" "$W/fs.bin" > /dev/null
esp write_flash 0xA70000 "$W/fs.bin" > "$W/log" 2>&1 || { tail -n 5 "$W/log"; exit 1; }
grep -q "Hash of data verified" "$W/log" && echo "written and checked: the FujiNet starts again and joins \"$SSID\""

#!/bin/sh
# The firmware from source: fujinet-firmware at the tested revision plus the patch.
# Only needed to change something: bin/ and bin-s3/ have the finished files. Needs git and python3;
# PlatformIO and the ESP32 tools (more than a gigabyte) are downloaded into build/.
#
#   firmware/build.sh [BOARD]   freenove (default) -> firmware/bin/: the Freenove ESP32-S3-WROOM (CAM) board
#                               s3                 -> firmware/bin-s3/: an ESP32-S3 board wired as the official
#                                                     FujiNet RS232 S3 (UART TX 42, RX 41, SD 21/13/11/10)
set -e
D="$(cd "$(dirname "$0")" && pwd)"; B="$D/../build"; F="$B/fujinet-firmware"
REV=488e9f32918f2a6bc3b3187af4ea1aa16b088176
case "${1:-freenove}" in
    freenove) ENV=fujinet-rs232-freenove;     SDK=fujiversal-rs232; OUT="$D/bin" ;;
    s3)       ENV=fujinet-rs232-s3-poorman;   SDK=fujinet-rs232-s3; OUT="$D/bin-s3" ;;
    *) echo "unknown board: $1 (freenove or s3)"; exit 1 ;;
esac
mkdir -p "$B"; B="$(cd "$B" && pwd)"
export PLATFORMIO_CORE_DIR="${PLATFORMIO_CORE_DIR:-$B/platformio}"
if [ ! -d "$F" ]; then
    git clone -q https://github.com/FujiNetWIFI/fujinet-firmware.git "$F"
    git -C "$F" checkout -q "$REV"
    git -C "$F" apply "$D/fujinet-firmware-rs232.patch"
fi
[ -f "$F/build-platforms/platformio-$ENV.ini" ] || {
    echo "build/fujinet-firmware has an older patch: delete that folder and run this again"; exit 1; }
# The PSRAM of an N16R8 is octal. Without a settings file the build takes quad, and the board restarts for ever.
[ -f "$F/sdkconfig.$ENV" ] || cp "$F/sdkconfig.$SDK" "$F/sdkconfig.$ENV"
[ -x "$B/venv/bin/pio" ] || { python3 -m venv "$B/venv"; "$B/venv/bin/pip" install -q platformio; }
export PATH="$PLATFORMIO_CORE_DIR/penv/bin:$B/venv/bin:$PATH"
cd "$F"
grep -qsx "build_board *= *$ENV" platformio.local.ini || ./build.sh -y -s "$ENV"
./build.sh -b
mkdir -p "$OUT"
cp .pio/build/$ENV/firmware.bin .pio/build/$ENV/bootloader.bin .pio/build/$ENV/partitions.bin "$OUT/"
echo "new: $OUT/firmware.bin, bootloader.bin, partitions.bin (littlefs.bin, the web interface, stays in firmware/bin/)"

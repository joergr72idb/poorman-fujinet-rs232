#!/bin/sh
# The firmware from source -> firmware/bin/: fujinet-firmware at the tested revision plus the patch.
# Only needed to change something: firmware/bin/ has the finished files. Needs git and python3;
# PlatformIO and the ESP32 tools (more than a gigabyte) are downloaded into build/.
set -e
D="$(cd "$(dirname "$0")" && pwd)"; B="$D/../build"; F="$B/fujinet-firmware"
REV=488e9f32918f2a6bc3b3187af4ea1aa16b088176
ENV=fujinet-rs232-freenove
mkdir -p "$B"; B="$(cd "$B" && pwd)"
export PLATFORMIO_CORE_DIR="${PLATFORMIO_CORE_DIR:-$B/platformio}"
if [ ! -d "$F" ]; then
    git clone -q https://github.com/FujiNetWIFI/fujinet-firmware.git "$F"
    git -C "$F" checkout -q "$REV"
    git -C "$F" apply "$D/fujinet-firmware-rs232-freenove.patch"
    # The PSRAM of an N16R8 is octal. Without a settings file the build takes quad, and the board restarts for ever.
    cp "$F/sdkconfig.fujiversal-rs232" "$F/sdkconfig.$ENV"
fi
[ -x "$B/venv/bin/pio" ] || { python3 -m venv "$B/venv"; "$B/venv/bin/pip" install -q platformio; }
export PATH="$PLATFORMIO_CORE_DIR/penv/bin:$B/venv/bin:$PATH"
cd "$F"
grep -qsx "build_board *= *$ENV" platformio.local.ini || ./build.sh -y -s "$ENV"
./build.sh -b
cp .pio/build/$ENV/firmware.bin .pio/build/$ENV/bootloader.bin .pio/build/$ENV/partitions.bin "$D/bin/"
echo "new: firmware/bin/firmware.bin, bootloader.bin, partitions.bin (littlefs.bin, the web interface, stays)"

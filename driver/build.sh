#!/bin/sh
# FUJINET.SYS from source: fujinet-rs232 at the tested revision plus the patch -> driver/FUJINET.SYS
# Needs git, make and Open Watcom v2 for DOS targets, with WATCOM set and its tools on the PATH.
set -e
D="$(cd "$(dirname "$0")" && pwd)"; W="$D/../build/fujinet-rs232"
REV=590bdb92fcd4ddd35049bb000a7c4e778351e9cc
[ -n "$WATCOM" ] || { echo "WATCOM is not set (the folder of Open Watcom v2)"; exit 1; }
export INCLUDE="${INCLUDE:-$WATCOM/h}"
if [ ! -d "$W" ]; then
    mkdir -p "$D/../build"
    git clone -q https://github.com/FujiNetWIFI/fujinet-rs232.git "$W"
    git -C "$W" checkout -q "$REV"
    git -C "$W" apply "$D/fujinet-sys-junk-before-reply.patch"
fi
make -C "$W/sys"
cp "$W/sys/fujinet.sys" "$D/FUJINET.SYS"
ls -l "$D/FUJINET.SYS"

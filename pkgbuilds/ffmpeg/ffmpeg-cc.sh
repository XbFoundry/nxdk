#!/usr/bin/env sh
set -eu

port=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
link=1
for argument in "$@"; do
    case $argument in
        -c|-E|-S|-M|-MM) link=0 ;;
    esac
done

if [ "$link" -eq 1 ]; then
    set -- "$@" -Wl,-entry:main,-subsystem:windows \
        "$NXDK_DIR/lib/libpdclib.lib" "$NXDK_DIR/lib/libxboxrt.lib" \
        "$NXDK_DIR/lib/libwinapi.lib" "$NXDK_DIR/lib/libnxdk_hal.lib" \
        "$NXDK_DIR/lib/xboxkrnl/libxboxkrnl.lib"
fi

exec nxdk-cc -fuse-ld=lld -U_WIN32 -UWIN32 -I"$port" -include "$port/compat.h" "$@"

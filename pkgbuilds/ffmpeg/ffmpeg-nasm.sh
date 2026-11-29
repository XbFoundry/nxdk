#!/usr/bin/env sh
# Assemble FFmpeg's optimized x86 code into Xbox-compatible objects.
set -eu

# FFmpeg's --target-os=none selects ELF. Put -f win32 after its arguments
# so NASM emits 32-bit COFF objects for the Xbox linker.
exec nasm "$@" -f win32

#!/usr/bin/env sh
set -eu

# FFmpeg's freestanding target defaults to ELF.
exec nasm "$@" -f win32

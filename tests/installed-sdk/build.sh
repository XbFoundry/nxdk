#!/usr/bin/env bash
set -euo pipefail

fixture=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
prefix=$1
work=$2
export XBOX_PACKAGE_PREFIX=$prefix
export NXDK_DIR=$work/sdk

bash "$prefix/share/xbdk/prepare-sdk.sh" "$NXDK_DIR"
eval "$("$NXDK_DIR/bin/activate" -s)"
test ! -e "$NXDK_DIR/.git"

mkdir -- "$work/project"
cp -- "$fixture/Makefile" "$fixture/main.cpp" "$work/project/"
cd -- "$work/project"
make -j 4
"$NXDK_DIR/tools/extract-xiso/build/extract-xiso" -l installed-sdk.iso > iso-contents.txt
grep -F 'default.xbe' iso-contents.txt
test ! -e "$prefix/share/xbdk/sdk/lib/libpdclib.lib"
test ! -d "$prefix/share/xbdk/sdk/tools/extract-xiso/build"

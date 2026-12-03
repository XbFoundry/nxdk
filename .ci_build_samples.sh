#!/bin/sh

# SPDX-License-Identifier: CC0-1.0

# SPDX-FileCopyrightText: 2018-2021 Stefan Schmidt
# SPDX-FileCopyrightText: 2021 Margen67

set -e

export XBOX_PACKAGE_PREFIX="${XBOX_PACKAGE_PREFIX:-$PWD/.work/xbox}"
export NXDK_DIR="$PWD/.work/sdk"
bash "$XBOX_PACKAGE_PREFIX/share/xbdk/prepare-sdk.sh" "$NXDK_DIR"
eval "$("$NXDK_DIR/bin/activate" -s)"

if [ "$(uname)" = 'Darwin' ]; then
    NUMCORES=$(sysctl -n hw.logicalcpu)
else
    NUMCORES=$(nproc)
fi

echo "::group::Building nxdk"
make -f "$NXDK_DIR/Makefile" NXDK_ONLY=y -j"$NUMCORES"
echo "::endgroup::"

if [ "$(uname)" = Linux ]; then
    echo "::group::Building the sample bundle"
    sh samples/build-bundle.sh "$NUMCORES"
    echo "::endgroup::"
else
    for dir in samples/*/
    do
        echo "::group::Building $dir"
        make -C "$dir" -j"$NUMCORES"
        echo "::endgroup::"
    done
fi

echo "::group::Building CMake samples with the SDK runtime"
unset XBOX_PACKAGE_PREFIX
if command -v cygpath >/dev/null 2>&1; then
    # Native Windows CMake needs a drive-letter path for the SDK environment variable.
    NXDK_DIR=$(cygpath -m "$NXDK_DIR")
fi
cmake -S tests/cmake-toolchain -B .work/cmake-toolchain -G 'Unix Makefiles' \
    "-DCMAKE_TOOLCHAIN_FILE=$NXDK_DIR/share/toolchain-nxdk.cmake"
cmake --build .work/cmake-toolchain --parallel "$NUMCORES"
echo "::endgroup::"

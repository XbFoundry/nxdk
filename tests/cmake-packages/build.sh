#!/usr/bin/env bash
set -euo pipefail

tests=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
packages=()
shopt -s nullglob
for project in "$tests"/*/cmake/CMakeLists.txt; do
    package=${project%/cmake/CMakeLists.txt}
    packages+=("${package##*/}")
done
if (( ${#packages[@]} == 0 )); then
    echo 'No CMake package tests found.' >&2
    exit 1
fi

if [[ ${1:-} == --list-packages ]]; then
    printf '%s\n' "${packages[*]}"
    exit 0
fi

prefix=${XBOX_PACKAGE_PREFIX:?Activate the installed XBDK SDK first}
unset NXDK_DIR XBOX_PACKAGE_PREFIX PKG_CONFIG_PATH PKG_CONFIG_LIBDIR
fixtures=$(IFS=';'; printf '%s' "${packages[*]}")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

cmake -S "$tests/cmake-packages" -B "$work" -G Ninja \
    --toolchain "$prefix/share/xbdk/cmake/toolchain.cmake" \
    -DXBDK_CMAKE_PACKAGE_TESTS="$fixtures"
cmake --build "$work" --parallel 4

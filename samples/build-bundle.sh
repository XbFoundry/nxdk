#!/bin/sh
# SPDX-License-Identifier: CC0-1.0

set -eu
export LC_ALL=C

jobs=${1:-1}
: "${NXDK_DIR:?Activate the XBDK SDK before building the sample bundle}"
cd "$(dirname "$0")/.."

output=.work/samples
mkdir -p "$output"
work=$(mktemp -d "$output/build.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/image/samples"

# Generate the menu from the samples that go into the bundle.
for directory in samples/*; do
    [ -f "$directory/Makefile" ] || continue
    name=$(basename "$directory")
    folder=$name
    # Use a FATX-compatible folder name for the C++ sample.
    if [ "$name" = 'hello++' ]; then
        folder=hello-cpp
    fi
    case "$folder" in
        *[!a-zA-Z0-9_-]*)
            echo "Unsupported Xbox sample directory name: $folder" >&2
            exit 1
            ;;
    esac
    if [ "${#folder}" -gt 42 ]; then
        echo "Xbox sample directory name exceeds the FATX limit: $folder" >&2
        exit 1
    fi

    destination=$work/image/samples/$folder
    mkdir "$destination"
    make -C "$directory" -j "$jobs" GEN_XISO= "OUTPUT_DIR=../../$destination"
    test -s "$destination/default.xbe"
    printf '    {"%s", ".\\\\samples\\\\%s\\\\default.xbe"},\n' "$name" "$folder" >> "$work/sample-list.inc"
done

if [ ! -s "$work/sample-list.inc" ]; then
    echo 'No samples found.' >&2
    exit 1
fi

cp pkgbuilds/ttf-vegur/LICENSE "$work/image/samples/sdl_ttf/vegur-license.txt"
cp samples/launcher.c "$work/launcher.c"
(
    cd "$work"
    make -f "$NXDK_DIR/Makefile" -j "$jobs" 'XBE_TITLE=XBDK\ Samples' \
        NXDK_PACKAGES=sdl3 SRCS=launcher.c OUTPUT_DIR=image GEN_XISO=xbdk-samples.iso
    cd image
    cmake -E tar cf ../xbdk-samples.zip --format=zip -- default.xbe samples
)
mv -f "$work/xbdk-samples.zip" "$work/xbdk-samples.iso" "$output/"

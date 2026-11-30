#!/usr/bin/env bash
set -euo pipefail

if (( $# != 3 )); then
    echo "Usage: bash $0 PACKAGE_REPOSITORY XEMU_SUPPORT_DIRECTORY RESULTS_DIRECTORY" >&2
    exit 2
fi

guest_source=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
root=$(cd -- "$guest_source/../.." && pwd)
repository=$(cd -- "$1" && pwd -P)
fixtures=$(cd -- "$2" && pwd -P)
mkdir -p -- "$3"
output=$(cd -- "$3" && pwd -P)

guest_packages=()
shopt -s nullglob
for test_config in "$root"/tests/*/guest.mk; do
    test_directory=${test_config%/*}
    guest_packages+=("${test_directory##*/}")
done

work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
chmod 755 "$work"
cat > "$work/pacman.conf" <<EOF
[options]
Architecture = xbox
SigLevel = Never

[xbox]
Server = file://$repository
EOF
bash "$root/scripts/xbdk-pacman.sh" "$work/packages" "$work/pacman.conf" \
    -Sy --noconfirm googletest "${guest_packages[@]}"

mkdir "$work/sdk" "$work/guest" "$work/results"
cp -a -- "$root"/{Makefile,bin,lib,share,tools} "$work/sdk/"
mkdir -m 700 "$work/runtime"
cp -- "$guest_source/"{Makefile,main.cpp,console-serial.c} "$work/guest/"
for package in "${guest_packages[@]}"; do
    cp -R -- "$root/tests/$package" "$work/guest/$package"
done
chown -R xbdk:xbdk "$work/"{sdk,guest,results,runtime}
package_list=${guest_packages[*]}
if ! runuser -u xbdk -- env NXDK_DIR="$work/sdk" PATH="$work/sdk/bin:$PATH" \
    XBOX_PACKAGE_PREFIX="$work/packages/opt/xbfoundry/xbox" \
    PKG_CONFIG_PATH= PKG_CONFIG_LIBDIR="$work/packages/opt/xbfoundry/xbox/lib/pkgconfig" \
    make -C "$work/guest" -j"$(nproc)" GUEST_PACKAGES="$package_list" GUEST_SOURCE_ROOT="$root" \
    > "$output/build.log" 2>&1; then
    tail -80 "$output/build.log" >&2
    exit 1
fi

status=0
runuser -u xbdk -- env XDG_RUNTIME_DIR="$work/runtime" xvfb-run -a python -B \
    "$root/tests/run-xemu-tests.py" --iso "$work/guest/googletest.iso" \
    --bios "$fixtures/bios.bin" \
    --disk "$fixtures/xbox-hdd.qcow2" --output "$work/results" || status=$?
for report in guest.log host.log junit.xml; do
    if [[ -f $work/results/$report ]]; then
        cp -- "$work/results/$report" "$output/"
    fi
done
exit "$status"

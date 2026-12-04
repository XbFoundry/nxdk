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
    -Sy --noconfirm xbdk googletest "${guest_packages[@]}"

prefix=$work/packages/opt/xbfoundry/xbox
bash "$prefix/share/xbdk/prepare-sdk.sh" "$work/sdk"
mkdir "$work/guest" "$work/exceptions" "$work/results" "$work/results/exceptions"
mkdir -m 700 "$work/runtime"
cp -- "$guest_source/"{Makefile,main.cpp,console-serial.c} "$work/guest/"
cp -- "$root/tests/cxx-exceptions/"{Makefile,main.cpp,throw.cpp,seh.c} "$work/exceptions/"
for package in "${guest_packages[@]}"; do
    cp -R -- "$root/tests/$package" "$work/guest/$package"
done
chown -R xbdk:xbdk "$work/"{sdk,guest,exceptions,results,runtime}
package_list=${guest_packages[*]}
if ! runuser -u xbdk -- env NXDK_DIR="$work/sdk" PATH="$work/sdk/bin:$PATH" \
    XBOX_PACKAGE_PREFIX="$prefix" \
    PKG_CONFIG_PATH= PKG_CONFIG_LIBDIR="$prefix/lib/pkgconfig" \
    make -C "$work/guest" -j"$(nproc)" GUEST_PACKAGES="$package_list" GUEST_SOURCE_ROOT="$root" \
    > "$output/build.log" 2>&1; then
    tail -80 "$output/build.log" >&2
    exit 1
fi

status=0
run_guest() {
    local iso=$1 result_dir=$2 artifact_dir=$3
    runuser -u xbdk -- env XDG_RUNTIME_DIR="$work/runtime" xvfb-run -a python -B \
        "$root/tests/run-xemu-tests.py" --iso "$iso" \
        --bios "$fixtures/bios.bin" --disk "$fixtures/xbox-hdd.qcow2" --output "$result_dir" || status=$?
    for report in guest.log host.log junit.xml; do
        if [[ -f $result_dir/$report ]]; then
            cp -- "$result_dir/$report" "$artifact_dir/"
        fi
    done
}

run_guest "$work/guest/googletest.iso" "$work/results" "$output"
mkdir -p "$output/exceptions"
if ! runuser -u xbdk -- env NXDK_DIR="$work/sdk" PATH="$work/sdk/bin:$PATH" \
    make -C "$work/exceptions" -j"$(nproc)" > "$output/exceptions/build.log" 2>&1; then
    tail -80 "$output/exceptions/build.log" >&2
    exit 1
fi
run_guest "$work/exceptions/cxx-exceptions.iso" "$work/results/exceptions" "$output/exceptions"
exit "$status"

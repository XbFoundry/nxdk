#!/usr/bin/env bash
set -euo pipefail

if [[ ${1:-} != -T || ! -f PKGBUILD ]]; then
    exec pacman "$@"
fi

shift
# Check runtime dependencies and the SDK in the Xbox root, and build tools in the host database.
depends=()
# shellcheck source=/dev/null
source ./PKGBUILD
if [[ -n ${CARCH:-} ]]; then
    declare -n arch_depends="depends_${CARCH//-/_}"
    depends+=("${arch_depends[@]}")
fi
sdk=${XBOX_SDK_PACKAGE:?Set the SDK package name}
target_depends=("$sdk")
target_depends+=("${depends[@]}")
target_packages=()
target_constraints=()
host_depends=()
needs_sdk=false
for dependency in "$@"; do
    for target_dependency in "${target_depends[@]}"; do
        if [[ $dependency == "$target_dependency" ]]; then
            target_packages+=("${dependency%%[<=>]*}")
            target_constraints+=("$dependency")
            if [[ $dependency == "$sdk" ]]; then
                needs_sdk=true
            fi
            continue 2
        fi
    done
    host_depends+=("$dependency")
done

if (( ${#target_packages[@]} )); then
    fakeroot bash "$XBOX_BUILD_PACMAN" "$XBOX_BUILD_ROOT" "$XBOX_BUILD_PACMAN_CONF" \
        -Sy --noconfirm --needed "${target_packages[@]}" >&2
    pacman --dbpath "$XBOX_BUILD_ROOT/var/lib/pacman" -T "${target_constraints[@]}"
fi

if (( ${#host_depends[@]} )); then
    pacman -T "${host_depends[@]}"
fi

if [[ $needs_sdk == true && ! -d $XBOX_BUILD_SDK_DIR ]]; then
    bash "$XBOX_PACKAGE_PREFIX/share/xbdk/prepare-sdk.sh" "$XBOX_BUILD_SDK_DIR" >&2
fi

#!/usr/bin/env bash
set -euo pipefail

if [[ ${1:-} != -T || ! -f PKGBUILD ]]; then
    exec pacman "$@"
fi

shift
# Check runtime dependencies in the Xbox root and build tools in the host database.
depends=()
# shellcheck source=/dev/null
source ./PKGBUILD
if [[ -n ${CARCH:-} ]]; then
    declare -n arch_depends="depends_${CARCH//-/_}"
    depends+=("${arch_depends[@]}")
fi
target_depends=()
target_constraints=()
host_depends=()
for dependency in "$@"; do
    for target_dependency in "${depends[@]}"; do
        if [[ $dependency == "$target_dependency" ]]; then
            target_depends+=("${dependency%%[<=>]*}")
            target_constraints+=("$dependency")
            continue 2
        fi
    done
    host_depends+=("$dependency")
done

if (( ${#target_depends[@]} )); then
    fakeroot bash "$XBOX_BUILD_PACMAN" "$XBOX_BUILD_ROOT" "$XBOX_BUILD_PACMAN_CONF" \
        -Sy --noconfirm --needed "${target_depends[@]}" >&2
    pacman --dbpath "$XBOX_BUILD_ROOT/var/lib/pacman" -T "${target_constraints[@]}"
fi

if (( ${#host_depends[@]} )); then
    exec pacman -T "${host_depends[@]}"
fi

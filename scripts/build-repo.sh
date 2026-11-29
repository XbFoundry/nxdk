#!/usr/bin/env bash
set -euo pipefail

if (( $# < 2 || $# > 3 )); then
    echo "Usage: bash $0 TARGET DESTINATION [PREVIOUS_SNAPSHOT]" >&2
    exit 2
fi

# shellcheck source=scripts/target-config.sh
source "$(dirname -- "${BASH_SOURCE[0]}")/target-config.sh" "$1"

sdk_dir=$(cd -- "$repo_root/$sdk_path" && pwd -P)
sdk_context=$(bash "$repo_root/scripts/sdk-build-context.sh" "$sdk_dir")
export "$sdk_variable=$sdk_dir"
export XBOX_ARCH=$target
export XBOX_PREFIX=/opt/xbfoundry/$target

mkdir -p -- "$(dirname -- "$2")"
destination=$(cd -- "$(dirname -- "$2")" && pwd -P)/$(basename -- "$2")
if [[ -e $destination || -L $destination ]]; then
    echo "Choose a new repository output directory: $destination" >&2
    exit 1
fi

scratch=$(mktemp -d -- "${destination}.XXXXXX")
trap 'rm -rf -- "$scratch"' EXIT
previous=$scratch/previous
if [[ -n ${3:-} ]]; then
    previous=$(cd -- "$3" && pwd -P)
fi
mkdir -p -- "$scratch/recipes" "$scratch/repository"

shopt -s nullglob
selected=false
for recipe in "$repo_root/$recipe_dir"/*/PKGBUILD; do
    package_dir=$(dirname -- "$recipe")
    recipe_arches=$(
        cd -- "$package_dir"
        unset arch
        # shellcheck source=/dev/null
        source ./PKGBUILD
        if [[ $(declare -p arch 2>/dev/null) != 'declare -a '* || -z ${arch[0]:-} ]]; then
            printf 'Set the arch array in %s\n' "$recipe" >&2
            exit 1
        fi
        printf '%s\n' "${arch[@]}"
    )
    if ! grep -Fxq -e "$target" -e any <<< "$recipe_arches"; then
        printf 'Skipping %s for %s\n' "$(basename -- "$package_dir")" "$target"
        continue
    fi
    cp -R -- "$package_dir" "$scratch/recipes/"
    selected=true
done

if [[ $selected == false ]]; then
    printf 'No package recipes selected for %s\n' "$target" >&2
    exit 1
fi

cd -- "$scratch"
build-pacman-repo print-config \
    --repository repository/"$target.db.tar.gz" \
    --container recipes \
    --require-pkgbuild \
    --with-arch-filter "$target" \
    --with-clean-before-build true \
    --with-force-rebuild "${NXDK_REBUILD_ALL:-false}" \
    --with-check enabled \
    --with-dereference-database-symlinks true \
    > build-pacman-repo.yaml
build-pacman-repo build --build-only --previous "$previous" --build-context "$sdk_context"
mv -T -- repository "$destination"

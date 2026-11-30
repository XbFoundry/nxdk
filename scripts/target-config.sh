#!/usr/bin/env bash
# Loaded by the repository build script.
repo_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
target=$1
if [[ ! $target =~ ^[a-z0-9][a-z0-9-]*$ || ! -f $repo_root/targets/$target.conf ]]; then
    echo "Unknown Xbox SDK target: $target" >&2
    exit 2
fi

declare sdk_path='' sdk_variable='' sdk_package='' recipe_dir=''
# shellcheck source=/dev/null
source "$repo_root/targets/$target.conf"
: "${sdk_path:?Set sdk_path in targets/$target.conf}" \
  "${sdk_variable:?Set sdk_variable in targets/$target.conf}" \
  "${sdk_package:?Set sdk_package in targets/$target.conf}" \
  "${recipe_dir:?Set recipe_dir in targets/$target.conf}"

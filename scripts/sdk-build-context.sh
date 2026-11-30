#!/usr/bin/env bash
set -euo pipefail

if (( $# < 1 || $# > 2 )) || [[ ${2:-} != '' && ${2:-} != --version ]]; then
    echo "Usage: bash $0 SDK_DIRECTORY [--version]" >&2
    exit 2
fi

sdk=$1
paths=(.gitmodules Makefile bin lib share tools pkgbuilds/libcxx/PKGBUILD pkgbuilds/pdclib/PKGBUILD)

if [[ ${2:-} == --version ]]; then
    if [[ $(git -C "$sdk" rev-parse --is-shallow-repository) == true ]]; then
        echo 'Fetch the complete SDK history before building SDK packages.' >&2
        exit 1
    fi
    version_paths=("${paths[@]}" .gitattributes LICENSES scripts/stage-sdk-source.sh scripts/stage-sdk-submodule.sh)
    revision=$(git -C "$sdk" log -1 --first-parent --format=%H -- "${version_paths[@]}")
    # On the release branch, the first-parent count increases with each SDK update.
    count=$(git -C "$sdk" rev-list --count --first-parent "$revision")
    printf '0.r%s.%s\n' "$count" "${revision:0:12}"
else
    # Tree entries cover tracked sources and submodule pins. The builder tracks recipes separately.
    git -C "$sdk" ls-tree HEAD -- "${paths[@]}" | git -C "$sdk" hash-object --stdin
fi

#!/usr/bin/env bash
set -euo pipefail

if (( $# < 2 )); then
    echo "Usage: bash $0 SUBMODULE DESTINATION [PATH ...]" >&2
    exit 2
fi

submodule=$1
destination=$2
shift 2
sdk=${XBDK_SOURCE_DIR:?Set XBDK_SOURCE_DIR to the xbdk checkout}
pin=$(git -C "$sdk" rev-parse --verify "HEAD:$submodule")

# Use the gitlink pin even if the source checkout has local changes or generated files.
mkdir -p -- "$destination"
git -c tar.umask=0022 -C "$sdk/$submodule" archive "$pin" -- "$@" | tar -x -C "$destination"

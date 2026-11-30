#!/usr/bin/env bash
set -euo pipefail

destination=$1
shift
sdk=${XBDK_SOURCE_DIR:?Set XBDK_SOURCE_DIR to the xbdk checkout}
mkdir -p -- "$destination"

if [[ ${XBOX_BUILD_CONTEXT:-} == docker ]]; then
    # BuildKit provides a source tree without Git metadata.
    cd -- "$sdk"
    cp -R -t "$destination" -- "$@"
else
    git -c tar.umask=0022 -C "$sdk" archive HEAD -- "$@" | tar -x -C "$destination"
fi

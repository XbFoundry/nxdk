#!/usr/bin/env bash
set -euo pipefail

if (( $# != 1 )); then
    echo "Usage: bash $0 SDK_WORK_DIRECTORY" >&2
    exit 2
fi

installed=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/sdk" && pwd -P)
parent=$(cd -- "$(dirname -- "$1")" && pwd -P)
destination=$parent/$(basename -- "$1")
if [[ $destination =~ [[:space:]] ]]; then
    echo 'Choose an SDK work directory without whitespace.' >&2
    exit 2
fi
if [[ $destination == "$installed"/* ]]; then
    echo 'Choose a work directory outside the package installation.' >&2
    exit 2
fi

# Reserve a new directory so parallel calls cannot overwrite a working SDK.
mkdir -- "$destination"
if ! cp -R -- "$installed/." "$destination" || ! chmod -R u+w -- "$destination"; then
    rm -rf -- "$destination"
    exit 1
fi

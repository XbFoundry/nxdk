#!/usr/bin/env sh
set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: $0 SDK_WORK_DIRECTORY" >&2
    exit 2
fi

installed=$(cd -- "$(dirname -- "$0")/sdk" && pwd -P)
parent=$(cd -- "$(dirname -- "$1")" && pwd -P)
destination=$parent/$(basename -- "$1")
case $destination in
    *[[:space:]]*)
        echo 'Choose an SDK work directory without whitespace.' >&2
        exit 2
        ;;
    "$installed"/*)
        echo 'Choose a work directory outside the installed SDK tree.' >&2
        exit 2
        ;;
esac

# Reserve a new directory so parallel calls cannot overwrite a working SDK.
mkdir -- "$destination"
if ! cp -R -- "$installed/." "$destination" || ! chmod -R u+w "$destination"; then
    rm -rf -- "$destination"
    exit 1
fi

#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 3 ]]; then
    echo "Usage: bash $0 SDK_ROOT PACMAN_CONF PACMAN_ARGUMENTS..." >&2
    exit 2
fi

mkdir -p -- "$1"
root=$(cd -- "$1" && pwd -P)
config=$2
shift 2
if [[ $root == / ]]; then
    echo 'Choose a dedicated package root.' >&2
    exit 2
fi

mkdir -p -- "$root/var/lib/pacman" "$root/var/cache/pacman/pkg" "$root/var/log"
exec pacman --config "$config" --root "$root" --dbpath "$root/var/lib/pacman" \
    --cachedir "$root/var/cache/pacman/pkg" --logfile "$root/var/log/pacman.log" "$@"

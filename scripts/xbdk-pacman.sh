#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 3 ]]; then
    echo "Usage: bash $0 SDK_ROOT PACMAN_CONF PACMAN_ARGUMENTS..." >&2
    exit 2
fi

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=install.sh
source "$script_dir/../install.sh"
pacman_in_root direct "$@"

#!/usr/bin/env bash
set -euo pipefail

if (( $# != 1 )); then
    echo "Usage: bash $0 FIXTURES_DIRECTORY" >&2
    exit 2
fi

mkdir -p -- "$1"
fixtures=$(cd -- "$1" && pwd -P)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

curl --proto '=https' --proto-redir '=https' --retry 3 -fsSL \
    https://api.github.com/repos/kooscode/oxos/releases/latest -o "$work/release.json"
tag=$(jq -er '.tag_name | select(type == "string" and length > 0)' "$work/release.json")
echo "Downloading OXOS $tag with serial logging"

jq -e --arg name "oxos_$tag.zip" '
    first(.assets[] | select(.name == $name)) // error("OXOS release asset not found: \($name)")
' "$work/release.json" > "$work/asset.json"
url=$(jq -er '.browser_download_url' "$work/asset.json")
digest=$(jq -er '.digest | capture("^sha256:(?<sha>[a-f0-9]{64})$").sha' "$work/asset.json")
curl --proto '=https' --proto-redir '=https' --retry 3 -fsSL -o "$work/oxos.zip" "$url"
printf '%s  %s\n' "$digest" "$work/oxos.zip" | sha256sum --check --strict
# OXOS point releases can reuse a BIOS from an earlier build.
python "$(dirname -- "$0")/extract-oxos-bios.py" "$work/oxos.zip" "$work/bios.bin"

curl --proto '=https' --proto-redir '=https' --retry 3 -fsSL -o "$work/xbox-hdd.qcow2" \
    https://github.com/xemu-project/xemu-dashboard/releases/latest/download/xbox_hdd.qcow2
install -m644 -- "$work/bios.bin" "$work/xbox-hdd.qcow2" "$fixtures/"

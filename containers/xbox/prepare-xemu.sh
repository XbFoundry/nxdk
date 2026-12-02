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

tag=$(curl --proto '=https' --proto-redir '=https' --retry 3 -fsSL \
    https://api.github.com/repos/kooscode/oxos/releases/latest |
    jq -er '.tag_name | select(type == "string" and length > 0)')
echo "Building OXOS $tag with serial logging"

git init --quiet "$work/oxos"
git -C "$work/oxos" fetch --quiet --depth=1 \
    https://github.com/kooscode/oxos.git "refs/tags/$tag:refs/tags/$tag"
git -C "$work/oxos" checkout --quiet --detach "refs/tags/$tag"
make -C "$work/oxos/kernel" -j"$(nproc)" \
    BUILD=../build/kernel/xemu-ci SELFTEST=0 SERIAL=1 bios

curl --proto '=https' --proto-redir '=https' --retry 3 -fsSL -o "$work/xbox-hdd.qcow2" \
    https://github.com/xemu-project/xemu-dashboard/releases/latest/download/xbox_hdd.qcow2
install -m644 -- "$work/oxos/build/kernel/xemu-ci/bios.bin" "$work/xbox-hdd.qcow2" "$fixtures/"

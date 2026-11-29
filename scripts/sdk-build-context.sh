#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 1 ]]; then
    echo "Usage: bash $0 SDK_DIRECTORY" >&2
    exit 2
fi

# The directory hashes include tracked sources and their submodule pins.
# Recipe changes are tracked separately by the Pacman Repo Builder.
git -C "$1" ls-tree HEAD -- .gitmodules Makefile bin lib share tools |
    git -C "$1" hash-object --stdin

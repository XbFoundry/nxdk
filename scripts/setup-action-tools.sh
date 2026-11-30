#!/usr/bin/env bash
# Sourced by setup-action.sh.

add_to_path() {
    export PATH="$1:$PATH"
    printf '%s\n' "$(native_path "$1")" >> "$GITHUB_PATH"
}

run_as_root() {
    if [[ $RUNNER_OS == Windows ]] || (( EUID == 0 )); then
        "$@"
    else
        sudo env "PATH=$PATH" "$@"
    fi
}

setup_host_tools() {
    case $RUNNER_OS in
        Linux)
            if command -v apt-get >/dev/null; then
                run_as_root apt-get update
                run_as_root apt-get install -y --no-install-recommends \
                    bison build-essential ca-certificates clang cmake curl flex lld llvm nasm pacman-package-manager pkgconf
            fi
            ;;
        macOS)
            brew install bison cmake coreutils flex lld llvm makepkg nasm pkgconf
            local formula
            for formula in bison flex lld llvm; do
                add_to_path "$(brew --prefix "$formula")/bin"
            done
            ;;
        Windows)
            # The composite action has already installed the UCRT64 toolchain.
            ;;
        *)
            printf 'Unsupported runner OS: %s\n' "$RUNNER_OS" >&2
            return 1
            ;;
    esac

    local command
    for command in clang cmake curl lld llvm-ar make nasm pacman pkgconf; do
        command -v "$command" >/dev/null || { printf 'Missing host tool: %s\n' "$command" >&2; return 1; }
    done
}

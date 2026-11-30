#!/usr/bin/env bash

shell_path() {
    if [[ $host_os == Windows ]]; then
        cygpath -u -- "$1"
    else
        printf '%s\n' "$1"
    fi
}

native_path() {
    if [[ $host_os == Windows ]]; then
        cygpath -m -- "$1"
    else
        printf '%s\n' "$1"
    fi
}

run_as_root() {
    if [[ $host_os == Windows ]] || (( EUID == 0 )); then
        "$@"
    else
        sudo -- "$@"
    fi
}

check_host_tools() {
    local command
    for command in bison cc clang cmake curl flex lld llvm-ar llvm-dlltool make nasm pacman pkgconf; do
        if ! command -v "$command" >/dev/null; then
            printf 'Missing host tool: %s\n' "$command" >&2
            return 1
        fi
    done
    if [[ $host_os == macOS ]] && ! command -v greadlink >/dev/null; then
        echo 'Missing host tool: greadlink (install Homebrew coreutils).' >&2
        return 1
    fi
}

setup_host_tools() {
    local mode=$1
    host_tool_paths=()
    case $host_os in
        Linux)
            if command -v apt-get >/dev/null && { [[ $mode == action ]] || ! check_host_tools 2>/dev/null; }; then
                run_as_root apt-get update
                run_as_root apt-get install -y --no-install-recommends \
                    bison build-essential ca-certificates clang cmake curl flex lld llvm nasm pacman-package-manager pkgconf
            fi
            ;;
        macOS)
            if ! command -v brew >/dev/null; then
                echo 'Install Homebrew and add brew to PATH before installing XBDK.' >&2
                return 1
            fi
            local homebrew_prefix formula directory
            homebrew_prefix=$(brew --prefix)
            for formula in bison flex lld llvm; do
                directory=$homebrew_prefix/opt/$formula/bin
                host_tool_paths+=("$directory")
                export PATH="$directory:$PATH"
            done
            if [[ $mode == action ]] || ! check_host_tools 2>/dev/null; then
                brew install bison cmake coreutils flex lld llvm makepkg nasm pkgconf
            fi
            ;;
        Windows)
            if [[ $mode == standalone ]]; then
                if [[ ${MSYSTEM:-} != UCRT64 ]] || ! command -v pacman >/dev/null; then
                    echo 'Run the installer in an up-to-date MSYS2 UCRT64 shell.' >&2
                    return 1
                fi
                if ! check_host_tools 2>/dev/null; then
                    pacman -S --needed --noconfirm \
                        bison curl flex make \
                        mingw-w64-ucrt-x86_64-clang \
                        mingw-w64-ucrt-x86_64-cmake \
                        mingw-w64-ucrt-x86_64-compiler-rt \
                        mingw-w64-ucrt-x86_64-gcc \
                        mingw-w64-ucrt-x86_64-lld \
                        mingw-w64-ucrt-x86_64-llvm \
                        mingw-w64-ucrt-x86_64-llvm-tools \
                        mingw-w64-ucrt-x86_64-nasm \
                        mingw-w64-ucrt-x86_64-pkgconf
                fi
            fi
            ;;
        *)
            printf 'Unsupported host OS: %s\n' "$host_os" >&2
            return 1
            ;;
    esac
    check_host_tools
}

pacman_in_root() {
    local mode=$1 root=$2 config=$3
    shift 3
    mkdir -p -- "$root" || return
    root=$(cd -- "$root" && pwd -P) || return
    if [[ $root == / ]]; then
        echo 'Choose a dedicated package root.' >&2
        return 2
    fi
    mkdir -p -- "$root/var/lib/pacman" "$root/var/cache/pacman/pkg" "$root/var/log" || return
    local executable
    local -a command=(pacman)
    if [[ $mode == elevated ]]; then
        executable=$(command -v pacman) || return
        command=(run_as_root "$executable")
    fi
    "${command[@]}" --config "$config" --root "$root" --dbpath "$root/var/lib/pacman" \
        --cachedir "$root/var/cache/pacman/pkg" --logfile "$root/var/log/pacman.log" "$@"
}

validate_install_inputs() {
    local requested_revision=$1 package
    shift
    if [[ -n $requested_revision && ! $requested_revision =~ ^[a-f0-9]{40}$ ]]; then
        echo 'Set sdk-revision to a full Git commit SHA.' >&2
        return 2
    fi
    for package do
        if [[ ! $package =~ ^[a-z0-9][a-z0-9@._+-]*$ ]]; then
            printf 'Invalid package name: %s\n' "$package" >&2
            return 2
        fi
    done
}

read_repository_asset() {
    local server=$1 local_repository=$2 name=$3 destination=$4
    if [[ -n $local_repository ]]; then
        cp -- "$local_repository/$name" "$destination"
    else
        curl --proto '=https' --proto-redir '=https' --retry 3 -fsSL \
            -o "$destination" "$server/$name"
    fi
}

install_sdk() {
    local installation=$1 target=$2 sdk_package=$3 server=$4 requested_revision=$5
    shift 5
    local package_root=$installation/packages local_repository='' url_path
    local prefix=$package_root/opt/xbfoundry/$target configuration=$installation/pacman.conf
    local revision expected_context result=0

    case $server in
        https://*)
            if [[ $server =~ [[:space:]] ]]; then
                echo 'The repository URL must not contain unescaped whitespace.' >&2
                return 2
            fi
            server=${server%/}
            ;;
        *://*)
            echo 'Choose an HTTPS repository or a local snapshot directory.' >&2
            return 2
            ;;
        *)
            local_repository=$(cd -- "$(shell_path "$server")" && pwd -P)
            url_path=$(printf '%s' "$local_repository" | sed 's/%/%25/g; s/ /%20/g; s/#/%23/g; s/?/%3F/g')
            server=file://$url_path
            ;;
    esac

    read_repository_asset "$server" "$local_repository" sdk-revision "$installation/sdk-revision"
    read_repository_asset "$server" "$local_repository" build-context "$installation/build-context"
    revision=$(<"$installation/sdk-revision")
    expected_context=$(<"$installation/build-context")
    if [[ ! $revision =~ ^[a-f0-9]{40}$ || ! $expected_context =~ ^[a-f0-9]{40}$ ]]; then
        echo 'The package repository has invalid SDK revision or build context metadata.' >&2
        return 1
    fi
    if [[ -n $requested_revision && $revision != "$requested_revision" ]]; then
        printf 'Expected SDK revision %s but the package snapshot contains %s.\n' "$requested_revision" "$revision" >&2
        return 1
    fi

    cat > "$configuration" <<EOF
[options]
Architecture = $target

[$target]
SigLevel = Never
Server = $server
EOF
    pacman_in_root elevated "$package_root" "$configuration" -Sy --noconfirm "$sdk_package" "$@" || result=$?
    if [[ $host_os != Windows ]] && (( EUID != 0 )); then
        run_as_root chown -R "$(id -u):$(id -g)" "$package_root"
    fi
    if (( result != 0 )); then
        return "$result"
    fi

    if ! cmp -s "$installation/build-context" "$prefix/share/xbdk/build-context"; then
        echo 'The installed SDK does not match the selected package snapshot.' >&2
        return 1
    fi
    sh "$prefix/share/xbdk/prepare-sdk.sh" "$installation/sdk"
}

write_activation() {
    local installation=$1 target=$2 directory
    local sdk=$installation/sdk prefix=$installation/packages/opt/xbfoundry/$target
    {
        for directory in "${host_tool_paths[@]+"${host_tool_paths[@]}"}"; do
            printf "export PATH=%q:\"\$PATH\"\n" "$directory"
        done
        printf 'export XBOX_ARCH=%q\n' "$target"
        printf 'export NXDK_DIR=%q\n' "$sdk"
        printf 'export XBOX_PACKAGE_PREFIX=%q\n' "$prefix"
        printf 'export PKG_CONFIG_PATH=\n'
        printf 'export PKG_CONFIG_LIBDIR=%q\n' "$prefix/lib/pkgconfig:$sdk/lib/pkgconfig:$sdk/share/pkgconfig"
        printf "export PATH=%q:\"\$PATH\"\n" "$sdk/bin"
    } > "$installation/activate.sh"
}

usage() {
    cat <<'EOF'
Usage: bash install.sh [--location DIRECTORY] [--repository URL_OR_DIRECTORY]
                       [--sdk-revision COMMIT] [PACKAGE ...]
EOF
}

main() {
    local location=${XDG_DATA_HOME:-$HOME/.local/share}/xbdk
    local server=https://github.com/XbFoundry/xbdk/releases/download/xbox-packages
    local requested_revision='' parent name
    local -a packages=()
    while (( $# > 0 )); do
        case $1 in
            --location|--repository|--sdk-revision)
                if [[ -z ${2:-} || $2 == --* ]]; then
                    printf 'Missing value for %s\n' "$1" >&2
                    return 2
                fi
                case $1 in
                    --location) location=$2 ;;
                    --repository) server=$2 ;;
                    --sdk-revision) requested_revision=$2 ;;
                esac
                shift 2
                ;;
            --help|-h) usage; return 0 ;;
            -*) printf 'Unknown option: %s\n' "$1" >&2; return 2 ;;
            *) packages+=("$1"); shift ;;
        esac
    done
    validate_install_inputs "$requested_revision" "${packages[@]+"${packages[@]}"}"

    case $(uname -s) in
        Linux) host_os=Linux ;;
        Darwin) host_os=macOS ;;
        MINGW*|MSYS*) host_os=Windows ;;
        *) echo 'Run this installer on Linux, macOS, or in MSYS2 UCRT64 on Windows.' >&2; return 1 ;;
    esac

    location=$(shell_path "$location")
    parent=$(dirname -- "$location")
    name=$(basename -- "$location")
    mkdir -p -- "$parent"
    installation=$(cd -- "$parent" && pwd -P)/$name
    if [[ $installation =~ [[:space:]] ]]; then
        echo 'Choose an installation location without whitespace.' >&2
        return 2
    fi
    if ! mkdir -- "$installation"; then
        printf 'Choose a new installation directory. Existing installations are preserved.\n' >&2
        return 1
    fi

    # This trap owns only the new directory created above.
    trap 'rm -rf -- "$installation"' EXIT

    setup_host_tools standalone
    install_sdk "$installation" xbox xbdk "$server" "$requested_revision" "${packages[@]+"${packages[@]}"}"
    write_activation "$installation" xbox

    trap - EXIT
    printf '\nActivate XBDK in this shell with\n  source %q\n' "$installation/activate.sh"
}

if [[ ${BASH_SOURCE[0]:-$0} == "$0" ]]; then
    set -euo pipefail
    main "$@"
fi

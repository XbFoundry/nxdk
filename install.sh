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
    local -a commands=(bison cc clang cmake curl flex g++ lld llvm-ar llvm-dlltool make nasm pacman pkgconf)
    case $host_os in
        macOS) commands+=(gmv greadlink) ;;
        Windows) commands+=(sha256sum) ;;
    esac
    for command in "${commands[@]}"; do
        if ! command -v "$command" >/dev/null; then
            printf 'Missing host tool: %s\n' "$command" >&2
            return 1
        fi
    done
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

resolve_repository() {
    # Set the caller's server URL and, for a local snapshot, its source directory.
    local url_path
    local_repository=''
    case $server in
        https://*)
            if [[ $server =~ [[:space:]#] ]]; then
                echo 'The repository URL must not contain unescaped whitespace or a fragment.' >&2
                return 2
            fi
            server=${server%/}
            ;;
        *://*)
            echo 'Choose an HTTPS repository or a local snapshot directory.' >&2
            return 2
            ;;
        *)
            local_repository=$(cd -- "$(shell_path "$server")" && pwd -P) || return
            url_path=$(printf '%s' "$local_repository" | sed 's/%/%25/g; s/ /%20/g; s/#/%23/g; s/?/%3F/g')
            server=file://$url_path
            ;;
    esac
}

write_pacman_config() {
    local configuration=$1 target=$2 server=$3 root=${4:-}
    {
        printf '[options]\nArchitecture = %s\n' "$target"
        if [[ -n $root ]]; then
            printf 'RootDir = %s\n' "$root"
            printf 'DBPath = %s/var/lib/pacman\n' "$root"
            printf 'CacheDir = %s/var/cache/pacman/pkg\n' "$root"
            printf 'LogFile = %s/var/log/pacman.log\n' "$root"
            printf 'GPGDir = %s/etc/pacman.d/gnupg\n' "$root"
            printf 'HookDir = %s/etc/pacman.d/hooks\n' "$root"
        fi
        printf '\n[%s]\nSigLevel = Never\nServer = %s\n' "$target" "$server"
    } > "$configuration"
}

install_sdk() {
    local installation=$1 target=$2 sdk_package=$3 server=$4 requested_revision=$5
    shift 5
    local package_root=$installation/packages local_repository
    local prefix=$package_root/opt/xbfoundry/$target configuration=$installation/pacman.conf
    local revision expected_context result=0

    resolve_repository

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

    write_pacman_config "$configuration" "$target" "$server"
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
    local installation=$1 directory
    {
        printf '_xbdk_home=%q\n' "$installation"
        printf '_xbdk_pacman=%q\n' "$(command -v pacman)"
        printf '_xbdk_host_os=%q\n' "$host_os"
        for directory in "${host_tool_paths[@]+"${host_tool_paths[@]}"}"; do
            printf "export PATH=%q:\"\$PATH\"\n" "$directory"
        done
        cat <<'EOF'

xbdk-pacman() {
    local -a command=("$_xbdk_pacman")
    if [[ $_xbdk_host_os != Windows ]] && (( EUID != 0 )); then
        command=(sudo -- "${command[@]}")
    fi
    "${command[@]}" --config "$_xbdk_home/pacman.conf" "$@"
}

_xbdk_prepare_workspace() (
    local workspace=$1 source_script=$2 staging mover=mv
    if [[ $_xbdk_host_os == macOS ]]; then
        mover=gmv
    fi
    if [[ -d $workspace ]]; then
        return 0
    fi

    # Use a new staging directory for every attempt. A concurrent shell can
    # publish first, so keep its complete workspace and discard this copy.
    staging=$(mktemp -d "${workspace%/*}/.preparing.XXXXXX") || return
    trap 'rm -rf -- "$staging"' EXIT
    sh "$source_script" "$staging/sdk" || return
    "$mover" -nT -- "$staging/sdk" "$workspace" || [[ -d $workspace ]] || return
    [[ -d $workspace ]]
)

xbdk-activate() {
    local prefix=$_xbdk_home/packages/opt/xbfoundry/xbox
    local share=$prefix/share/xbdk sdk_info version context key workspace
    if ! sdk_info=$("$_xbdk_pacman" --config "$_xbdk_home/pacman.conf" -Q xbdk); then
        echo 'Install the SDK with xbdk-pacman -Syu xbdk before activating it.' >&2
        return 1
    fi
    version=${sdk_info#* }
    context=$(<"$share/build-context") || return
    if [[ ! $version =~ ^[a-zA-Z0-9._+~:-]+$ || ! $context =~ ^[a-f0-9]{40}$ ]]; then
        echo 'The installed SDK has invalid package metadata.' >&2
        return 1
    fi
    key=${version//:/_}-$context
    if [[ $_xbdk_host_os == Windows ]]; then
        # Leave room for CMake's nested extract-xiso build paths.
        key=$(printf '%s\n' "$version" "$context" | sha256sum) || return
        key=${key:0:16}
    fi
    workspace=$_xbdk_home/workspaces/$key
    if [[ ! -d $workspace ]]; then
        mkdir -p -- "$_xbdk_home/workspaces" || return
        _xbdk_prepare_workspace "$workspace" "$share/prepare-sdk.sh" || return
    fi

    export XBOX_ARCH=xbox NXDK_DIR=$workspace XBOX_PACKAGE_PREFIX=$prefix
    export PKG_CONFIG_PATH=''
    export PKG_CONFIG_LIBDIR=$prefix/lib/pkgconfig:$workspace/lib/pkgconfig:$workspace/share/pkgconfig
    if [[ $PATH != "$workspace/bin:"* ]]; then
        export PATH="$workspace/bin:$PATH"
    fi
}
EOF
    } > "$installation/activate.sh"
}

usage() {
    cat <<'EOF'
Usage: bash install.sh [--location DIRECTORY] [--repository URL_OR_DIRECTORY]

Set up the host tools and an isolated Xbox Pacman repository.
EOF
}

main() {
    local location=${XDG_DATA_HOME:-$HOME/.local/share}/xbdk
    local server=https://github.com/XbFoundry/xbdk/releases/download/xbox-packages
    local local_repository parent name
    while (( $# > 0 )); do
        case $1 in
            --location|--repository)
                if [[ -z ${2:-} || $2 == --* ]]; then
                    printf 'Missing value for %s\n' "$1" >&2
                    return 2
                fi
                case $1 in
                    --location) location=$2 ;;
                    --repository) server=$2 ;;
                esac
                shift 2
                ;;
            --help|-h) usage; return 0 ;;
            *) printf 'Unexpected argument: %s\n' "$1" >&2; return 2 ;;
        esac
    done

    case $(uname -s) in
        Linux) host_os=Linux ;;
        Darwin) host_os=macOS ;;
        MINGW*|MSYS*) host_os=Windows ;;
        *) echo 'Run this installer on Linux, macOS, or in MSYS2 UCRT64 on Windows.' >&2; return 1 ;;
    esac

    resolve_repository
    location=$(shell_path "$location")
    parent=$(dirname -- "$location")
    name=$(basename -- "$location")
    mkdir -p -- "$parent"
    installation=$(cd -- "$parent" && pwd -P)/$name
    if [[ $installation =~ [[:space:]#] || $name == . || $name == .. ]]; then
        echo 'Choose a new installation directory with no whitespace or # in its path.' >&2
        return 2
    fi
    if ! mkdir -- "$installation"; then
        printf 'The setup directory already exists. Source its activate.sh or choose a new directory.\n' >&2
        return 1
    fi

    # This trap owns only the new directory created above.
    trap 'rm -rf -- "$installation"' EXIT

    setup_host_tools standalone
    local root=$installation/packages
    mkdir -p -- "$root/var/lib/pacman" "$root/var/cache/pacman/pkg" "$root/var/log" "$root/etc/pacman.d/hooks"
    # MSYS2 mounts may support directory creation without supporting chmod.
    (
        umask 077
        mkdir -- "$root/etc/pacman.d/gnupg"
    )
    write_pacman_config "$installation/pacman.conf" xbox "$server" "$root"
    write_activation "$installation"

    trap - EXIT
    printf '\nSet up Pacman in this shell with\n  source %q\n' "$installation/activate.sh"
    printf 'Install and activate the SDK with\n  xbdk-pacman -Syu xbdk\n  xbdk-activate\n'
}

if [[ ${BASH_SOURCE[0]:-$0} == "$0" ]]; then
    set -euo pipefail
    main "$@"
fi

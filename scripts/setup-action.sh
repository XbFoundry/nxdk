#!/usr/bin/env bash
set -euo pipefail

shell_path() {
    if [[ $RUNNER_OS == Windows ]]; then
        cygpath -u -- "$1"
    else
        printf '%s\n' "$1"
    fi
}

native_path() {
    if [[ $RUNNER_OS == Windows ]]; then
        cygpath -m -- "$1"
    else
        printf '%s\n' "$1"
    fi
}

checkout_revision() {
    local url=$1 revision=$2 destination=$3
    git init -q "$destination" || return
    git -C "$destination" -c protocol.file.allow=never fetch --quiet --depth 1 -- "$url" "$revision" || return
    git -C "$destination" checkout --quiet --detach FETCH_HEAD
}

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=scripts/target-config.sh
source "$script_dir/target-config.sh" "$INPUT_XBOX_ARCH"
# shellcheck source=scripts/setup-action-tools.sh
source "$script_dir/setup-action-tools.sh"

GITHUB_ENV=$(shell_path "$GITHUB_ENV")
GITHUB_OUTPUT=$(shell_path "$GITHUB_OUTPUT")
GITHUB_PATH=$(shell_path "$GITHUB_PATH")
temp_directory=$(shell_path "$RUNNER_TEMP")
if [[ $temp_directory =~ [[:space:]] ]]; then
    echo 'XBDK requires a runner temporary directory without whitespace.' >&2
    exit 1
fi

if [[ -n $INPUT_SDK_REVISION && ! $INPUT_SDK_REVISION =~ ^[a-f0-9]{40}$ ]]; then
    echo 'Set sdk-revision to a full Git commit SHA.' >&2
    exit 2
fi
sdk_repository=${ACTION_REPOSITORY:-$GITHUB_REPOSITORY}
sdk_url=$GITHUB_SERVER_URL/$sdk_repository.git

packages=()
use_packages=false
while IFS= read -r package; do
    if [[ -z $package ]]; then
        continue
    fi
    if [[ ! $package =~ ^[a-z0-9][a-z0-9@._+-]*$ ]]; then
        printf 'Invalid package name: %s\n' "$package" >&2
        exit 2
    fi
    packages+=("$package")
    use_packages=true
done < <(printf '%s\n' "$INPUT_INSTALL" | tr -s '[:space:]' '\n')

installation=$(mktemp -d "$temp_directory/setup-$target.XXXXXX")
sdk=$installation/sdk
package_root=$installation/packages
prefix=$package_root/opt/xbfoundry/$target
mkdir -p "$prefix"

setup_host_tools "$use_packages"

read_repository_asset() {
    local name=$1
    if [[ $server == https://* ]]; then
        curl --proto '=https' --proto-redir '=https' --retry 3 -fsSL \
            -o "$installation/$name" "$server/$name"
    else
        cp -- "$local_repository/$name" "$installation/$name"
    fi
}

install_packages() {
    local configuration=$installation/pacman.conf
    cat > "$configuration" <<EOF
[options]
Architecture = $target

[$target]
SigLevel = Never
Server = $server
EOF
    local result=0
    run_as_root bash "$script_dir/xbdk-pacman.sh" "$package_root" "$configuration" -Sy --noconfirm "$@" || result=$?
    if [[ $RUNNER_OS != Windows ]] && (( EUID != 0 )); then
        run_as_root chown -R "$(id -u):$(id -g)" "$package_root"
    fi
    return "$result"
}

revision=$INPUT_SDK_REVISION
if [[ $use_packages == true ]]; then
    server=${INPUT_REPOSITORY:-$GITHUB_SERVER_URL/$sdk_repository/releases/download/$target-packages}
    if [[ $server == https://* ]]; then
        if [[ $server =~ [[:space:]] ]]; then
            echo 'The repository URL must not contain unescaped whitespace.' >&2
            exit 2
        fi
        server=${server%/}
    else
        local_repository=$(cd -- "$(shell_path "$server")" && pwd -P)
        url_path=$(printf '%s' "$local_repository" | sed 's/%/%25/g; s/ /%20/g; s/#/%23/g; s/?/%3F/g')
        server=file://$url_path
    fi

    read_repository_asset sdk-revision
    read_repository_asset build-context
    published_revision=$(<"$installation/sdk-revision")
    expected_context=$(<"$installation/build-context")
    if [[ ! $published_revision =~ ^[a-f0-9]{40}$ || ! $expected_context =~ ^[a-f0-9]{40}$ ]]; then
        echo 'The package repository has invalid SDK revision or build context metadata.' >&2
        exit 1
    fi
    revision=${revision:-$published_revision}
elif [[ -z $revision ]]; then
    if [[ -e $repo_root/.git ]]; then
        revision=$(git -C "$repo_root" rev-parse HEAD)
    else
        revision=${ACTION_REF:?Cannot determine the action ref}
    fi
fi
checkout_revision "$sdk_url" "$revision" "$sdk"
revision=$(git -C "$sdk" rev-parse HEAD)

if [[ $use_packages == true ]]; then
    actual_context=$(bash "$script_dir/sdk-build-context.sh" "$sdk")
    if [[ $actual_context != "$expected_context" ]]; then
        printf 'The package repository was built for a different SDK than %s.\n' "$revision" >&2
        exit 1
    fi
    install_packages "${packages[@]}"
fi
git -C "$sdk" -c protocol.file.allow=never submodule update --init --recursive --depth 1 --jobs 8

mkdir -- "$installation/bin"
if [[ $RUNNER_OS == Windows ]]; then
    cat > "$installation/bin/nxdk-env.sh" <<'EOF'
# MSYS2's login profile adds host pkg-config directories.
unset PKG_CONFIG_PATH PKG_CONFIG_SYSTEM_INCLUDE_PATH PKG_CONFIG_SYSTEM_LIBRARY_PATH BASH_ENV
EOF
    printf '%s\r\n' '@setlocal' '@set "BASH_ENV=%~dp0nxdk-env.sh"' \
        '@call msys2.cmd %*' '@exit /b %errorlevel%' > "$installation/bin/nxdk.cmd"
else
    cat > "$installation/bin/nxdk" <<'EOF'
#!/bin/sh
exec bash --noprofile --norc -eo pipefail "$@"
EOF
    chmod +x "$installation/bin/nxdk"
fi
add_to_path "$sdk/bin"
add_to_path "$installation/bin"
{
    printf 'XBOX_ARCH=%s\n' "$target"
    printf '%s=%s\n' "$sdk_variable" "$sdk"
    printf 'XBOX_PACKAGE_PREFIX=%s\n' "$prefix"
    printf 'PKG_CONFIG_PATH=\n'
    printf 'PKG_CONFIG_LIBDIR=%s\n' "$prefix/lib/pkgconfig:$sdk/lib/pkgconfig:$sdk/share/pkgconfig"
} >> "$GITHUB_ENV"
{
    printf 'sdk-path=%s\n' "$(native_path "$sdk")"
    printf 'sdk-revision=%s\n' "$revision"
    printf 'package-prefix=%s\n' "$(native_path "$prefix")"
} >> "$GITHUB_OUTPUT"

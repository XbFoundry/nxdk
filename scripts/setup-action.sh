#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=scripts/target-config.sh
source "$script_dir/target-config.sh" "$INPUT_XBOX_ARCH"
# shellcheck source=install.sh
source "$script_dir/../install.sh"

host_os=$RUNNER_OS
GITHUB_ENV=$(shell_path "$GITHUB_ENV")
GITHUB_OUTPUT=$(shell_path "$GITHUB_OUTPUT")
GITHUB_PATH=$(shell_path "$GITHUB_PATH")
temp_directory=$(shell_path "$RUNNER_TEMP")
if [[ $temp_directory =~ [[:space:]] ]]; then
    echo 'XBDK requires a runner temporary directory without whitespace.' >&2
    exit 1
fi

packages=()
while IFS= read -r package; do
    if [[ -n $package ]]; then
        packages+=("$package")
    fi
done < <(printf '%s\n' "$INPUT_INSTALL" | tr -s '[:space:]' '\n')
validate_install_inputs "$INPUT_SDK_REVISION" "${packages[@]+"${packages[@]}"}"

installation=$(mktemp -d "$temp_directory/setup-$target.XXXXXX")
sdk=$installation/sdk
prefix=$installation/packages/opt/xbfoundry/$target
sdk_repository=${ACTION_REPOSITORY:-$GITHUB_REPOSITORY}
server=${INPUT_REPOSITORY:-$GITHUB_SERVER_URL/$sdk_repository/releases/download/$target-packages}

setup_host_tools action
install_sdk "$installation" "$target" "$sdk_package" "$server" \
    "$INPUT_SDK_REVISION" "${packages[@]+"${packages[@]}"}"
revision=$(<"$installation/sdk-revision")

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
for directory in "${host_tool_paths[@]+"${host_tool_paths[@]}"}" "$sdk/bin" "$installation/bin"; do
    printf '%s\n' "$(native_path "$directory")" >> "$GITHUB_PATH"
done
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

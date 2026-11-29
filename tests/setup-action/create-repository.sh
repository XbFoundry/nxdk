#!/usr/bin/env bash
set -euo pipefail

destination=$1
mkdir -p "$destination"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

package() {
    local name=$1 staging=$2 dependency=${3:-}
    local file=$destination/$name-1-1-xbox.pkg.tar.zst
    cat > "$staging/.PKGINFO" <<EOF
pkgname = $name
pkgbase = $name
pkgver = 1-1
pkgdesc = Fixture for the setup action
size = 1
arch = xbox
EOF
    if [[ -n $dependency ]]; then
        printf 'depend = %s\n' "$dependency" >> "$staging/.PKGINFO"
    fi
    bsdtar --zstd -cf "$file" -C "$staging" .PKGINFO opt
}

prefix=opt/xbfoundry/xbox
mkdir -p "$work/dependency/$prefix/share" "$work/primary/$prefix/"{include,lib/pkgconfig}
echo 'XBDK setup action test dependency' > "$work/dependency/$prefix/share/xbdk-setup-smoke-dep.txt"
package xbdk-setup-smoke-dep "$work/dependency"
echo '#define XBDK_SETUP_SMOKE 1' > "$work/primary/$prefix/include/xbdk_setup_smoke.h"
cat > "$work/primary/$prefix/lib/pkgconfig/xbdk-setup-smoke.pc" <<'EOF'
prefix=${pcfiledir}/../..
includedir=${prefix}/include

Name: xbdk-setup-smoke
Description: Fixture for the setup action
Version: 1
Cflags: -I${includedir}
EOF
package xbdk-setup-smoke "$work/primary" xbdk-setup-smoke-dep

repo-add "$destination/xbox.db.tar.gz" "$destination/"*.pkg.tar.zst
rm -- "$destination/xbox.db" "$destination/xbox.files"
cp -- "$destination/xbox.db.tar.gz" "$destination/xbox.db"
git -c safe.directory="$PWD" rev-parse HEAD > "$destination/sdk-revision"
export GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=safe.directory GIT_CONFIG_VALUE_0="$PWD"
bash scripts/sdk-build-context.sh "$PWD" > "$destination/build-context"

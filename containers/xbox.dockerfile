# syntax=docker/dockerfile:1
FROM archlinux/archlinux:base-devel AS xbox-tools

RUN pacman -Syu --needed --noconfirm \
        alsa-lib \
        clang \
        cmake \
        curl \
        git \
        jq \
        libglvnd \
        libpulse \
        libusb \
        libxcursor \
        libxi \
        libxinerama \
        libxkbcommon \
        libxrandr \
        lld \
        llvm \
        mesa \
        nasm \
        perl \
        pkgconf \
        python \
        unzip \
        xdotool \
        xorg-server-xvfb \
    && pacman -Scc --noconfirm

FROM xbox-tools AS xemu-release
WORKDIR /tmp
SHELL ["/bin/bash", "-o", "pipefail", "-c"]
RUN <<'EOF'
set -eu

# Resolve the latest stable release through GitHub's public release pages.
repo=https://github.com/xemu-project/xemu
release=$(curl --proto '=https' --proto-redir '=https' --retry 2 --retry-all-errors -fsSLI \
    -o /dev/null -w '%{url_effective}' "$repo/releases/latest")
tag=${release#"$repo/releases/tag/"}
if ! printf '%s\n' "$tag" | grep -Eq '^v?[0-9][A-Za-z0-9._-]*$'; then
    echo "Unexpected xemu release URL: $release" >&2
    exit 1
fi
asset="xemu-${tag#v}-x86_64.AppImage"
curl --proto '=https' --proto-redir '=https' --retry 2 --retry-all-errors -fsSL \
    "$repo/releases/expanded_assets/$tag" -o xemu-assets.html

digest=$(python - "$asset" <<'PY'
import re
import sys
from html.parser import HTMLParser
from pathlib import Path

asset = sys.argv[1]
digests = []


class AssetDigestParser(HTMLParser):
    def handle_starttag(self, tag, attrs):
        if tag != "clipboard-copy":
            return
        attrs = dict(attrs)
        if attrs.get("aria-label") == f"Copy to clipboard digest for {asset}":
            digest = re.fullmatch(r"sha256:([0-9a-f]{64})", attrs.get("value") or "")
            if digest:
                digests.append(digest[1])


AssetDigestParser().feed(Path("xemu-assets.html").read_text(encoding="utf-8"))
if len(digests) != 1:
    sys.exit(f"Expected one published SHA-256 for {asset}, found {len(digests)}")
print(digests[0])
PY
)

echo "Downloading $asset"
curl --proto '=https' --proto-redir '=https' --retry 2 --retry-all-errors -fsSL \
    "$repo/releases/download/$tag/$asset" -o xemu.AppImage
printf '%s  xemu.AppImage\n' "$digest" | sha256sum --check --strict
chmod +x xemu.AppImage
./xemu.AppImage --appimage-extract >/dev/null
chmod -R a+rX squashfs-root
mv squashfs-root /opt/xemu
rm xemu.AppImage xemu-assets.html
EOF

FROM xbox-tools
COPY --from=xemu-release /opt/xemu /opt/xemu

COPY --chmod=755 xbox/xemu.sh /usr/local/bin/xemu
RUN groupadd --gid 1000 xbdk \
    && useradd --create-home --uid 1000 --gid 1000 xbdk
USER 1000:1000
WORKDIR /home/xbdk

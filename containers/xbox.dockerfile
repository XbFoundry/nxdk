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
RUN --mount=type=secret,id=github_api_auth <<'EOF'
set -eu

set --
if [ -s /run/secrets/github_api_auth ]; then
    set -- -H @/run/secrets/github_api_auth
fi
curl --proto "=https" --proto-redir "=https" --retry 2 --retry-all-errors -fsSL "$@" \
    https://api.github.com/repos/xemu-project/xemu/releases/latest -o xemu-release.json
jq -e '
    .tag_name as $tag
    | .assets[]
    | select(.name == ("xemu-" + ($tag | ltrimstr("v")) + "-x86_64.AppImage"))
' xemu-release.json > xemu-asset.json
url=$(jq -er '.browser_download_url' xemu-asset.json)
digest=$(jq -er '.digest | capture("^sha256:(?<sha>[a-f0-9]{64})$").sha' xemu-asset.json)
curl --proto "=https" --proto-redir "=https" --retry 2 --retry-all-errors -fsSL \
    "$url" -o xemu.AppImage
printf '%s  xemu.AppImage\n' "$digest" > xemu.sha256
sha256sum --check --strict xemu.sha256
chmod +x xemu.AppImage
./xemu.AppImage --appimage-extract >/dev/null
chmod -R a+rX squashfs-root
mv squashfs-root /opt/xemu
rm xemu.AppImage xemu.sha256 xemu-release.json xemu-asset.json
EOF

FROM xbox-tools
COPY --from=xemu-release /opt/xemu /opt/xemu

COPY --chmod=755 xbox/xemu.sh /usr/local/bin/xemu
RUN groupadd --gid 1000 xbdk \
    && useradd --create-home --uid 1000 --gid 1000 xbdk
USER 1000:1000
WORKDIR /home/xbdk

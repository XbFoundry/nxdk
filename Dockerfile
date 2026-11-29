# SPDX-License-Identifier: CC0-1.0

# SPDX-FileCopyrightText: 2020-2026 Stefan Schmidt

FROM archlinux/archlinux:base-devel AS xbox-package-builder

RUN pacman -Syu --needed --noconfirm \
        clang \
        llvm \
    && pacman -Scc --noconfirm

COPY bin/ /sdk/bin/
COPY lib/ /sdk/lib/
COPY scripts/xbdk-pacman.sh /usr/local/bin/xbdk-pacman
ENV NXDK_DIR=/sdk

WORKDIR /recipes/zlib
COPY pkgbuilds/zlib/ ./
RUN useradd --create-home packager \
    && chown -R packager:packager . \
    && printf '%s\n' 'source /etc/makepkg.conf' 'CARCH=xbox' > /tmp/makepkg-xbox.conf \
    && runuser -u packager -- makepkg --config /tmp/makepkg-xbox.conf --noconfirm \
    && printf '%s\n' '[options]' 'Architecture = xbox' 'SigLevel = Never' > /tmp/pacman-xbox.conf \
    && bash /usr/local/bin/xbdk-pacman /packages /tmp/pacman-xbox.conf -U --noconfirm ./*.pkg.tar.zst

FROM scratch AS xbox-packages
COPY --from=xbox-package-builder /packages/opt/xbfoundry/xbox/ /

FROM ghcr.io/xboxdev/nxdk-buildbase:git-d43557df AS builder

COPY ./ /usr/src/nxdk/
COPY --from=xbox-packages / /opt/xbfoundry/xbox/
ENV NXDK_DIR=/usr/src/nxdk XBOX_PACKAGE_PREFIX=/opt/xbfoundry/xbox
WORKDIR /usr/src/nxdk
RUN make tools -j"$(nproc)"
ARG buildparams
RUN eval "$(./bin/activate -s)" && eval "make NXDK_ONLY=y $buildparams -j$(nproc)"


FROM ghcr.io/xboxdev/nxdk-runbase:git-d43557df

COPY --from=builder /usr/src/nxdk/ /usr/src/nxdk/
COPY --from=xbox-packages / /opt/xbfoundry/xbox/
ENV NXDK_DIR=/usr/src/nxdk XBOX_PACKAGE_PREFIX=/opt/xbfoundry/xbox

WORKDIR /usr/src/app

ENTRYPOINT ["/usr/src/nxdk/docker_entry.sh"]

# Keep the image's existing OCI metadata under Common Lint's strict label policy.
# hadolint ignore=DL3050
LABEL org.opencontainers.image.documentation='https://github.com/XboxDev/nxdk/wiki' \
      org.opencontainers.image.licenses='(Apache-2.0 AND BSD-3-Clause AND CC0-1.0 AND GPL-2.0-or-later AND MIT)' \
      org.opencontainers.image.source='https://github.com/XbFoundry/xbdk' \
      org.opencontainers.image.url='https://github.com/XbFoundry/xbdk' \
      org.opencontainers.image.vendor='XboxDev'

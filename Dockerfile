# SPDX-License-Identifier: CC0-1.0

# SPDX-FileCopyrightText: 2020-2026 Stefan Schmidt

FROM ghcr.io/xboxdev/nxdk-buildbase:git-d43557df AS builder

COPY ./ /usr/src/nxdk/
ENV NXDK_DIR=/usr/src/nxdk
WORKDIR /usr/src/nxdk
RUN make tools -j"$(nproc)"
ARG buildparams
RUN eval "$(./bin/activate -s)" && eval "make NXDK_ONLY=y $buildparams -j$(nproc)"


FROM ghcr.io/xboxdev/nxdk-runbase:git-d43557df

COPY --from=builder /usr/src/nxdk/ /usr/src/nxdk/
ENV NXDK_DIR=/usr/src/nxdk

WORKDIR /usr/src/app

ENTRYPOINT ["/usr/src/nxdk/docker_entry.sh"]

# Keep the image's existing OCI metadata under Common Lint's strict label policy.
# hadolint ignore=DL3050
LABEL org.opencontainers.image.documentation='https://github.com/XboxDev/nxdk/wiki' \
      org.opencontainers.image.licenses='(Apache-2.0 AND BSD-3-Clause AND CC0-1.0 AND GPL-2.0-or-later AND MIT)' \
      org.opencontainers.image.source='https://github.com/XboxDev/nxdk.git' \
      org.opencontainers.image.url='https://github.com/XboxDev/nxdk.git' \
      org.opencontainers.image.vendor='XboxDev'

# SPDX-License-Identifier: GPL-3.0-only
# Node for development, started by tools/dev/node.sh
FROM node:24-bookworm-slim@sha256:57701ab7c5e907b8a28c043c4ae5dad66156fc2016bc05602f07d688cf2c0202
RUN apt-get update \
  && apt-get install -y --no-install-recommends 7zip ca-certificates curl git unzip \
  && rm -rf /var/lib/apt/lists/* \
  && git config --system --add safe.directory /work \
  && mkdir -p /work/node_modules \
  && chown -R node:node /work
WORKDIR /work
USER node

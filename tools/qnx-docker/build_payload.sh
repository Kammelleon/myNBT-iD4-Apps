#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build the Apps Manager payload on this Mac with a Linux QNX SDP 6.5.0 container.
# Needs: Docker, the official SDP ISO (qnx_linux_setup.jar), a QNX licence key, and
# local/hmi-libs/{libAppFramework.A.so,libCoreFramework.A.so} from the head unit.
#
# usage:
#   NBT_QNX_ISO=/path/to/iso-or-folder NBT_QNX_KEY=XXXX-... tools/qnx-docker/build_payload.sh
# optional: NBT_QNX_IMAGE=qnx650-sdk  NBT_QNX_CONFIG=local/qnxconfig
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
DOCKER_SRC="$ROOT/tools/qnx-docker/qnx650-docker"
IMAGE=${NBT_QNX_IMAGE:-qnx650-sdk}
CONFIG=${NBT_QNX_CONFIG:-$ROOT/local/qnxconfig}
ISO=${NBT_QNX_ISO:?set NBT_QNX_ISO to the mounted ISO folder or a directory with qnx_linux_setup.jar}
KEY=${NBT_QNX_KEY:?set NBT_QNX_KEY to the QNX licence key}

if [ ! -f "$ISO/qnx_linux_setup.jar" ]; then
  echo "qnx_linux_setup.jar not found under $ISO" >&2
  exit 1
fi
if [ ! -f "$ROOT/local/hmi-libs/libAppFramework.A.so" ] || [ ! -f "$ROOT/local/hmi-libs/libCoreFramework.A.so" ]; then
  echo "copy libAppFramework.A.so and libCoreFramework.A.so from the NBT into local/hmi-libs/" >&2
  exit 1
fi
if [ ! -d "$DOCKER_SRC/.git" ]; then
  git clone --depth 1 https://github.com/tom-pryor/qnx650-docker.git "$DOCKER_SRC"
fi

# extract the Linux host + x86 target only; no key is baked into the image
if ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
  docker build --platform linux/386 --build-context "sdp=$ISO" \
    --build-arg TARGET_ARCHS=x86 -t "$IMAGE" "$DOCKER_SRC"
fi

if [ ! -f "$CONFIG/license/licenses" ]; then
  mkdir -p "$CONFIG"
  (cd "$DOCKER_SRC" && ./make-license.sh "$ISO" "$KEY" "$CONFIG")
fi

# Debian userland with Python, Pillow and Node on top of the same SDP tree
BUILDER=${IMAGE}-builder
if ! docker image inspect "$BUILDER" >/dev/null 2>&1; then
  docker build --platform linux/386 -t "$BUILDER" - <<EOF
FROM $IMAGE
USER root
RUN apt-get update -qq \\
 && apt-get install -y -qq --no-install-recommends python3 python3-pil nodejs npm ca-certificates \\
 && rm -rf /var/lib/apt/lists/*
ENV NBT_QNX650=/opt/qnx650 QNX_CONFIGURATION=/etc/qnx
WORKDIR /src
EOF
fi

docker run --rm --platform linux/386 \
  -u "$(id -u):$(id -g)" \
  -v "$ROOT:/src" \
  -v "$CONFIG/license:/etc/qnx/license" \
  -e NBT_QNX650=/opt/qnx650 \
  -e QNX_CONFIGURATION=/etc/qnx \
  -w /src \
  "$BUILDER" \
  python3 -B tools/build/build_manager_payload.py --hmi-libs local/hmi-libs

echo "payload ready under $ROOT/build/payload"

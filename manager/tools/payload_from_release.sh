#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Put the head unit files of an official release into build/payload, so `npm start` works on macOS or Linux
# without the QNX SDP. The files come from the release's Windows exe, checked against its SHA256SUMS.txt.
# usage: sh manager/tools/payload_from_release.sh [version]   (default: the version in package.json)
# needs: curl, 7-Zip (7zz or 7z), shasum or sha256sum
set -eu

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
VERSION=${1:-$(sed -n 's/^ *"version": *"\([^"]*\)".*/\1/p' "$ROOT/package.json" | head -n 1)}
case $VERSION in
  *[!0-9.]*|'') echo "bad version: $VERSION" >&2; exit 1 ;;
esac
EXE=myNBT-Apps-Manager-$VERSION.exe
URL=https://github.com/Kammelleon/myNBT-iD4-Apps/releases/download/v$VERSION

SEVEN=$(command -v 7zz || command -v 7z || true)
[ -n "$SEVEN" ] || { echo "7-Zip not found: brew install sevenzip (macOS) or apt install 7zip (Linux)" >&2; exit 1; }
if command -v shasum >/dev/null; then SUM="shasum -a 256"; else SUM=sha256sum; fi

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
echo "Downloading $EXE ..."
curl -fL --progress-bar -o "$WORK/$EXE" "$URL/$EXE"
curl -fsSL -o "$WORK/SHA256SUMS.txt" "$URL/SHA256SUMS.txt"

EXPECTED=$(grep " \*\{0,1\}$EXE\$" "$WORK/SHA256SUMS.txt" | cut -d ' ' -f 1)
ACTUAL=$($SUM "$WORK/$EXE" | cut -d ' ' -f 1)
[ -n "$EXPECTED" ] && [ "$EXPECTED" = "$ACTUAL" ] || { echo "checksum mismatch for $EXE" >&2; exit 1; }
echo "Checksum OK: $ACTUAL"

# the portable exe is an installer archive that holds the app as app-64.7z
"$SEVEN" x -y -bd -o"$WORK/exe" "$WORK/$EXE" '$PLUGINSDIR/app-64.7z' >/dev/null
"$SEVEN" x -y -bd -o"$WORK/app" "$WORK/exe/\$PLUGINSDIR/app-64.7z" 'resources/payload/*' >/dev/null
[ -d "$WORK/app/resources/payload" ] || { echo "no payload in $EXE" >&2; exit 1; }

rm -rf "$ROOT/build/payload"
mkdir -p "$ROOT/build"
cp -R "$WORK/app/resources/payload" "$ROOT/build/payload"
echo "build/payload now holds the apps of release $VERSION."
if [ "$(git -C "$ROOT" describe --tags --exact-match 2>/dev/null || true)" != "v$VERSION" ]; then
  echo "Note: the source is not at tag v$VERSION. Run the Manager from that tag (git checkout v$VERSION) so its"
  echo "checks match these files."
fi

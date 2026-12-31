#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Puts the head unit files of the official release into build/payload. Run it with tools/dev/node.sh.
set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"
version=$(node -p 'require("./package.json").version')
base="https://github.com/Kammelleon/myNBT-iD4-Apps/releases/download/v$version"
exe="myNBT-Apps-Manager-$version.exe"

# the installer code and the files it copies belong to the same release
if ! git diff --quiet "v$version" -- 'apps/*/installer' 'apps/*/app.json'; then
  echo "The installer code differs from release $version, so its files do not fit." >&2
  exit 1
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
curl --fail --location --silent --show-error --output "$work/$exe" "$base/$exe"
curl --fail --location --silent --show-error --output "$work/SHA256SUMS.txt" "$base/SHA256SUMS.txt"
(cd "$work" && grep -F "$exe" SHA256SUMS.txt | tr -d '\r' | sha256sum --check --strict -)

7zz x -y -bso0 -o"$work/exe" "$work/$exe"
inner=$(find "$work/exe" -name 'app-64.7z' | head -n 1)
[ -z "$inner" ] || 7zz x -y -bso0 -o"$work/exe" "$inner" 'resources/payload'
found=$(find "$work/exe" -type d -path '*resources/payload' | head -n 1)
[ -n "$found" ] || { echo "The release holds no payload folder." >&2; exit 1; }

mkdir -p build
rm -rf build/payload
cp -R "$found" build/payload
ls build/payload

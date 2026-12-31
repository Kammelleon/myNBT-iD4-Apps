#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Fetches the plugin's iOS build of Node on the Mac without running Node: the plugin's own script needs it.
# Run it after every npm install, then "npx cap sync ios" in the container. usage: fetch-ios-node.sh [folder of the app]
set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
plugin=$root/${1:-mobile/native}/node_modules/@capawesome/capacitor-nodejs
version=24.5.0-capawesome.1
sha256=dc7f0c6687510d8afcef7fa704a527dc802c9d1bbd095bbdff10d5ee41d9fbc7
url=https://github.com/capawesome-team/nodejs-mobile/releases/download/v$version/nodejs-mobile-v$version-ios.zip

for expected in "$version" "$sha256"; do
  if ! grep -q "'$expected'" "$plugin/scripts/postinstall.js"; then
    echo "The plugin now expects another Node than $expected." >&2
    exit 1
  fi
done
if [ -d "$plugin/ios/libnode/NodeMobile.xcframework" ]; then echo "Node is already there."; exit 0; fi

folder=$(mktemp -d)
trap 'rm -rf "$folder"' EXIT
curl --fail --location --silent --show-error --output "$folder/node.zip" "$url"
echo "$sha256  $folder/node.zip" | shasum -a 256 -c -
mkdir -p "$plugin/ios/libnode"
unzip -q "$folder/node.zip" -d "$plugin/ios/libnode"
echo "Node $version is in place."

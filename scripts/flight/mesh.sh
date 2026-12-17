#!/bin/bash
# Run from the site root. Outputs a little-endian triangle stream.
set -euo pipefail
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
flags=(-std=c++17 -O2)
if [[ $(uname) == Darwin ]]; then
  flags+=(-isystem "$(xcrun --show-sdk-path)/usr/include/c++/v1")
fi
clang++ "${flags[@]}" scripts/flight/world.cpp -o "$work/world"
"$work/world" | gzip -9n > "$work/world.gz"
mv "$work/world.gz" flight/world.gz

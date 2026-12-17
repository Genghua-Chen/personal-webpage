#!/usr/bin/env bash
# Legacy CPU-only preview. Use mesh.sh and record.cjs for the live scene.
# Run from the project root with clang++, Node + sharp and FFmpeg installed.
set -euo pipefail
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
node scripts/flight/maps.cjs "$work"
flags=(-std=c++17 -O3 -ffast-math)
if [[ $(uname) == Darwin ]]; then
  flags+=(-isystem "$(xcrun --show-sdk-path)/usr/include/c++/v1")
fi
clang++ "${flags[@]}" scripts/flight/render.cpp -o "$work/render"
encoder=${FFMPEG:-ffmpeg}
# Each segment starts on a keyframe. Render in parallel to bound peak RAM.
pids=()
for start in 0 222 444 666; do
  "$work/render" "$work" 1440 60 "$start" "$((start + 222))" 1 |
    "$encoder" -nostdin -y -loglevel error -f rawvideo -s 1440x810 -pix_fmt rgb24 -r 60 -i - \
    -c:v libx264 -threads 2 -preset fast -crf 21 -maxrate 10M -bufsize 5M -pix_fmt yuv420p \
    -an "$work/$start.mp4" &
  pids+=("$!")
  echo "file '$work/$start.mp4'" >>"$work/segments.txt"
done
for pid in "${pids[@]}"; do wait "$pid"; done
"$encoder" -loglevel error -y -f concat -safe 0 -i "$work/segments.txt" -c copy -movflags +faststart "$work/river.mp4"
"$encoder" -loglevel error -y -i "$work/river.mp4" -frames:v 1 -q:v 3 flight/poster.jpg
mv "$work/river.mp4" flight/river.mp4

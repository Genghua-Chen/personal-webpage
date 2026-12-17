# Homepage flight

Use a local HTTP server from the project root. The homepage starts the WebGL 2 flight on each load. The reduced motion preference skips the intro. If graphics initialization fails, the page plays the rendered MP4.

Open `/?studio=1` with WebGL 2 enabled. Drag the timeline to seek. Drag on the scene to turn the camera and use the wheel to move sideways during the first 9.6 seconds. Select either landmark to orbit it and use the wheel to change the distance. The studio hides foreground obstructions in orbit mode. Reset returns to the flight path. Escape exits to the homepage.

- Edit the landscape, buildings, boats and geometry groups in `scripts/flight/world.cpp`. The dinosaur and island profiles are in `scripts/flight/landmarks.h`. Common geometry primitives, bridge, tower and the painted office projection are in `scripts/flight/render.cpp`.
- Run `bash scripts/flight/mesh.sh` from the site root with Clang and gzip. The generated `flight/world.gz` contains triangles with little-endian 20-byte vertices. The position, texture coordinates, material, intensity and motion group correspond to the vertex attributes in `flight/live.js`.
- Edit camera tracking and controls in `flight/live.js`, materials and lighting in `flight/shaders.js`, and the final approach and real webpage overlay in `opening.js`.
- Run `node scripts/flight/record.cjs` with Playwright, Chrome and FFmpeg available to rebuild the fallback and poster. Set FFMPEG to the encoder path if needed. The blank display is intentional in the video file. The live webpage is projected separately.

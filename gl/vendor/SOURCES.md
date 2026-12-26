# Vendored sources

- `include/`: EGL, OpenGL ES 3 and KHR headers from ANGLE 2a315502958c. Licenses are in `ANGLE-LICENSES`.
- `win-x64/libEGL.dll` and `win-x64/libGLESv2.dll`: ANGLE from headless-gl v10.0.0-rc.4. They are not in git. `sh gl/fetch-angle.sh [FOLDER]` downloads them and checks the hashes. `sh release/build.sh` ships them beside `bloodframes.exe`. Part 2 of `THIRD_PARTY_NOTICES` has the licenses of everything in them. If the DLL source changes, change that part too.
- `three/` and `models/`: used only by the tests. `sh setup-tests.sh` downloads them and checks the hashes. three.js is MIT. CesiumMan is CC-BY 4.0, by Cesium.

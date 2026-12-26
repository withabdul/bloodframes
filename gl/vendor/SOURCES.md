# Vendored sources

- `include/`: EGL, OpenGL ES 3 and KHR headers from ANGLE 2a315502958c. Licenses are in `ANGLE-LICENSES`.
- `win-x64/libEGL.dll` and `win-x64/libGLESv2.dll`: ANGLE from headless-gl v10.0.0-rc.4. They are not in git. `sh gl/fetch-angle.sh [FOLDER]` downloads them and checks the hashes. A release must ship them beside `bloodframes.exe` together with `ANGLE-LICENSES`.
- `three/` and `models/`: used only by the tests. `sh gl/fetch-three.sh` downloads them and checks the hashes. three.js is MIT. CesiumMan is CC-BY 4.0, by Cesium.

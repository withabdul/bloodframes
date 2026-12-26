# Vendored sources

- `include/`: EGL, OpenGL ES 3 and KHR headers from ANGLE 2a315502958c. Licenses are in `ANGLE-LICENSES`.
- `win-x64/libEGL.dll` and `win-x64/libGLESv2.dll`: ANGLE. They are not in git. There are two ways to get them:
  - `sh gl/angle/build.sh` builds them from the official ANGLE source at commit 2a315502958c and puts `own-build.txt` beside them. This file has the commits, the compiler versions and the hashes. A release uses only these files. Part 2 of `THIRD_PARTY_NOTICES` has the licenses of everything in them. If you change a pin or a build option, examine that part again.
  - `sh gl/fetch-angle.sh [FOLDER]` keeps or copies our own build if it is there. If not, it downloads the files of headless-gl v10.0.0-rc.4 and checks the hashes. These files are ANGLE 2a315502958c with the patches of Electron 45.8.2, and we did not examine those patches. Use them for development only. `ANGLE-LICENSES` has their licenses. When a release hosts our own files, this download must change to them.
- `three/` and `models/`: used only by the tests. `sh setup-tests.sh` downloads them and checks the hashes. three.js is MIT. CesiumMan is CC-BY 4.0, by Cesium.

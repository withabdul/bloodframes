# Vendored sources

- `include/webgpu/`: `webgpu.h` and `wgpu.h` from wgpu-native v29.0.1.1. Part 3 of `THIRD_PARTY_NOTICES` has their licenses.
- `win-x64/wgpu_native.dll`: wgpu-native v29.0.1.1. It is not in git. There are two ways to get it:
  - `sh gpu/wgpu/link.sh` links it from the official static library and puts `own-build.txt` beside it. This file has the recipe, the tool versions and the hash. A release uses only this file. If you change the version, examine the licenses in part 3 of `THIRD_PARTY_NOTICES` again.
  - `sh gpu/fetch-wgpu.sh [FOLDER]` keeps or copies our own file if it is there. If not, it downloads the official DLL and checks the hash. That DLL needs the Visual C++ runtime on the PC. Use it for development only.

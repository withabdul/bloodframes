wgpu_release=https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.1.1
case "$(uname -s)-$(uname -m)" in
    Linux-x86_64)
        wgpu_zip=wgpu-linux-x86_64-release.zip
        wgpu_zip_hash=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
        wgpu_file=libwgpu_native.so
        wgpu_file_hash=be0d8270dd9d78e1039eeb413ee21be8a89776a752e56d6b0f57eefbbc2d749c
        ;;
    Linux-aarch64 | Linux-arm64)
        wgpu_zip=wgpu-linux-aarch64-release.zip
        wgpu_zip_hash=015fcdf1dbae82e614a783cc38017e5399ae0927a889fe9b69c9b664bc61b47a
        wgpu_file=libwgpu_native.so
        wgpu_file_hash=51d8a711c9a687f824712c42a206800b69f14eff8667a88f2f86936cdef0ebd0
        ;;
    Darwin-arm64)
        wgpu_zip=wgpu-macos-aarch64-release.zip
        wgpu_zip_hash=a5797a37b1adf720bcd5dcffb291edbbd5b7b14be0a3874c28e6393a655a7a3e
        wgpu_file=libwgpu_native.dylib
        wgpu_file_hash=e72e8f1777dd0315bfee91c6b7e7b105234d5c1cc1621db4cf92ffee2ac2ae32
        ;;
esac

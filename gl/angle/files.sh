angle_source=https://raw.githubusercontent.com/stackgl/headless-gl/v10.0.0-rc.4/deps
swiftshader_files=
case "$(uname -s)-$(uname -m)" in
    MINGW* | MSYS* | CYGWIN*)
        angle_system=win-x64
        angle_files='windows/dll/libEGL.dll 0eeae5b9d2a95fe6c0d2ef0166b205ffcd10e46f877e5fe6d1ed399e79c1fe66
windows/dll/libGLESv2.dll cae78cf1c0a6f7641ce1ff562ccb8d8f7664daa7336c43d5313b3f7922dfae09'
        ;;
    Linux-x86_64)
        angle_system=linux
        angle_files='linux/so/libEGL.so 217e42a5e237cf3da1c4cb0522365f1fc6e8be5d1ab107c3d7bcea7ced364754
linux/so/libGLESv2.so 2ef5472e84f60c463cb7765d029958ae3dbb44e53aabfe7e118431ec89791f0b'
        swiftshader_files='linux/so/libvk_swiftshader.so 56db48d021fc047b2384ffb5b92dfd03a19a81aedca5efd160075ce918b4c137
linux/so/libvulkan.so.1 f42c1ff3ead4f11329d1c2872f7fa006a4fce349045a226c40a3819d87500379
linux/so/vk_swiftshader_icd.json c9eef28b6b984fec220ef0abfecc40b502d46946706e47bfe97707027cb818bd'
        ;;
    Linux-aarch64 | Linux-arm64)
        angle_system=linux
        angle_files='linux-arm64/so/libEGL.so 6a7234e2ef3b236b6b83e87891923a846a1f1dfda66af580da323b180c0e173e
linux-arm64/so/libGLESv2.so 433c1648b534174dcfc048ddd704daaa8330d67b26260ee12aa955a87bf09f43'
        swiftshader_files='linux-arm64/so/libvk_swiftshader.so ba8ac1f0a4148cce0f2c1b51226736442adcb1b1142e17af3f09cbce610112e3
linux-arm64/so/libvulkan.so.1 8c7b1f9e570c182253d3ba61b895fe56d6640e7a5c33f49d37045f992f9ba728
linux-arm64/so/vk_swiftshader_icd.json c9eef28b6b984fec220ef0abfecc40b502d46946706e47bfe97707027cb818bd'
        ;;
    Darwin-arm64)
        angle_system=mac
        angle_files='darwin-arm64/dylib/libEGL.dylib 1c0cd5ca27aab59fb8f6ca247f24969a659675824e61c2263960183092533c77
darwin-arm64/dylib/libGLESv2.dylib 64dd6acd78d008ed7c2617f67d99389056bf9092f09f201256466ec60bfc5d13'
        ;;
    *)
        echo "There are no WebGL and WebGPU files for $(uname -s) $(uname -m)" >&2
        exit 1
        ;;
esac

angle_hash() {
    if command -v sha256sum >/dev/null 2>&1; then sha256sum < "$1"; else shasum -a 256 < "$1"; fi | cut -d ' ' -f 1
}
get_angle() {
    echo "$2" | while read -r path hash; do
        [ -n "$path" ] || continue
        name=${path##*/}
        if [ -f "$1/$name" ] && [ "$(angle_hash "$1/$name")" = "$hash" ]; then continue; fi
        curl -fsSL --retry 5 "$angle_source/$path" -o "$1/$name.part" || { rm -f "$1/$name.part"; echo "$path could not be downloaded" >&2; exit 1; }
        if [ "$(angle_hash "$1/$name.part")" != "$hash" ]; then
            rm -f "$1/$name.part"
            echo "$name has a wrong hash, so it was deleted" >&2
            exit 1
        fi
        mv "$1/$name.part" "$1/$name"
    done
}

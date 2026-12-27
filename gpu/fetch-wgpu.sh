#!/bin/sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../gl/angle/files.sh"
if [ "$angle_system" != win-x64 ]; then
    . "$here/wgpu/files.sh"
    folder=${1:-"$here/vendor/$angle_system"}
    mkdir -p "$folder"
    folder=$(cd "$folder" && pwd)
    if ! { [ -f "$folder/$wgpu_file" ] && [ "$(angle_hash "$folder/$wgpu_file")" = "$wgpu_file_hash" ]; }; then
        work=$(mktemp -d)
        trap 'rm -rf "$work"' EXIT
        curl -fsSL --retry 5 "$wgpu_release/$wgpu_zip" -o "$work/wgpu.zip" || { echo "$wgpu_zip could not be downloaded" >&2; exit 1; }
        [ "$(angle_hash "$work/wgpu.zip")" = "$wgpu_zip_hash" ] || { echo "$wgpu_zip has a wrong hash, so it is not used" >&2; exit 1; }
        unzip -q "$work/wgpu.zip" "lib/$wgpu_file" -d "$work"
        cp "$work/lib/$wgpu_file" "$folder/"
    fi
    get_angle "$folder" "$swiftshader_files"
    echo "wgpu-native from its official release is ready in $folder"
    exit 0
fi
own=$here/vendor/win-x64
. "$here/wgpu/pins.sh"
folder=${1:-"$own"}
mkdir -p "$folder"
folder=$(cd "$folder" && pwd)
if has_own_wgpu "$own"; then
    [ "$folder" = "$own" ] || cp "$own/wgpu_native.dll" "$folder/"
    echo "wgpu-native from gpu/wgpu/link.sh is ready in $folder"
    exit 0
fi
if ! { [ -f "$folder/wgpu_native.dll" ] && [ "$(hash_of "$folder/wgpu_native.dll")" = "$wgpu_dll_hash" ]; }; then
    work=$(mktemp -d)
    trap 'rm -rf "$work"' EXIT
    get_wgpu "$work"
    cp "$work/files/lib/wgpu_native.dll" "$folder/"
fi
echo "wgpu-native $wgpu_version is ready in $folder. It is for development only. A release needs sh gpu/wgpu/link.sh"

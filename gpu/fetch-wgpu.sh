#!/bin/sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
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

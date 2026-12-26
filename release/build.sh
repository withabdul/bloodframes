#!/bin/sh
set -e
cd "$(dirname "$0")/.."
stop() { echo "$1" >&2; exit 1; }
quiet() {
    log=$("$@" 2>&1) || { echo "$log" >&2; stop "This step failed: $*"; }
}
angle=gl/vendor/win-x64
out=out/release
zip_tool=$(cygpath -u "$SYSTEMROOT")/System32/tar.exe
[ -x "$zip_tool" ] || stop "$zip_tool is missing"
recipe=gl/angle
. "$recipe/record.sh"
is_current_build "$angle" || stop "A release needs our own ANGLE files, made from the current recipe in $recipe. Run: sh gl/angle/build.sh"
(. gpu/wgpu/pins.sh && is_current_wgpu "$(pwd)/gpu") || stop "A release needs our own wgpu-native file, made from the current recipe in gpu/wgpu. Run: sh gpu/wgpu/link.sh"
mkdir -p "$out"
stage=$(mktemp -d "$out/stage.XXXXXX")
trap 'rm -rf "$stage"' EXIT
quiet blood build --release -o "$stage/bloodframes.exe"
version=$("$stage/bloodframes.exe" --version)
version=${version#bloodframes }
case $version in ''|*[!0-9A-Za-z.-]*) stop "The program gave a wrong version: $version" ;; esac
name=bloodframes-$version-windows-x64
mkdir "$stage/$name"
mv "$stage/bloodframes.exe" "$stage/$name/"
cp "$angle/libEGL.dll" "$angle/libGLESv2.dll" gpu/vendor/win-x64/wgpu_native.dll LICENSE THIRD_PARTY_NOTICES "$stage/$name/"
cp -r release/sample "$stage/$name/sample"
mkdir "$stage/$name/docs" "$stage/$name/skills"
cp docs/*.md "$stage/$name/docs/"
cp -r skills/bloodframes "$stage/$name/skills/"
sed "s/VERSION/$version/" release/README.txt > "$stage/$name/README.txt"
"$zip_tool" -a -cf "$stage/$name.zip" -C "$stage" "$name"
sh release/check.sh "$stage/$name.zip"
mv -f "$stage/$name.zip" "$out/$name.zip"
echo "wrote $out/$name.zip ($(wc -c < "$out/$name.zip") bytes)"

#!/bin/sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
repository=$(cd "$here/../.." && pwd)
. "$here/pins.sh"
recipe=$here
. "$here/record.sh"
stop() { echo "$1" >&2; exit 1; }
quiet() {
    log=$("$@" 2>&1) || { echo "$log" >&2; stop "This step failed: $*"; }
}
windows_path() { cygpath -m "$1"; }
newest() { ls "$1" 2>/dev/null | sort -V | tail -1; }

jobs=${ANGLE_JOBS:-5}
work=$repository/out/angle-work
root=$work/root
products=$repository/out/angle
export TMP="$work/tmp" TEMP="$work/tmp" PYTHONDONTWRITEBYTECODE=1
mkdir -p "$work/tmp" "$work/downloads" "$work/tools" "$products"

for tool in git curl sha256sum cygpath python; do
    command -v "$tool" >/dev/null 2>&1 || stop "$tool is missing. Run this script in Git Bash, with Python 3 in the PATH"
done
python -c 'import sys; sys.exit(sys.version_info < (3, 9))' 2>/dev/null || stop "Python 3.9 or later is missing"

find_llvm() {
    llvm=${ANGLE_LLVM:-C:/Program Files/LLVM}
    [ -x "$llvm/bin/clang-cl.exe" ] || stop "LLVM $llvm_version is missing in $llvm. Install it from https://github.com/llvm/llvm-project/releases, or set ANGLE_LLVM to its folder"
    found=$("$llvm/bin/clang-cl.exe" --version | sed -n 's/^clang version \([0-9.]*\).*/\1/p')
    [ "$found" = "$llvm_version" ] || stop "LLVM $llvm_version is necessary, but $llvm has $found. Set ANGLE_LLVM to the folder of the correct version"
    llvm=$(windows_path "$llvm")
}

find_msvc() {
    vswhere="$(cygpath -u 'C:\Program Files (x86)')/Microsoft Visual Studio/Installer/vswhere.exe"
    [ -x "$vswhere" ] || stop "Visual Studio Build Tools are missing. Install them with the C++ tools for x64"
    studio=$("$vswhere" -all -latest -products '*' -property installationPath | tr -d '\r')
    [ -n "$studio" ] || stop "Visual Studio is missing or has no C++ tools for x64. Add them with the Visual Studio Installer"
    toolsets=$(cygpath -u "$studio")/VC/Tools/MSVC
    toolset=$msvc_version
    [ -d "$toolsets/$toolset" ] || toolset=$(newest "$toolsets")
    [ -f "$toolsets/$toolset/lib/x64/libcmt.lib" ] || stop "$toolsets/$toolset has no static C++ runtime for x64"
    msvc=$(windows_path "$toolsets/$toolset")
}

find_sdk() {
    sdk=${ANGLE_WINDOWS_SDK:-C:/Program Files (x86)/Windows Kits/10}
    kit=$sdk_version
    [ -f "$sdk/Include/$kit/um/d3d11_4.h" ] || kit=$(newest "$sdk/Include")
    [ -f "$sdk/Include/$kit/um/d3d11_4.h" ] && [ -f "$sdk/Lib/$kit/um/x64/dxguid.lib" ] ||
        stop "The Windows SDK $sdk_version is missing in $sdk. Add it with the Visual Studio Installer, or set ANGLE_WINDOWS_SDK to its folder"
    sdk=$(windows_path "$sdk")
}

has_hash() { [ -f "$1" ] && echo "$2 *$1" | sha256sum -c - >/dev/null 2>&1; }
download() {
    has_hash "$1" "$2" && return
    curl -fsSL --retry 5 "$3" -o "$1.part" || stop "$3 could not be downloaded"
    has_hash "$1.part" "$2" || { rm -f "$1.part"; stop "$3 has a wrong hash, so it was deleted"; }
    mv "$1.part" "$1"
}
unpack() { "$(cygpath -u "$SYSTEMROOT")/System32/tar.exe" -xf "$(windows_path "$1")" -C "$(windows_path "$2")"; }

get_tools() {
    tools=$work/tools
    download "$work/downloads/gn.conda" "$gn_hash" "$gn_url"
    download "$work/downloads/ninja.zip" "$ninja_hash" "$ninja_url"
    unpack "$work/downloads/gn.conda" "$tools"
    for package in "$tools"/pkg-gn-*.tar.zst; do unpack "$package" "$tools"; done
    unpack "$work/downloads/ninja.zip" "$tools"
    "$tools/bin/gn.exe" --version >/dev/null || stop "gn does not start"
    "$tools/ninja.exe" --version >/dev/null || stop "ninja does not start"
}

checkout() {
    folder=$1
    if [ "$(git -C "$folder" rev-parse HEAD 2>/dev/null)" = "$3" ] && [ -f "$folder/.complete" ] && git -C "$folder" diff --quiet HEAD; then return; fi
    rm -rf "$folder"
    mkdir -p "$folder"
    git -C "$folder" init -q
    git -C "$folder" config core.autocrlf false
    git -C "$folder" config core.longpaths true
    git -C "$folder" config remote.origin.url "$2"
    git -C "$folder" config remote.origin.promisor true
    if [ -n "$4" ]; then git -C "$folder" sparse-checkout set --cone $4; fi
    quiet git -C "$folder" fetch -q --depth 1 --filter=blob:none origin "$3"
    quiet git -C "$folder" -c advice.detachedHead=false checkout -q FETCH_HEAD
    [ "$(git -C "$folder" rev-parse HEAD)" = "$3" ] || stop "$2 gave the wrong commit"
    touch "$folder/.complete"
}

get_sources() {
    checkout "$work/chromium" "$chromium_repository" "$chromium_commit" third_party/zlib
    [ "$(git -C "$work/chromium" rev-parse HEAD:third_party/zlib)" = "$zlib_tree" ] || stop "zlib has the wrong content"
    mkdir -p "$root"
    checkout "$root/third_party/angle" "$angle_repository" "$angle_commit" "gni include src third_party"
    rm -rf "$root/third_party/zlib"
    cp -r "$work/chromium/third_party/zlib" "$root/third_party/zlib"
    cp -r "$here/root/." "$root/"
}

compile() {
    output=$root/x64
    mkdir -p "$output"
    {
        cat "$here/args.gn"
        echo "llvm = \"$llvm\""
        echo "msvc = \"$msvc\""
        echo "sdk = \"$sdk\""
        echo "sdk_version = \"$kit\""
    } > "$output/args.gn"
    quiet "$tools/bin/gn.exe" gen "$(windows_path "$output")" --root="$(windows_path "$root")" --dotfile="$(windows_path "$root/dotfile.gn")"
    nice -n 19 "$tools/ninja.exe" -C "$(windows_path "$output")" -j "$jobs" --quiet default > "$products/build.log" 2>&1 ||
        { tail -60 "$products/build.log" >&2; stop "The ANGLE build failed. The full log is $products/build.log"; }
}

keep_products() {
    for name in libEGL libGLESv2; do
        cp "$output/$name.dll" "$output/$name.dll.pdb" "$products/"
    done
    write_record "$products"
    mkdir -p "$repository/gl/vendor/win-x64"
    rm -f "$repository/gl/vendor/win-x64/$record_name"
    cp "$products/libEGL.dll" "$products/libGLESv2.dll" "$repository/gl/vendor/win-x64/"
    cp "$products/$record_name" "$repository/gl/vendor/win-x64/"
}

find_llvm
find_msvc
find_sdk
get_tools
get_sources
compile
keep_products
[ "$toolset $kit" = "$msvc_version $sdk_version" ] ||
    echo "This PC has MSVC $toolset and Windows SDK $kit, not $msvc_version and $sdk_version. The DLL files work, but their hashes can be different" >&2
cat "$products/$record_name"
echo "ANGLE is ready in gl/vendor/win-x64. You can delete $work"

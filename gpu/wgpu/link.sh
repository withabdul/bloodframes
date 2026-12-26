#!/bin/sh
set -e
gpu=$(cd "$(dirname "$0")/.." && pwd)
own=$gpu/vendor/win-x64
. "$gpu/wgpu/pins.sh"
llvm=${WGPU_LLVM:-/c/Program Files/LLVM}/bin
[ -x "$llvm/lld-link.exe" ] || stop "LLVM is missing in $llvm. Install it, or set WGPU_LLVM to its folder"
programs=$(cygpath -u 'C:\Program Files (x86)')
vswhere="$programs/Microsoft Visual Studio/Installer/vswhere.exe"
[ -x "$vswhere" ] || stop "Visual Studio Build Tools are missing. Install them with the C++ tools for x64"
studio=$(cygpath -u "$("$vswhere" -all -latest -products '*' -property installationPath | tr -d '\r')")
toolset=$studio/VC/Tools/MSVC/$(ls "$studio/VC/Tools/MSVC" | sort -V | tail -1)
kit="$programs/Windows Kits/10/Lib/$(ls "$programs/Windows Kits/10/Lib" | grep '^10' | sort -V | tail -1)"
[ -f "$toolset/lib/x64/libcmt.lib" ] && [ -f "$kit/um/x64/kernel32.lib" ] || stop "The static C runtime or the Windows SDK is missing. Add them with the Visual Studio Installer"
LIB="$(cygpath -w "$toolset/lib/x64");$(cygpath -w "$kit/ucrt/x64");$(cygpath -w "$kit/um/x64")"
export LIB
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
get_wgpu "$work"
{
    echo "LIBRARY wgpu_native"
    echo "EXPORTS"
    wgpu_names "$gpu"
} > "$work/wgpu.def"
log=$(MSYS2_ARG_CONV_EXCL='*' "$llvm/lld-link.exe" /DLL /MACHINE:X64 /Brepro /OPT:REF /OPT:ICF /NODEFAULTLIB "/OUT:$(cygpath -w "$work/wgpu_native.dll")" "/DEF:$(cygpath -w "$work/wgpu.def")" \
    "$(cygpath -w "$work/files/lib/wgpu_native.lib")" libcmt.lib libvcruntime.lib ucrt.lib kernel32.lib user32.lib gdi32.lib opengl32.lib setupapi.lib oleaut32.lib ole32.lib ntdll.lib \
    advapi32.lib ws2_32.lib userenv.lib dbghelp.lib d3d12.lib dxgi.lib propsys.lib runtimeobject.lib 2>&1) || { echo "$log" >&2; stop "The linker failed"; }
mkdir -p "$own"
cp "$work/wgpu_native.dll" "$own/"
{
    echo "wgpu-native $wgpu_version"
    echo "recipe $(wgpu_recipe "$gpu")"
    echo "msvc $(basename "$toolset"), windows sdk $(basename "$kit")"
    (cd "$own" && sha256sum -b wgpu_native.dll)
} > "$own/$wgpu_record"
echo "wgpu-native is ready in $own ($(wc -c < "$own/wgpu_native.dll") bytes)"

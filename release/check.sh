#!/bin/sh
set -e
stop() { echo "$1" >&2; exit 1; }
[ -f "$1" ] || stop "usage: sh release/check.sh PACKAGE.zip"
package=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
name=$(basename "$package" .zip)
windows=$(cygpath -u "$SYSTEMROOT")
ffmpeg=$(dirname "$(command -v ffmpeg)")
readobj=$(command -v llvm-readobj || echo "/c/Program Files/LLVM/bin/llvm-readobj.exe")
[ -x "$readobj" ] || stop "llvm-readobj is missing. Install LLVM"
work=$(mktemp -d)
trap 'cd / && rm -rf "$work"' EXIT
"$windows/System32/tar.exe" -xf "$(cygpath -w "$package")" -C "$(cygpath -w "$work")"
cd "$work/$name"

for file in bloodframes.exe libEGL.dll libGLESv2.dll wgpu_native.dll LICENSE THIRD_PARTY_NOTICES README.txt sample/film.html; do
    [ -s "$file" ] || stop "$file is missing in the package"
done

allowed=' api-ms-win-* bcrypt.dll bcryptprimitives.dll d3d12.dll dcomp.dll dwmapi.dll dwrite.dll dxgi.dll gdi32.dll imm32.dll kernel32.dll ntdll.dll ole32.dll oleaut32.dll opengl32.dll setupapi.dll user32.dll ws2_32.dll '
set -f
for file in bloodframes.exe libEGL.dll libGLESv2.dll wgpu_native.dll; do
    imports=$("$readobj" --coff-imports "$file" | sed -n 's/^ *Name: //p' | tr -d '\r' | tr 'A-Z' 'a-z' | sort -u)
    [ -n "$imports" ] || stop "The imports of $file could not be read"
    echo "$file imports:" $imports
    for library in $imports; do
        known=no
        for pattern in $allowed; do case $library in $pattern) known=yes ;; esac; done
        [ $known = yes ] || stop "$file needs $library, which is not a part of Windows"
    done
done
set +f

system="$windows/System32:$windows"
clean() {
    /usr/bin/env -i PATH="$1" SYSTEMROOT="$SYSTEMROOT" WINDIR="$SYSTEMROOT" TEMP="$(cygpath -w "$work")" TMP="$(cygpath -w "$work")" \
        LOCALAPPDATA="$(cygpath -w "$work/local")" USERPROFILE="$(cygpath -w "$work/home")" PATHEXT=".COM;.EXE;.BAT;.CMD" "./bloodframes.exe" $2
}
mkdir "$work/local" "$work/home"
clean "$system:$ffmpeg" "--version"
clean "$system:$ffmpeg" "lint sample/film.html"
clean "$system:$ffmpeg" "snapshot sample/film.html --at 2 -o frame.png"
clean "$system:$ffmpeg" "render sample/film.html -o film.mp4"
[ -s frame.png ] || stop "The snapshot is missing"
frames=$(ffprobe -v error -count_frames -select_streams v:0 -show_entries stream=nb_read_frames -of csv=p=0 film.mp4 | tr -d '\r')
[ "$frames" = 90 ] || stop "The film has $frames frames, not 90"

for job in "lint sample/film.html" "snapshot sample/film.html --at 2 -o no.png" "render sample/film.html -o no.mp4"; do
    if answer=$(clean "$system" "$job" 2>&1); then stop "\`$job\` passed without ffmpeg"; fi
    case $answer in *"Install FFmpeg"*) ;; *) stop "\`$job\` without ffmpeg said: $answer" ;; esac
done
echo "without ffmpeg: $answer"
echo "The package is good"

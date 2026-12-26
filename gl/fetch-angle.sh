#!/bin/sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
folder=${1:-"$here/vendor/win-x64"}
mkdir -p "$folder"
folder=$(cd "$folder" && pwd)
fetch() {
    if [ -f "$folder/$1" ] && echo "$2  $folder/$1" | sha256sum -c - >/dev/null 2>&1; then return; fi
    curl -fsSL "https://raw.githubusercontent.com/stackgl/headless-gl/v10.0.0-rc.4/deps/windows/dll/$1" -o "$folder/$1.part"
    if ! echo "$2  $folder/$1.part" | sha256sum -c - >/dev/null 2>&1; then
        rm -f "$folder/$1.part"
        echo "$1 has a wrong hash, so it was deleted" >&2
        exit 1
    fi
    mv "$folder/$1.part" "$folder/$1"
}
fetch libEGL.dll 0eeae5b9d2a95fe6c0d2ef0166b205ffcd10e46f877e5fe6d1ed399e79c1fe66
fetch libGLESv2.dll cae78cf1c0a6f7641ce1ff562ccb8d8f7664daa7336c43d5313b3f7922dfae09
echo "ANGLE is ready in $folder"

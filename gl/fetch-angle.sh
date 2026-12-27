#!/bin/sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
. "$here/angle/files.sh"
own=$here/vendor/$angle_system
folder=${1:-"$own"}
mkdir -p "$folder"
folder=$(cd "$folder" && pwd)
. "$here/angle/record.sh"
if [ "$angle_system" = win-x64 ]; then
    if has_own_files "$own"; then
        [ "$folder" = "$own" ] || cp "$own/libEGL.dll" "$own/libGLESv2.dll" "$own/$record_name" "$folder/"
        echo "ANGLE from gl/angle/build.sh is ready in $folder"
        exit 0
    fi
    rm -f "$folder/$record_name"
fi
get_angle "$folder" "$angle_files"
get_angle "$folder" "$swiftshader_files"
echo "ANGLE from headless-gl is ready in $folder. It is for development only. A release needs sh gl/angle/build.sh"

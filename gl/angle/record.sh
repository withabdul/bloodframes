record_name=own-build.txt
recipe_hash() {
    (cd "$recipe" && LC_ALL=C find pins.sh args.gn root -type f | LC_ALL=C sort | while read -r file; do echo "$file"; tr -d '\r' < "$file"; done) | sha256sum | cut -d ' ' -f 1
}
has_own_files() {
    [ -f "$1/$record_name" ] && [ -f "$1/libEGL.dll" ] && [ -f "$1/libGLESv2.dll" ] &&
        (cd "$1" && tail -n 2 "$record_name" | sha256sum -c - >/dev/null 2>&1)
}
is_current_build() { has_own_files "$1" && [ "$(sed -n 's/^recipe //p' "$1/$record_name")" = "$(recipe_hash)" ]; }
write_record() {
    {
        echo "angle $angle_commit"
        echo "chromium $chromium_commit"
        echo "recipe $(recipe_hash)"
        echo "llvm $llvm_version, msvc $toolset, windows sdk $kit"
        (cd "$1" && sha256sum -b libEGL.dll libGLESv2.dll)
    } > "$1/$record_name"
}

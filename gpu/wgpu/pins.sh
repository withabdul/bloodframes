wgpu_version=v29.0.1.1
wgpu_url=https://github.com/gfx-rs/wgpu-native/releases/download/$wgpu_version/wgpu-windows-x86_64-msvc-release.zip
wgpu_hash=7e67d7445c42aeb85e30f88930fd8d7d83ee769e3390aeb1ada75ebf3cf78132
wgpu_dll_hash=5e26249c40dcdac43f5adca3195fcf40e4ec6c67472b38510165f411fcc198e7
wgpu_record=own-build.txt

stop() { echo "$1" >&2; exit 1; }
hash_of() { sha256sum < "$1" | cut -d ' ' -f 1; }
wgpu_names() { sed -n '/^#define PROCS/,/[^\\]$/p' "$1/shim/lane.c" | grep -o 'X([A-Z][A-Za-z]*)' | sed 's/X(\(.*\))/wgpu\1/'; }
wgpu_recipe() { { cat "$1/wgpu/pins.sh" "$1/wgpu/link.sh"; wgpu_names "$1"; } | tr -d '\r' | sha256sum | cut -d ' ' -f 1; }
has_own_wgpu() { [ -f "$1/$wgpu_record" ] && (cd "$1" && tail -n 1 "$wgpu_record" | sha256sum -c - >/dev/null 2>&1); }
is_current_wgpu() { has_own_wgpu "$1/vendor/win-x64" && [ "$(sed -n 's/^recipe //p' "$1/vendor/win-x64/$wgpu_record")" = "$(wgpu_recipe "$1")" ]; }
get_wgpu() {
    curl -fsSL --retry 3 "$wgpu_url" -o "$1/wgpu.zip" || stop "$wgpu_url could not be downloaded"
    [ "$(hash_of "$1/wgpu.zip")" = "$wgpu_hash" ] || stop "wgpu-native has a wrong hash, so it is not used"
    mkdir "$1/files"
    "$(cygpath -u "$SYSTEMROOT")/System32/tar.exe" -xf "$(cygpath -w "$1/wgpu.zip")" -C "$(cygpath -w "$1/files")"
}

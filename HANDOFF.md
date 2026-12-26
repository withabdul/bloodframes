# Handoff

Terakhir diperbarui: 27 Desember 2026. Status umum ada di [PROGRESS.md](PROGRESS.md).

## Keadaan repo

- Branch kerja `stage-2`, 396 tes lulus. Tidak ada pekerjaan yang setengah jalan, dan semua branch fitur sudah di-merge. Tiga branch `worktree-agent-a2396…`, `a4e58…` dan `ae437…` hanya eksperimen awal dan sengaja tidak di-merge.
- Tidak ada remote. Tidak ada yang di-push.
- Paket rilis: `out/release/bloodframes-0.1.0-windows-x64.zip`. Program siap pakai: `out/bin`.

## Belum diverifikasi

- WebM, MOV dan GIF hanya diperiksa dengan ffmpeg, belum dibuka di browser atau editor video.
- Filter SVG dan WebGPU belum dibandingkan dengan browser.
- Suara speed ramp sudah diukur, belum didengar.
- WebGPU hanya diuji di GPU Intel laptop ini dan mode software.

## Berikutnya, urutan saran

1. Gambar SVG lewat `data:` URL. Dampaknya paling besar untuk film HyperFrames.
2. Ulangi survei 929 file HyperFrames.
3. Lane `volume` di `data-automation`, lalu efek audio dan color grading.
4. Preview.

## Menunggu keputusan pemilik

- Visual Studio Community (gratis) perlu dipasang sebelum rilis publik. Lisensi Build Tools saja tidak cukup untuk project sendiri.
- Tes di PC lain dan di GPU NVIDIA atau AMD.
- Tanda tangan exe. Saran: rilis pertama tanpa tanda tangan, lalu daftar SignPath Foundation.
- Cadangan di luar laptop, misalnya repo private di GitHub.
- Perintah push dan publish, dan merge `stage-2` ke `main`.

## Cara kerja

- Build DLL untuk rilis: `sh gl/angle/build.sh` dan `sh gpu/wgpu/link.sh`. Hasilnya tidak masuk git.
- File tes: `sh setup-tests.sh`, lalu `blood test`.
- Jangan commit GSAP, three.js, DLL atau file HyperFrames.
- Jangan pakai Chromium di engine.

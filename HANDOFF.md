# Handoff

Terakhir diperbarui: 27 Desember 2026. Status umum ada di [PROGRESS.md](PROGRESS.md).

## Keadaan repo

- Repo public: https://github.com/withabdul/bloodframes. Branch tetap hanya `main`. Setiap pekerjaan memakai branch pendek, dan tag menandai rilis. Lihat [CONTRIBUTING.md](CONTRIBUTING.md).
- 439 tes lulus.
- Branch lokal `stage-2`, `tidy-public` dan `worktree-agent-…` memakai history lama. Jangan push branch itu.
- Paket di `out/release` dan program di `out/bin` dibuat sebelum gambar SVG, efek audio dan color grading masuk. Buat ulang sebelum dipakai.

## Belum diverifikasi

- WebM, MOV dan GIF hanya diperiksa dengan ffmpeg, belum dibuka di browser atau editor video.
- Filter SVG dan WebGPU belum dibandingkan dengan browser.
- Suara speed ramp, lane `volume` dan efek audio sudah diukur, belum didengar.
- Color grading dicek dengan kode CPU HyperFrames, belum dengan browser. Gambar SVG belum dibandingkan dengan browser.
- WebGPU hanya diuji di GPU Intel laptop ini dan mode software.
- WebGL dan WebGPU di Linux hanya diuji dengan driver software (SwiftShader, dan lavapipe untuk WebGPU), dan di macOS hanya dengan GPU virtual di CI. Belum pernah diuji di GPU asli.
- WebGPU di macOS dimatikan di `is_allowed` (`gpu/shim/lane.c`). Di CI, 2 sampai 3 dari 14 tes `gpu` gagal secara acak: byte gambar berbeda, atau frame pertama hilang, tanpa pesan error. Film yang sama lulus jika jalan sendiri. Penyebabnya belum diketahui. Dugaan: wgpu-hal Metal menganggap command buffer yang gagal sebagai selesai (`wait` dan `get_latest` tidak memeriksa status `Error`). Langkah berikutnya: catat `MTLCommandBuffer.error` saat tes jalan bersamaan, lebih baik di Mac asli karena runner macOS di GitHub sering tidak tersedia. Job macOS di CI tidak menahan job lain, dan memakai `BLOODFRAMES_METAL_WEBGPU=1`.
- Di macOS, render `three-scene` dan `webgpu-dust` belum terbukti. Satu-satunya percobaan jalan setelah tes shader tanpa akhir, yang membuat GPU mesin itu berhenti untuk semua program.

## Berikutnya, urutan saran

1. Video teaser yang dirender dengan bloodframes, mulai dari storyboard.
2. Ulangi survei 929 file HyperFrames. Cari `data-fx-chain`, bukan `data-hf-audio-fx`.
3. Percepat blend mode layar penuh (`lay_blended` di `web/paint/ink.blood`).
4. Preview.

## Menunggu keputusan pemilik

- Visual Studio Community (gratis) perlu dipasang sebelum rilis publik. Lisensi Build Tools saja tidak cukup untuk project sendiri.
- Tes di PC lain dan di GPU NVIDIA atau AMD.
- Tanda tangan exe. Saran: rilis pertama tanpa tanda tangan, lalu daftar SignPath Foundation.
- Suara mono 3 dB lebih pelan daripada di HyperFrames, karena cara ffmpeg mengubah mono ke stereo. Perlu diputuskan apakah diubah.
- Rilis pertama: tag `v0.1.0` dan zip di GitHub Releases.

## Cara kerja

- Build DLL untuk rilis: `sh gl/angle/build.sh` dan `sh gpu/wgpu/link.sh`. Hasilnya tidak masuk git.
- File tes: `sh setup-tests.sh`, lalu `blood test`.
- Jangan commit GSAP, three.js, DLL atau file HyperFrames.
- Jangan pakai Chromium di engine.

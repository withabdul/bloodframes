# Handoff

Terakhir diperbarui: 27 Desember 2026. Status umum ada di [PROGRESS.md](PROGRESS.md).

## Keadaan repo

- Repo public: https://github.com/withabdul/bloodframes. Branch tetap hanya `main`. Setiap pekerjaan memakai branch pendek, dan tag menandai rilis. Lihat [CONTRIBUTING.md](CONTRIBUTING.md).
- Ada 447 tes. CI menjalankan semuanya di Windows dan Linux. Job macOS tidak ditunggu, karena GitHub sering tidak memberi mesin.
- Branch lokal `stage-2`, `tidy-public` dan `worktree-agent-…` memakai history lama. Jangan push branch itu.
- Paket di `out/release` masih lama. Buat ulang sebelum dipakai. `out/bin/bloodframes.exe` dibuat ulang setelah pekerjaan malam 27 Desember.
- `git push` tanpa nama branch hanya mengirim `main`. Untuk branch lain: `git push origin NAMA:refs/heads/NAMA`.

## Belum diverifikasi

- WebM, MOV dan GIF hanya diperiksa dengan ffmpeg, belum dibuka di browser atau editor video.
- Filter SVG dan WebGPU belum dibandingkan dengan browser.
- Suara speed ramp, lane `volume` dan efek audio sudah diukur, belum didengar.
- Color grading dicek dengan kode CPU HyperFrames, belum dengan browser. Gambar SVG belum dibandingkan dengan browser.
- WebGPU hanya diuji di GPU Intel laptop ini dan mode software.
- WebGL dan WebGPU di Linux hanya diuji dengan driver software (SwiftShader, dan lavapipe untuk WebGPU), dan di macOS hanya dengan GPU virtual di CI. Belum pernah diuji di GPU asli.
- WebGPU di macOS dimatikan di `is_allowed` (`gpu/shim/lane.c`). Di CI, 2 sampai 3 dari 14 tes `gpu` gagal secara acak: byte gambar berbeda, atau frame pertama hilang, tanpa pesan error. Film yang sama lulus jika jalan sendiri. Penyebabnya belum diketahui. Dugaan: wgpu-hal Metal menganggap command buffer yang gagal sebagai selesai (`wait` dan `get_latest` tidak memeriksa status `Error`). Langkah berikutnya: catat `MTLCommandBuffer.error` saat tes jalan bersamaan, lebih baik di Mac asli karena runner macOS di GitHub sering tidak tersedia. Job macOS di CI tidak menahan job lain, dan memakai `BLOODFRAMES_METAL_WEBGPU=1`.
- Di macOS, render `three-scene` dan `webgpu-dust` belum terbukti. Satu-satunya percobaan jalan setelah tes shader tanpa akhir, yang membuat GPU mesin itu berhenti untuk semua program.
- Pengaturan `--quality` untuk NVENC dan AMF belum dicoba di kartu asli, dan WebM belum diukur. Hasil `publish` belum diunggah ke YouTube, Instagram atau TikTok.

## Yang belum bisa

- WebGPU di macOS (dimatikan, lihat di atas).
- Batas memori proses di Linux dan macOS, dan paket rilis untuk keduanya.
- Dua bidang 3D yang saling menembus tidak dipotong. Urutannya memakai kedalaman titik tengah.
- Film yang hanya bergerak lewat `window.film.seek(t)` tanpa timeline GSAP atau event `hf-seek`.
- Tangga kualitas untuk MOV dan GIF. `--quality` tidak mengubah keduanya.
- Daftar lain ada di "Belum dibuat" di [PROGRESS.md](PROGRESS.md).

## Berikutnya, urutan saran

1. Percepat Canvas 2D dengan banyak goresan. Di launch film bloodmotion, adegan debu (detik 20 sampai 25, 5.200 titik, 24 `Path2D` per frame) memakai 22,5 dari sekitar 114 detik, sampai 627 ms per frame, di satu thread. Kodenya ada di `canvas2d/` dan `script/drawing.blood`. Ide: gambar goresan per baris di beberapa thread, atau pindahkan ke worker yang menggambar frame.
2. Percepat persiapan sebelum render. Di film yang sama sekitar 30 detik: refresh, jawaban style, lalu JavaScript.
3. Bandingkan dengan bloodmotion di mesin yang sama.
4. Cari penyebab WebGPU salah gambar di macOS.
5. Ulangi survei 929 file HyperFrames. Cari `data-fx-chain`, bukan `data-hf-audio-fx`. Tunggu pemilik bilang mulai.
6. Percepat blend mode layar penuh (`lay_blended` di `web/paint/ink.blood`).
7. Preview.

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

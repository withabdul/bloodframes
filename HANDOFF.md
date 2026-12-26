# Handoff

Terakhir diperbarui: 26 Desember 2026, 23.32. Status umum ada di [PROGRESS.md](PROGRESS.md).

## Keadaan repo

- Branch kerja `stage-2`. Semua yang ada di sana sudah lulus tes. Tidak ada remote, tidak ada yang di-push.
- Lihat pekerjaan yang belum di-merge: `git worktree list`, lalu `git log stage-2..NAMA_BRANCH`.

## Sedang jalan

1. **Render folder dan output WebM, MOV, GIF**, branch `worktree-agent-af2f59dbdf4e75686`.
   - `render`, `lint` dan `snapshot` menerima folder dan mencari `index.html`.
   - WebM (VP9, Opus) dan MOV (ProRes, PCM) dengan latar transparan. GIF dengan palet per film, tanpa suara.
   - Setelah selesai: merge ke `stage-2`, `blood check`, `blood lint`, `blood test`, `sh release/build.sh`.
2. **Uji skill.** Dua film dibuat hanya dari isi zip rilis, untuk menemukan bagian skill dan docs yang salah atau kurang jelas. Hasilnya dipakai untuk memperbaiki `skills/bloodframes` dan `docs`.

## Berikutnya, urutan saran

1. Gambar SVG lewat `data:` URL. Dampaknya paling besar untuk film HyperFrames.
2. Ulangi survei 929 file HyperFrames.
3. Lane `volume` di `data-automation`, lalu efek audio dan color grading.
4. Preview.

## Menunggu keputusan pemilik

- Visual Studio Community (gratis) perlu dipasang sebelum rilis publik. Lisensi Build Tools saja tidak cukup untuk project sendiri.
- Tes di PC lain dan di GPU NVIDIA atau AMD.
- Tanda tangan exe. Saran: rilis pertama tanpa tanda tangan, lalu daftar SignPath Foundation.
- Perintah push dan publish, dan merge `stage-2` ke `main`.

## Cara kerja

- Build DLL untuk rilis: `sh gl/angle/build.sh` dan `sh gpu/wgpu/link.sh`. Hasilnya tidak masuk git.
- File tes: `sh setup-tests.sh`, lalu `blood test`.
- Jangan commit GSAP, three.js, DLL atau file HyperFrames.
- Jangan pakai Chromium di engine.

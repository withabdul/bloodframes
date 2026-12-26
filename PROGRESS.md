# Progress

Terakhir diperbarui: 26 Desember 2026. Branch kerja: `stage-2`. Belum ada yang di-push atau dipublish.

## Selesai

| Bagian | Isi |
| --- | --- |
| Engine | Kode dirapikan, painter CPU, font, layout, media lewat ffmpeg |
| HTML dan CSS | Flex, grid, animasi, filter, mask, blend, SVG, nested composition, variabel |
| JavaScript | QuickJS-ng, GSAP, anime.js, Lottie, D3, canvas 2D |
| 3D | three.js lewat WebGL 1 dan 2 (ANGLE build sendiri) |
| WebGPU | wgpu-native, three.js `WebGPURenderer`, TSL, compute shader |
| Filter SVG | Blur, color matrix, turbulence, displacement, goo, glow, shadow |
| Speed ramp | `data-automation` lane `rate`, format sama dengan HyperFrames |
| Keamanan | Batas memori dan waktu, uji input rusak |
| Docs dan skill | `docs/`, `skills/bloodframes/` dengan 6 contoh film. Ikut di zip rilis |
| Lisensi | Apache 2.0, `LICENSE` sama persis dengan teks resmi. Copyright: withabdul |
| Paket rilis | `sh release/build.sh` membuat zip Windows x64 0.1.0, 13,8 MB |

## Angka

- Tes: 381 lulus.
- Survei 929 file HTML HyperFrames, lolos `lint`: 104, lalu 550, lalu 572. Angka 572 diukur sebelum WebGPU masuk. 36 dari 38 file WebGPU sekarang lolos, tetapi survei penuh belum diulang.
- Render 1080p, 240 frame, di laptop ini: `angin` 2,6 detik, `mercusuar` 4,3 detik, `candi` 9,4 detik.
- Dibanding `npx hyperframes` di 12 film: lebih cepat di semuanya.

## Belum dibuat

- Color grading, efek audio, lane `volume` di `data-automation`
- Gambar SVG lewat `data:` URL (sering dipakai HyperFrames untuk grain)
- Filter SVG: lighting, `feImage`, `feTile`, `feConvolveMatrix`
- Preview, studio, perintah project baru
- macOS dan Linux
- Library karakter

Pekerjaan yang sedang jalan dan langkah berikutnya ada di [HANDOFF.md](HANDOFF.md).

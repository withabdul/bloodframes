# Progress

Terakhir diperbarui: 27 Desember 2026. Branch utama: `main`. Belum ada rilis.

## Selesai

| Bagian | Isi |
| --- | --- |
| Engine | Kode dirapikan, painter CPU, font, layout, media lewat ffmpeg |
| HTML dan CSS | Flex, grid, animasi, filter, mask, blend, SVG, nested composition, variabel |
| JavaScript | QuickJS-ng, GSAP, anime.js, Lottie, D3, canvas 2D |
| 3D | three.js lewat WebGL 1 dan 2 (ANGLE build sendiri) |
| WebGPU | wgpu-native, three.js `WebGPURenderer`, TSL, compute shader |
| Linux dan macOS | Linux: WebGL dan WebGPU jalan lewat Vulkan, tanpa GPU memakai SwiftShader. macOS: tes WebGL lulus lewat Metal, tetapi render film penuh belum terbukti. WebGPU di macOS dimatikan karena gambarnya kadang salah tanpa pesan error. GPU asli di Linux dan macOS belum pernah diuji |
| Filter SVG | Blur, color matrix, turbulence, displacement, goo, glow, shadow |
| Speed ramp | `data-automation` lane `rate`, format sama dengan HyperFrames |
| Gambar SVG | `data:` URL dan file `.svg`, di `<img>`, `background-image`, `mask-image` dan canvas |
| Suara | Lane `volume`, 17 efek `data-fx-chain`, dan lane `fx.*` |
| Color grading | `data-color-grading`: semua field warna, LUT `.cube`, 13 preset, vignette, grain, blur, pixelate, bloom |
| Repo | CI, template issue dan pull request, `CONTRIBUTING.md`, `SECURITY.md`, indeks docs |
| Input dan output | Film berupa file HTML atau folder dengan `index.html`. Output MP4, WebM, MOV, GIF. WebM dan MOV bisa transparan |
| Keamanan | Batas memori dan waktu, uji input rusak |
| Docs dan skill | `docs/`, `skills/bloodframes/` dengan 7 contoh film, sudah diuji dua agent baru. Ikut di zip rilis |
| Lisensi | Apache 2.0, `LICENSE` sama persis dengan teks resmi. Copyright: withabdul |
| Paket rilis | `sh release/build.sh` membuat zip Windows x64 0.1.0, 13,9 MB |

## Angka

- Tes: 439 lulus.
- Survei 929 file HTML HyperFrames, lolos `lint`: 104, lalu 550, lalu 572. Angka 572 diukur sebelum WebGPU masuk. 36 dari 38 file WebGPU sekarang lolos, tetapi survei penuh belum diulang.
- Render 1080p, 240 frame, di laptop ini: `angin` 2,3 detik, `mercusuar` 4,4 detik, `candi` 9,4 detik.
- Film `angin` per format: MP4 2,3 detik, WebM 3,8 detik, MOV 3,3 detik, GIF 7,8 detik.
- `lint` film WebGPU dengan bloom: dari sekitar 15 detik menjadi 1 sampai 2 detik.
- `snapshot` film 60 detik yang menyimpan nilai lama di elemen tersembunyi: dari 99,7 detik menjadi 19,6 detik. Persiapan halaman masih berjalan dua kali.
- Dibanding `npx hyperframes` di 12 film: lebih cepat di semuanya.
- Grain SVG 1080p, 120 frame: 2,8 detik dengan `opacity`, 5,6 detik dengan `mix-blend-mode: overlay`. Tanpa grain 2,0 detik.
- Color grading video 1080p dengan semua core: 7,1 ms per frame. Tanpa grading 2,8 ms.

## Belum dibuat

- 15 efek gaya di `data-color-grading`, misalnya `halftone`, `scanlines` dan `ascii`, dan 5 preset yang memakainya
- Efek audio di `<hf-audio-group>` dan di root film
- Animasi, `@font-face` dan `<image>` di dalam gambar SVG
- Filter SVG: lighting, `feImage`, `feTile`, `feConvolveMatrix`
- Preview, studio, perintah project baru
- Batas memori proses di Linux dan macOS, dan paket rilis untuk keduanya
- Library karakter

Langkah berikutnya ada di [HANDOFF.md](HANDOFF.md).

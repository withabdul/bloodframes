# Third-party sources for `text`

| What | Version | Source | License |
|---|---|---|---|
| HarfBuzz | 15.2.0 | GitHub release `harfbuzz-15.2.0.tar.xz`, sha256 `e2ec49090744383cdbe7df808c1cedaafba06a97be8dc4211fe546ba585f12cb` | Old MIT, `vendor/harfbuzz/COPYING` |
| Inter, Inter Italic | 4.001 | google/fonts `ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9`, `ofl/inter` | OFL 1.1, `fonts/Inter-OFL.txt` |
| Source Serif 4, Italic | 4.004 | same commit, `ofl/sourceserif4` | OFL 1.1, `fonts/SourceSerif4-OFL.txt` |
| JetBrains Mono, Italic | 2.211 | same commit, `ofl/jetbrainsmono` | OFL 1.1, `fonts/JetBrainsMono-OFL.txt` |
| Noto Sans Math | 3.000 | google/fonts `d50d12f162efc7bde4ce60f64b03949c56c9f317`, `ofl/notosansmath`, reduced | OFL 1.1, `fonts/NotoSansMath-OFL.txt` |
| Noto Sans Symbols | 2.003 | google/fonts `d50d12f162efc7bde4ce60f64b03949c56c9f317`, `ofl/notosanssymbols`, reduced | OFL 1.1, `fonts/NotoSansSymbols-OFL.txt` |
| Noto Sans Symbols 2 | 2.008 | google/fonts `d50d12f162efc7bde4ce60f64b03949c56c9f317`, `ofl/notosanssymbols2`, reduced | OFL 1.1, `fonts/NotoSansSymbols2-OFL.txt` |
| Noto Sans Arabic | 2.012 | google/fonts `d50d12f162efc7bde4ce60f64b03949c56c9f317`, `ofl/notosansarabic`, reduced | OFL 1.1, `fonts/NotoSansArabic-OFL.txt` |
| Noto Sans Hebrew | 3.001 | google/fonts `d50d12f162efc7bde4ce60f64b03949c56c9f317`, `ofl/notosanshebrew`, reduced | OFL 1.1, `fonts/NotoSansHebrew-OFL.txt` |
| Noto Sans Devanagari | 2.007 | google/fonts `d50d12f162efc7bde4ce60f64b03949c56c9f317`, `ofl/notosansdevanagari`, reduced | OFL 1.1, `fonts/NotoSansDevanagari-OFL.txt` |
| Noto Sans Thai | 2.002 | google/fonts `d50d12f162efc7bde4ce60f64b03949c56c9f317`, `ofl/notosansthai`, reduced | OFL 1.1, `fonts/NotoSansThai-OFL.txt` |
| Caveat | 2.000 | google/fonts `d50d12f162efc7bde4ce60f64b03949c56c9f317`, `ofl/caveat`, reduced | OFL 1.1, `fonts/Caveat-OFL.txt` |
| Noto Color Emoji (COLRv1) | 2.057 | googlefonts/noto-emoji `3f09871afd5de7289104b2feb6192f5c196af32a`, `2D/fonts/Noto-COLRv1.ttf`, complete | OFL 1.1, `fonts/NotoColorEmoji-OFL.txt` |

`vendor/harfbuzz` keeps only the files that `harfbuzz.cc` includes with `shim/harfbuzz-config.h`.
`testdata/tiny.*` are subsets of Inter, and `testdata/tiny-cff.otf` is a subset of Source Serif 4 (OFL 1.1).
`testdata/tiny-colr*.ttf` and `testdata/tiny-cbdt.ttf` have only squares. `testdata/make-color-fonts.py FOLDER` makes them.

The WOFF2 files stay packed in the program. A film unpacks one only when it uses a character of that font.
`python text/pack-fonts.py` downloads the originals, checks their hashes and makes the same files again. It needs fonttools 4.63.0 and brotli 1.2.0.

| Font | SHA-256 |
|---|---|
| Inter-Italic.ttf | acd98e64795781b2058f07b18475e0ecee2a0fe2b42a49e2f9e37d0d6bf66ce6 |
| Inter.ttf | 29160a80ff49ddcab2c97711247e08b1fab27a484a329ce8b813d820dc559031 |
| JetBrainsMono-Italic.ttf | 85ae2a5cd3f56baf1ce1c21a851322c58e3d8fbe8e8ad4a4d090a820dd7fe558 |
| JetBrainsMono.ttf | 48715a42ec242c21e9f02692891e147d022299a52e48d5e413e1a942193ffeda |
| SourceSerif4-Italic.ttf | 15fbc7e4679489a501998c3669272637a6646388ef7e4bd77eebb5bf967a1f42 |
| SourceSerif4.ttf | 97b2d4da6e3cb494b5a1e66ae176914d852ccabef49e0c02c0df25f3e39aca0b |
| Caveat.woff2 | 4f361b6f965edf644ba40eaf37bd4ffefd83a6dcf2d1093f1b4bf48db2cee237 |
| NotoColorEmoji.woff2 | 188b2b5de8d1216e807b6222a0a467832fc790a82522600b6f10853252e7cebb |
| NotoSansArabic.woff2 | 4c8b0b9d5971c7930d0d79bd088418e173fbd19257f5f069c2d9bd8963f5c775 |
| NotoSansDevanagari.woff2 | e8f8600ba40d5b590edebd189703e84568adb82eb44755f22c5eed3869799256 |
| NotoSansHebrew.woff2 | 9ff1e5b12691093cfcdc6f366f18411a024a52f417b657ea9deb2a0f8601ed05 |
| NotoSansMath.woff2 | a177548810a3a8b53bb41f8cf8ec71f68ea4bf222d7e7acec818420cc7429c00 |
| NotoSansSymbols.woff2 | 2fd0e7099b5cf6203c6bda71aa5e90b4e5ea317474f7e9c2849c43c2ed1ae0fb |
| NotoSansSymbols2.woff2 | d234d5f93b7cf635112674c22e118e1f5b010c6a73a46114fca6c2f220b39f47 |
| NotoSansThai.woff2 | e95c3b5925063e8a22363dad155e980f18325f6acc4d30f0463dff15a706244e |

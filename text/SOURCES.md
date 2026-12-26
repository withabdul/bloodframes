# Third-party sources for `text`

| What | Version | Source | License |
|---|---|---|---|
| HarfBuzz | 15.2.0 | GitHub release `harfbuzz-15.2.0.tar.xz`, sha256 `e2ec49090744383cdbe7df808c1cedaafba06a97be8dc4211fe546ba585f12cb` | Old MIT, `vendor/harfbuzz/COPYING` |
| Inter, Inter Italic | 4.001 | google/fonts `ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9`, `ofl/inter` | OFL 1.1, `fonts/Inter-OFL.txt` |
| Source Serif 4, Italic | 4.004 | same commit, `ofl/sourceserif4` | OFL 1.1, `fonts/SourceSerif4-OFL.txt` |
| JetBrains Mono, Italic | 2.211 | same commit, `ofl/jetbrainsmono` | OFL 1.1, `fonts/JetBrainsMono-OFL.txt` |

`vendor/harfbuzz` keeps only the files that `harfbuzz.cc` includes with `shim/harfbuzz-config.h`.
`testdata/tiny.*` are subsets of Inter, and `testdata/tiny-cff.otf` is a subset of Source Serif 4 (OFL 1.1).

| Font | SHA-256 |
|---|---|
| Inter-Italic.ttf | acd98e64795781b2058f07b18475e0ecee2a0fe2b42a49e2f9e37d0d6bf66ce6 |
| Inter.ttf | 29160a80ff49ddcab2c97711247e08b1fab27a484a329ce8b813d820dc559031 |
| JetBrainsMono-Italic.ttf | 85ae2a5cd3f56baf1ce1c21a851322c58e3d8fbe8e8ad4a4d090a820dd7fe558 |
| JetBrainsMono.ttf | 48715a42ec242c21e9f02692891e147d022299a52e48d5e413e1a942193ffeda |
| SourceSerif4-Italic.ttf | 15fbc7e4679489a501998c3669272637a6646388ef7e4bd77eebb5bf967a1f42 |
| SourceSerif4.ttf | 97b2d4da6e3cb494b5a1e66ae176914d852ccabef49e0c02c0df25f3e39aca0b |

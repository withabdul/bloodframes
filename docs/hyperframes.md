# Moving from HyperFrames

bloodframes reads the same kind of film as HyperFrames: one HTML file with `data-composition-id`, `data-start` and `data-duration`. It is a different program with a different engine, and it does not use a browser. Many films work without a change, but not all.

Do this first. As in HyperFrames, a project folder means its `index.html`:

```sh
bloodframes lint my-project
```

If `lint` gives no findings, look at some snapshots before the render. The pictures are close to those of a browser, but not equal in each pixel.

## What works

- The attributes `data-composition-id`, `data-composition-src`, `data-width`, `data-height`, `data-start`, `data-duration`, `data-end`, `data-media-start`, `data-playback-start`, `data-playback-rate`, `data-automation` (the lanes `rate`, a [speed ramp](film-format.md#speed-ramps), [`volume`](film-format.md#volume-over-time) and [`fx.*`](film-format.md#sound-effects)), `data-fx-chain` with all [effects](film-format.md#sound-effects), `data-volume`, `data-fade-in`, `data-fade-out`, `data-has-audio`, `data-no-timeline`.
- References in `data-start`, such as `intro + 0.5`.
- Nested files with `<template>`, and variables with `data-composition-variables`, `data-variable-values`, `data-var-text` and `data-var-src`.
- `window.__timelines` with paused GSAP timelines.
- The event `hf-seek` with `waitUntil`, `window.__hfThreeTime`, `window.__hfAnime`, `window.__hfLottie` and `window.__hf.buildReady`.
- `window.__hyperframes.getVariables()`, `assetUrl()` and `fitTextFontSize()`.

## What is different

| HyperFrames film | bloodframes |
| --- | --- |
| `data-track-index` | Has no effect. The order in the file and `z-index` decide what is on top |
| `class="clip"` | Has no effect. `data-start` alone makes a clip |
| `transition` in CSS | Does not run |
| System fonts such as Arial | A bundled font replaces them |
| Scripts that download any address | Only addresses that the HTML and CSS name. See [network.md](network.md) |
| Speed ramps | The same points, curves and limits. The time in the source is calculated exactly, so it can be some milliseconds different. The sound changes its speed every 20 ms, not every 250 ms |
| `data-color-grading` on the GPU | The same formulas on the CPU, with a table of 65 x 65 x 65 colours, so a colour can be some levels different, most of all at a hard edge of a `secondaries` key. The grain has the same strength but other dots |
| Sound effects | The same names, values, limits and order. The engine calculates them, not Web Audio, so samples are not equal. The echo pattern of a `reverb` is different, with the same length, damping and level |
| A mono sound plays at its full level in both channels | It is 3 dB quieter in each channel. The limits of the effects still use the full level |
| A mix can go to -1 dBTP | A limiter holds the mix at about -1.5 dB |
| `--format webm`, `mov` or `gif` | The end of the `-o` name selects the [format](cli.md#video-formats) |
| WebM and MOV always have alpha, and backgrounds on `html` and `body` are removed | These backgrounds are painted. A film has alpha only if a part of a frame is not opaque |
| MOV without transparency is ProRes 4444 with AAC sound | ProRes 422 HQ with PCM sound |
| A GIF can be transparent | A GIF is always opaque |
| Files outside the folder of the film | Only with `--allow-outside` |

## What does not work

- 15 effects of `data-color-grading`, such as `halftone`, `filmArtifacts` and `ascii`, and the 5 presets that use them. `lint` gives `unsupported-attribute`. See [film-format.md](film-format.md#colour-grading).
- `data-fx-chain`, `data-automation`, `data-volume` and `data-hidden` on `<hf-audio-group>`, and `data-fx-chain` on the root. `lint` gives `unsupported-attribute`.
- CSS such as `@container`, `@layer`, `position: sticky`, vertical text, and SVG `<pattern>` and `<textPath>`. In an SVG `<filter>`, `feImage`, `feTile`, `feConvolveMatrix` and lighting do not work. See [css.md](css.md).
- Browser parts such as web workers, WebAssembly and `Intl.DateTimeFormat`. See [scripts.md](scripts.md#what-is-not-there).
- The outputs `png-sequence` and `hls`, HDR, and the options for quality, such as `--crf`, `--quality` and `--prores-profile`.
- Values for variables on the command line.
- A preview in a browser, an editor, and commands that make a new project. There are only `lint`, `snapshot` and `render`.

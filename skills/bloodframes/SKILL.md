---
name: bloodframes
description: Write films as HTML and render them to MP4, WebM, MOV or GIF with the bloodframes CLI, without a browser. Use when the user wants a video, an animation or motion graphics made with bloodframes, wants to render a HyperFrames-style HTML film with it, or has a bloodframes lint finding to fix.
---

# bloodframes

One HTML file is one film. The engine is **not a browser**: `lint` is the judge of what works, and a snapshot is the only proof of how it looks.

If the command `bloodframes` is not found, use the full path of `bloodframes.exe`, or ask the user where it is.

## The loop

1. **Plan.** Write down the size, the length, and the scenes with their start and end times. Done when each second of the film belongs to a scene.
2. **Write** `film.html`. Start from the nearest [example](#examples) and keep its skeleton.
3. **Lint**: `bloodframes lint film.html --json`. Fix each finding at its `file` and `line`, using its `hint`. Done when `errors` is 0 and you can give a reason for each warning that is left.
4. **Look.** Take one snapshot for the middle of each scene, two for each change between scenes (in the middle, and just after the old clip ends), and one near the end. Then open every PNG:

   ```sh
   bloodframes snapshot film.html --at 0.8 --at 2.5 --at 4 -o shots/frame.png
   ```

   This writes `shots/frame-0.8s.png`, `shots/frame-2.5s.png` and so on (one `--at` alone writes exactly the `-o` name). Look for text that is cut off, too small or on top of other text, empty frames, wrong colours, and things that are not on screen yet. Go back to step 2 until each picture is what you planned.
5. **Render**, then look at the full film on one sheet:

   ```sh
   bloodframes render film.html -o film.mp4
   ffmpeg -y -i film.mp4 -vf "fps=2,scale=480:-1,tile=5x5" -frames:v 1 sheet.png
   ```

   Done when the sheet has no empty or unplanned picture. 25 pictures at `fps=2` are 12 seconds: use a smaller `fps` for a longer film. For a shorter film, black cells after the last picture are normal. For a vertical film, use `scale=360:-1,tile=6x3`.

   If the film has sound, look at its waveform too, and check that each sound starts and stops at the planned time:

   ```sh
   ffmpeg -y -i film.mp4 -filter_complex "showwavespic=s=1600x300" -frames:v 1 wave.png
   ```

`lint` cannot see a bad layout or a wrong time. Only your eyes find them.

A folder also works in place of `film.html`: the engine takes its `index.html`.

The end of the `-o` name selects the format: `.mp4` (default), `.webm`, `.mov` (ProRes, for editors) or `.gif` (no sound; use a small size and `--fps 15`). For a **transparent** overlay, write WebM or MOV and give `html`, `body` and the root no background. A snapshot then shows white behind it, so white text is not visible there: add a background to `html` while you look.

Options: `--quality draft` while you work, `--quality publish` for the last render (YouTube, Instagram, TikTok), `--fps 60` (normal is 30), `--offline` (use only files that are already downloaded). `bloodframes help` shows all.

## Skeleton

```html
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <style>
    body, h1, h2, p { margin: 0; }
    #film { position: relative; width: 1920px; height: 1080px; overflow: hidden; background: #0a1020; color: white; font-family: Inter, sans-serif; }
    .scene { position: absolute; inset: 0; }
  </style>
</head>
<body>
<div id="film" data-composition-id="main" data-start="0" data-width="1920" data-height="1080" data-duration="6">
  <section id="intro" class="scene" data-start="0" data-duration="3"></section>
  <section id="outro" class="scene" data-start="intro" data-duration="3"></section>
</div>
</body>
</html>
```

## Rules

- **Time is the only input.** Each picture is calculated from the film time. Write `x = speed * time`, never `x += speed`.
- **One paused GSAP timeline** has all tweens of a file, and is registered as `window.__timelines["main"]`, the same name as `data-composition-id`.
- **Clips**: an element with `data-start` is on screen only from its start to its end. Give it an `id` and a `data-duration`. Times are always film times, also in a nested clip and in GSAP. Only a nested **file** is different: it has its own timeline, and its time 0 is the start of its host.
- **CSS `transition` does not run.** Use `@keyframes` or GSAP.
- **Name each file in the HTML**, or load it while the page starts. A file that is first used later is an error.
- **Pin versions** in CDN addresses: `gsap@3.15.1`, not `gsap@latest`.
- **Bundled fonts**: Inter, Source Serif 4, JetBrains Mono, Caveat, and colour emoji. Any other font needs `@font-face`.
- **Files stay in the folder of the film**, or below it.
- **Even sizes**, for example 1920 × 1080, 1080 × 1920 or 1080 × 1080.
- **Read [css.md](references/css.md) before you write CSS that is newer or rarer** than flex, grid and transforms. It lists what fails.

## References

- [film.md](references/film.md): timing, video, sound, speed ramps, nested files, variables. Read it when the film has media or more than one file.
- [css.md](references/css.md): what CSS, SVG and HTML do not work, and what to use.
- [motion.md](references/motion.md): GSAP, canvas, three.js, WebGPU, anime.js and Lottie. Read it before you write a script.
- [fixes.md](references/fixes.md): findings and pictures that are hard to understand. Read it when a hint is not enough.

The release package also has a `docs` folder beside the program, with every property, attribute and finding. Read it when these files do not have the answer.

## Examples

Each one passes `lint` without findings.

- [title.html](examples/title.html): CSS only. Three scenes, no script.
- [kinetic-text.html](examples/kinetic-text.html): GSAP. Words that move, a counter, and changes between scenes.
- [nested-tickets.html](examples/nested-tickets.html): one [part](examples/parts/ticket.html) with GSAP, used three times with other variables. Vertical.
- [chart.html](examples/chart.html): canvas 2D. A chart that draws itself from data.
- [three-scene.html](examples/three-scene.html): three.js. A lit 3D scene with HTML text on top.
- [liquid-title.html](examples/liquid-title.html): SVG filters with GSAP. Liquid text, drops that join, and film grain.
- [webgpu-dust.html](examples/webgpu-dust.html): WebGPU with three.js and TSL. 40,000 particles that follow the film time.

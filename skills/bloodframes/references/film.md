# Film: timing, media, parts

## Timing

```html
<h2 id="one" data-start="0" data-duration="2">First</h2>
<h2 id="two" data-start="one" data-duration="2">Starts at 2, when "one" ends</h2>
<h2 id="three" data-start="two - 0.5" data-duration="2">Starts at 3.5</h2>
```

- `data-start="one"` means the **end** of `one`. Write spaces around `+` and `-`.
- A clip inside a clip still uses film time, not time from the outer clip.
- A CSS animation starts when its nearest clip starts. `animation-delay: 0.5s` in a clip that starts at 3 begins at 3.5.
- A clip disappears at its end in one frame. To fade it out, animate its opacity before the end.
- For a cross-fade, let two clips overlap. The later one in the file is on top.
- For a wipe or a slide, the old clip ends only when the new one covers the full screen: not before the end of its entrance tween. This is also true for parts in the old scene.
- Root without `data-duration`: the film has the length of the root's GSAP timeline.
- `data-track-index` and `class="clip"` do nothing.

## Media

```html
<video id="shot" src="clip.mp4" muted data-start="1" data-duration="3" data-media-start="0.5" style="width: 100%; height: 100%; object-fit: cover"></video>
<audio id="music" src="music.m4a" data-start="0" data-duration="8" data-volume="0.6" data-fade-in="0.5" data-fade-out="1"></audio>
<img src="photo.png" alt="" style="width: 320px; height: 200px">
```

- `data-media-start` skips the start of the file. `data-playback-rate` is the speed, 0.1 to 10. `loop` needs `data-duration`.
- Speed ramp: a `rate` lane, with `t` in seconds from the start of the clip and `v` the speed, 0.1 to 10. It replaces `data-playback-rate`. The speed changes on a logarithmic scale between points (from 0.5 to 2, it is 1 in the middle). For a sudden change, use two points 0.01 s apart. Slow motion repeats frames, so use a source with a high frame rate. It also works on `<audio>`: give a separate sound the same `data-automation` and times. The sound keeps its pitch.

  ```html
  <video id="ramp" src="clip.mp4" muted data-start="0" data-duration="4" style="width: 100%; height: 100%" data-automation='{"version": 1, "lanes": [{"target": "rate", "points": [{"t": 0, "v": 1}, {"t": 1.5, "v": 0.3}, {"t": 3, "v": 2}]}]}'></video>
  ```

- `data-volume` is 0 to 3.98, normal is 1.
- Volume over time, for example music under a voice: a `volume` lane, with `t` in seconds from the start of the clip and `v` the volume, 0 to 3.98 and not in decibels. It multiplies `data-volume` and the fades. The first and the last value stay outside the points. Example: `data-automation='{"version": 1, "lanes": [{"target": "volume", "points": [{"t": 1.7, "v": 1}, {"t": 2, "v": 0.25}]}]}'`. A `rate` lane can be in the same `lanes` list.
- Sound effects: `data-fx-chain`, a list in the order of the signal, on `<audio>` or `<video>`. Example for a clear voice: `data-fx-chain='{"version": 1, "nodes": [{"type": "highpass", "id": "n1", "params": {"frequency": 120}}, {"type": "compressor", "params": {"threshold": -24, "ratio": 3, "makeup": 4}}, {"type": "truepeak"}]}'`. Types: `gain`, `highpass`, `lowpass`, `peaking`, `lowshelf`, `highshelf`, `compressor`, `limiter`, `truepeak`, `gate`, `saturate`, `bitcrush`, `pitchshift`, `delay`, `chorus`, `phaser`, `reverb`. The values and limits are in the document `film-format.md`, and `lint` tells you about a wrong one.
- An effect over time: a lane in `data-automation` with the target `fx.n1.frequency` (`fx.`, the `id`, the value). Echoes and reverb go on after the end of the clip, but not with `data-fade-out`. Effects do not work on `<hf-audio-group>` or on the root.
- Pictures: PNG, JPEG, WebP, GIF (first frame) and SVG, as a file or a `data:` address. Scripts, animations and `@font-face` in an SVG image do not work: for these, put the `<svg>` in the HTML.
- Scripts cannot play or move media.
- Colours: `data-color-grading` on a video, img or canvas, with the name of a preset (`warm-daylight`, `clean-studio`, `vintage-wash`, `mono-clean`, `deep-contrast` and 8 more) or JSON: `adjust` (`exposure` -2 to 2; `contrast`, `highlights`, `shadows`, `whites`, `blacks`, `temperature`, `tint`, `vibrance`, `saturation` -1 to 1), `wheels`, `curves`, `hueCurves`, `secondaries`, `lut` (a `.cube` file in the film folder), `details` (`vignette`, `grain`), `effects` (only `blur`, `pixelate`, `bloom`) and `intensity`. To move it, tween `--hf-color-grading-exposure` or `--hf-color-grading-intensity` with GSAP. For one look on many elements, use `<hf-color-group id="look" data-color-grading="...">` and `data-color-group="look"`.

  ```html
  <img src="photo.png" data-color-grading='{"adjust": {"exposure": 0.2, "contrast": 0.1}, "details": {"vignette": 0.2}}'>
  ```

## Parts and variables

`parts/card.html`:

```html
<template>
  <div data-composition-id="card" data-width="400" data-height="200" data-duration="2" data-no-timeline
       data-composition-variables='[{"id": "name", "type": "string", "default": "Name"}, {"id": "tone", "type": "color", "default": "#2463eb"}]'>
    <style>.box { width: 400px; height: 200px; background: var(--tone); color: white; }</style>
    <div class="box" data-var-text="name"></div>
  </div>
</template>
```

In the film:

```html
<div id="ana" data-composition-id="card" data-composition-src="parts/card.html" data-start="0" data-duration="2" data-variable-values='{"name": "Ana", "tone": "#c2410c"}'></div>
```

- Times in the part count from the start of its host. Its styles and ids stay inside it.
- Use one part many times. Give each host its own `id`, and the `data-composition-id` of the part.
- A name in `data-variable-values` that the part does not declare gives the warning `unknown-variable`. Correct the spelling.
- Without GSAP, write `data-no-timeline` as above. With GSAP, load the library one time in the film, and put this inside the root of the part:

  ```js
  const tl = gsap.timeline({ paused: true });
  tl.from(".box", { y: 40, opacity: 0, duration: 0.5 }, 0);
  window.__timelines = window.__timelines || {};
  window.__timelines["card"] = tl;
  ```

  The selector finds only elements of this copy, and time 0 is the start of the host.
- `data-var-src="photo"` sets a `src`. Scripts read `window.__hyperframes.getVariables()`.

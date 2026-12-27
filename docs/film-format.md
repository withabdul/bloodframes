# Film format

A film is one HTML file. The format is the one of HyperFrames: `data-*` attributes give the size, the length and the time of each part.

```html
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <style>
    body, h1 { margin: 0; }
    #film { position: relative; width: 1280px; height: 720px; overflow: hidden; background: #0a1020; color: white; font-family: Inter, sans-serif; }
    .title { position: absolute; left: 96px; bottom: 96px; font-size: 96px; animation: rise 0.8s ease-out both; }
    @keyframes rise { from { opacity: 0; transform: translateY(40px); } to { opacity: 1; transform: translateY(0); } }
  </style>
</head>
<body>
<div id="film" data-composition-id="main" data-start="0" data-width="1280" data-height="720" data-duration="4">
  <h1 id="hello" class="title" data-start="0.5" data-duration="3">Hello</h1>
</div>
</body>
</html>
```

## The root

One element is the composition root. It holds everything that the film shows.

| Attribute | Meaning |
| --- | --- |
| `data-composition-id` | Name of the film. A GSAP timeline uses the same name |
| `data-width`, `data-height` | Size in pixels. Even numbers, 8192 at most |
| `data-duration` | Length in seconds. Without it, the film has the length of the GSAP timeline of the root |
| `data-start="0"` | Start of the film |
| `data-no-timeline` | No GSAP timeline is expected, so there is no `missing-timeline` warning |

- Give the root the same `width` and `height` in CSS, and `position: relative`.
- The film shows what is at the top left corner of the page. Set `body { margin: 0 }`.
- What the film does not paint is white, or transparent in [WebM and MOV](cli.md#transparent-video).
- The frame rate is not in the file. Use `--fps`, default 30.
- Text in the file must be UTF-8.

## Clips: when an element is on screen

An element with `data-start` is a clip. It is on screen from its start until its end. Outside this time it is not drawn.

| Attribute | Meaning |
| --- | --- |
| `id` | Each clip needs one |
| `data-start` | Start in seconds, or a reference to another clip |
| `data-duration` | Length in seconds |
| `data-end` | End in seconds. Used only if `data-duration` is missing |

```html
<h2 id="one" data-start="0" data-duration="2">First</h2>
<h2 id="two" data-start="one" data-duration="2">Starts when the first ends</h2>
<h2 id="three" data-start="two - 0.5" data-duration="2">Starts 0.5 s before the second ends</h2>
```

- A reference is the `id` of a clip in the same composition, and it means the **end** of this clip. Write spaces around `+` and `-`.
- A clip without a length stays until the end of the film. `lint` gives `missing-duration`. An `<img>` with `data-start` and without a length stays 3 seconds. A video or a sound uses the length of its file.
- CSS animations of a clip and of its children start when the clip starts.
- A clip inside a clip is on screen only when both are. Its `data-start` is still a time of the composition, not a time from the start of the outer clip.
- An element without `data-start` is on screen all the time.

### Tracks

There are no tracks. `data-track-index` is accepted and has no effect. Clips can overlap in time. The element that is later in the file is on top, or the one with the higher `z-index`. The class `clip` has no meaning.

## Video, sound and pictures

```html
<video id="shot" src="clip.mp4" muted data-start="1" data-duration="3" data-media-start="0.5" style="width: 100%; height: 100%; object-fit: cover"></video>
<audio id="music" src="music.m4a" data-start="0" data-duration="8" data-volume="0.6" data-fade-in="0.5" data-fade-out="1"></audio>
<img id="photo" src="photo.png" data-start="4" data-duration="2" style="width: 320px; height: 200px">
```

| Attribute | On | Meaning |
| --- | --- | --- |
| `data-media-start`, `data-playback-start` | video, audio | Seconds to skip at the start of the file |
| `data-playback-rate` | video, audio | Speed, 0.1 to 10. The pitch of the sound stays the same |
| `data-automation` | video, audio | A speed or a volume that changes in the clip. See [Speed ramps](#speed-ramps) and [Volume over time](#volume-over-time) |
| `data-volume` | video, audio | 0 to 3.98, normal is 1 |
| `data-fade-in`, `data-fade-out` | video, audio | Length of the fade of the sound in seconds |
| `muted`, `data-has-audio="false"` | video, audio | The sound is not used |
| `loop` | video, audio | Repeats the file. Works only with `data-duration` |

- Pictures: PNG, JPEG, WebP and GIF (first frame only). SVG files do not work: put the `<svg>` in the HTML.
- Video and sound: MP4, MOV, M4A, 3GP, MKV, WebM, MP3, OGG, WAV, FLAC and AAC, if your ffmpeg can read them. VP8 and VP9 with transparency work.
- A video that is shorter than its clip keeps its last picture.
- Scripts cannot control media. `play()` has no effect, and setting `currentTime` is an error. Reading `currentTime` gives the time in the source file, with `data-media-start`, speed and `loop`.
- `data-color-grading` and `data-hf-audio-fx` give an error.

Paths are relative to the HTML file. A film can use only files in its own folder. If you render a folder, its `index.html` is the film, and this folder is the limit. See [network.md](network.md).

### Speed ramps

A `rate` lane in `data-automation` changes the speed of a video or a sound while it plays. The form is the one of HyperFrames.

```html
<video id="ramp" src="clip.mp4" data-start="0" data-duration="4" style="width: 100%; height: 100%"
       data-automation='{"version": 1, "lanes": [{"target": "rate", "points": [{"t": 0, "v": 1}, {"t": 1.5, "v": 0.3}, {"t": 3, "v": 2}]}]}'></video>
```

| Field | Meaning |
| --- | --- |
| `t` | Seconds from the start of the clip, not of the film |
| `v` | Speed at this time, 0.1 to 10. A value outside is moved to the limit |
| `curve` | Optional, -1 to 1. Bends the change after this point. A positive value starts slowly |
| `viaX`, `viaY` | Optional, 0 to 1. A place that the change after this point goes through. It replaces `curve` |

- Between two points the speed changes on a logarithmic scale: from 0.5 to 2, it is 1 in the middle. Before the first point and after the last point, the speed stays the same.
- For a sudden change, use two points that are close together, for example 0.01 s.
- The lane replaces `data-playback-rate` of the same element. A ramp can have 512 points.
- Without `data-duration` and `data-end`, the clip lasts until the source ends.
- In a nested composition, `t` is in the time of the nested film, so the speed of the host also changes the ramp.
- With `loop`, the source starts again, and the ramp goes on.
- The sound follows the picture and keeps its pitch. Very slow sound is a little blurred. `data-volume` and the fades use the time of the film.
- Slow motion repeats frames of the source. The program does not calculate new frames between them, so use a source with a high frame rate.

### Volume over time

A `volume` lane in `data-automation` changes the volume while the sound plays. This music goes down under a voice from 2 to 5 s:

```html
<audio id="music" src="music.m4a" data-start="0" data-duration="8" data-volume="0.8"
       data-automation='{"version": 1, "lanes": [{"target": "volume", "points": [{"t": 1.7, "v": 1}, {"t": 2, "v": 0.25}, {"t": 5, "v": 0.25}, {"t": 5.5, "v": 1}]}]}'></audio>
```

- `t`, `curve`, `viaX` and `viaY` are the same as in a [speed ramp](#speed-ramps). `v` is the volume, 0 to 3.98, normal is 1. It is not in decibels.
- Between two points the volume changes in a straight line. Before the first point and after the last point, it stays the same.
- The lane, `data-volume` and the fades multiply. `data-volume` and the lane together stop at 3.98.
- `t` counts the seconds that you hear. A `rate` lane or `data-playback-rate` of the same element does not move the points.
- One element can have a `rate` lane and a `volume` lane.
- Lanes with other targets, such as `fx.n1.gain`, give an error.

## Nested compositions

A film can show another HTML file. The file `parts/card.html`:

```html
<template>
  <div data-composition-id="card" data-width="400" data-height="200" data-duration="2" data-no-timeline
       data-composition-variables='[{"id": "name", "type": "string", "default": "Name"}, {"id": "tone", "type": "color", "default": "#2463eb"}]'>
    <style>.box { width: 400px; height: 200px; background: var(--tone); color: white; font-size: 48px; }</style>
    <div class="box" data-var-text="name"></div>
  </div>
</template>
```

The film uses it two times:

```html
<div id="ana" data-composition-id="card" data-composition-src="parts/card.html" data-start="0" data-duration="2" data-variable-values='{"name": "Ana"}'></div>
<div id="budi" data-composition-id="card" data-composition-src="parts/card.html" data-start="2" data-duration="2" data-variable-values='{"name": "Budi", "tone": "#c2410c"}'></div>
```

- Styles, ids, scripts and variables of a nested file apply only inside its host element.
- Times in the nested file count from the start of the host. `data-playback-start` on the host skips the start of the nested film, and `data-playback-rate` changes its speed.
- In a normal nested script, `document`, `gsap` and `window.__timelines` belong to that nested film, so `document.getElementById` finds only its own elements. In a nested `type="module"` script they belong to the full page.
- Nested files can go 20 levels deep. All files together can have 200000 elements.
- `data-composition-src` works only in the HTML. A script cannot add it.
- Instead of a file, the host can name a template in the same file: `<template id="card-template">` for `data-composition-id="card"`.

## Variables

`data-composition-variables` is a JSON list with `id`, `type` and `default`. The host changes the values with `data-variable-values`, a JSON object. A name that the nested file does not declare gives the warning `unknown-variable`. A main film has only the defaults: the command line cannot change them.

| Use | Where |
| --- | --- |
| `var(--tone)` | CSS |
| `data-var-text="name"` | The text of an element |
| `data-var-src="photo"` | The `src` of `img`, `video`, `audio` or `source` |
| `window.__hyperframes.getVariables().name` | Scripts |

## Time in the engine

Each frame is calculated from its time, and frames can be drawn in any order. A film that calculates each picture from the time only is fast to snapshot and always correct. If a script counts frames or keeps old values, the engine finds this and steps through all earlier frames. The picture is still correct, but `snapshot` and `lint` are slower. See [scripts.md](scripts.md#time).

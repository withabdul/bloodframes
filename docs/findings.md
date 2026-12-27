# Findings

`lint` gives a list of findings. `snapshot` and `render` look for the same findings first. An **error** stops the command, and no file is written. A **warning** does not stop it, but the picture can be different from what you want. `lint` for each finding gives the file, the line, a message and, for most codes, a hint.

A test compares this table with the codes in the source.

## Film and time

| Code | Level | Meaning | Fix |
| --- | --- | --- | --- |
| `missing-composition` | error | No element has `data-composition-id`, or a nested file has none | Add it to the root element |
| `missing-size` | error | The size of the root is not a positive number, or the file is only a component in a `<template>` | Add `data-width` and `data-height`, in pixels |
| `default-size` | warning | The root has no `data-width` or `data-height`, so the width is 1080 or the height is 1920 | Add both, in pixels |
| `invalid-size` | error | The size is odd, or larger than 8192 | Use even numbers, for example 1920 and 1080 |
| `missing-duration` | error or warning | Error: the root has no length and no GSAP timeline gives one. Warning: a clip has no length, so it stays until the end | Add `data-duration` in seconds |
| `missing-id` | warning | A clip has no `id` | Add a unique `id` |
| `missing-start` | warning | A video or sound has no `data-start` | Add `data-start` in seconds |
| `missing-src` | error | A picture, video or sound has no `src` | Add `src` |
| `invalid-number` | error or warning | A time, speed or volume is not a number, or is outside its limits | Correct the value. The message gives the limits |
| `invalid-automation` | error or warning | Error: `data-automation` is not valid JSON of the right form. Warning: a point of a lane is not usable, not in order, or outside the limits, or the lane has no effect. The message tells you which value is used | Correct the JSON. See [film-format.md](film-format.md#speed-ramps) |
| `invalid-effects` | error or warning | Error: `data-fx-chain` is not valid JSON of the right form, or names an unknown effect. No effect is used. Warning: a value is unknown, not a number, or outside its limits. The message tells you which value is used | Correct the JSON. See [film-format.md](film-format.md#sound-effects) |
| `unknown-timing` | warning | A `data-*` name is almost the same as a timing attribute, for example `data-duraton` | Correct the name. If the attribute is your own, use a different name |
| `timing-reference` | error | `data-start` names a clip that is not there, or that has no known length | Use the `id` of a clip in the same composition, with spaces around `+` and `-` |
| `timing-cycle` | error | Two clips wait for each other | Give one of them a start in seconds |

## HTML

| Code | Level | Meaning | Fix |
| --- | --- | --- | --- |
| `html-syntax` | error | A tag or a comment is not closed | Correct the markup on this line |
| `unclosed-tag` | error or warning | An element has no end tag | Add the end tag |
| `stray-end-tag` | warning | An end tag has no start tag | Remove it |
| `self-closing-tag` | warning | `<div/>` does not close the element in HTML | Write `<div></div>` |
| `duplicate-attribute` | warning | An attribute is written two times. The first one is used | Remove one |
| `duplicate-body` | warning | A second `<body>` is ignored | Remove it |
| `unknown-entity` | warning | An entity such as `&foo;` is not known and stays as text | Write the character itself |
| `unknown-tag` | warning | The element name is not known. It is drawn like `<span>` | Use `<div>` or `<span>` |
| `unsupported-tag` | error | The engine cannot draw this element | See [css.md](css.md#html-elements) |
| `unsupported-attribute` | error | The engine does not support this attribute, or an effect in `data-color-grading` | Remove it, or make the change in the media file |
| `unsupported-srcset` | warning | A `srcset` has no picture for `1x`, for example only widths such as `800w`, or the `media` of a `<source>` cannot be read. The `src` of the `<img>` is used | Use one picture, or `1x` and `2x` |
| `unsupported-list-marker` | warning | Bullets and numbers of lists are not drawn | Add `list-style: none`, and use `::before` for the marker |
| `native-look` | warning | A `<button>` has no border and background of its own | Set `border` and `background` |
| `block-in-inline` | warning | An inline element holds a block | Use `<div>` for the outer element, or `display: block` |
| `too-deep` | error | Elements are more than 512 levels deep | Remove wrapper elements, and look for tags that are not closed |
| `too-many-elements` | error | The page has more than 100000 elements and texts | Use fewer elements, or draw small parts in one canvas |
| `too-much-text` | error | More than 200000 characters show at one time | Show less text at one time |
| `many-findings` | warning | There are more than 1000 findings. The others are not shown | Correct the first findings, then run `lint` again |
| `unknown-reference` | error | `<use>` names an `id` that is not there | Correct the `href` |

## CSS

| Code | Level | Meaning | Fix |
| --- | --- | --- | --- |
| `css-syntax` | error | A brace, colon or semicolon is missing | Look at this line and at the line before it |
| `unsupported-property` | error | The property is not supported | See [css.md](css.md) for the list |
| `unsupported-value` | error | The property works, but not with this value | See [css.md](css.md) for values that work |
| `unsupported-selector` | error | The full rule is not used | Give the element a class |
| `unsupported-at-rule` | error | For example `@container` or `@layer` | Write the rules without it |
| `unsupported-nesting` | error | A nested rule is in a place where it is not possible | Write it as its own rule |
| `unsupported-keyframe` | error | A keyframe has a bad position, or changes `--x` or `content` | Use `from`, `to` or percentages, and animate usual properties |
| `unknown-animation` | error | No `@keyframes` has this name | Add it, or correct the name |
| `undefined-variable` | error | `var(--x)` has no value and no fallback | Define `--x`, or write `var(--x, fallback)` |
| `style-memory` | error | The CSS values of all elements together have more than 128 MB of text | Use shorter custom properties, on fewer elements |
| `too-many-imports` | error | The film has more than 64 stylesheets | Put several files in one |
| `animation-jumps` | warning | Two keyframes cannot be mixed, so the value jumps in the middle | Use the same functions in the same order in each keyframe |
| `no-transition` | warning | `transition` does not run | Use `@keyframes` or a GSAP tween |
| `no-effect` | warning | The property or attribute does nothing in a video, for example `cursor`, `onclick`, `data-automation` on an element that is not a video or a sound, or `data-color-grading` on an element that is not a video, an image or a canvas | Remove it, or ignore the message |
| `unsupported-filter` | error | A step of an SVG `<filter>` is not supported, for example `feImage` | See [css.md](css.md#svg-filters) for the steps that work |
| `unknown-filter` | warning | `filter: url(#name)` names a `<filter>` that is not there. The element has no filter | Add the `<filter>`, or correct the name |
| `filter-value` | warning | An attribute in a `<filter>` has a wrong value. The default is used | Correct the value |
| `filter-input` | warning | `in` or `in2` names a `result` that is not above this step | Use `SourceGraphic`, `SourceAlpha` or an earlier `result` |
| `filter-limit` | error | A `<filter>` has more than 200 steps or 1000 inputs, or needs more than 16 pictures at the same time | Use fewer steps, or put a second filter on a parent element |

## Fonts and files

| Code | Level | Meaning | Fix |
| --- | --- | --- | --- |
| `asset` | error | A file could not be read or downloaded, or a rule does not allow it. The message gives the reason | Correct the path. See [network.md](network.md) |
| `svg-image` | warning | An SVG image uses something that does not work in an image: a script, an animation, a font or a file outside of it. Or it has no `xmlns`, so a browser does not show it | Correct the SVG, or put the `<svg>` in the HTML |
| `unknown-size` | warning | A picture has no known size, so it uses no space | Correct the picture, or set `width` and `height` in CSS |
| `missing-font` | warning | A font family is not loaded. A different font is used | Add `@font-face`, or use a [bundled font](fonts.md) |
| `missing-glyph` | warning | No font has these characters | Add the `@font-face` from the hint |
| `color-glyph` | warning | A font has an emoji in a format that is not supported | Use a COLR font, or the bundled emoji |
| `invalid-font-face` | error | `@font-face` has no `font-family` or no `src: url(...)` | Add them |
| `unsupported-font-descriptor` | warning | A line in `@font-face` is not used, for example `unicode-range` | Remove it |

## Nested files

| Code | Level | Meaning | Fix |
| --- | --- | --- | --- |
| `nested-cycle` | error | A file contains itself | Remove one `data-composition-src` |
| `nested-limit` | error | More than 20 levels of files, more than 100000 elements, or more than 128 MB of text | Use fewer nested files |
| `unsupported-nested-file` | error | A script added `data-composition-src` | Write the host element in the HTML |
| `invalid-color-grading` | error or warning | `data-color-grading` is not valid JSON (error), or a name, a number, a curve, a preset or a group in it is wrong (warning). The warning tells which value is used | Correct the value. See [film-format.md](film-format.md#colour-grading) |
| `invalid-variables` | warning | A variable list or value is not valid JSON of the right kind | Correct the JSON. See [film-format.md](film-format.md#variables) |
| `unknown-variable` | warning | `data-variable-values` has a name that the nested file does not declare | Correct the name, or add it to `data-composition-variables` of the nested file |

## Scripts

| Code | Level | Meaning | Fix |
| --- | --- | --- | --- |
| `script-error` | error | A script failed, or it uses a part of the browser that is not supported | Read the message, and correct this line |
| `script-stopped` | error | A script ran too long or used too much memory | Look for a loop that does not end |
| `script-memory` | error | Scripts, page text, and saved canvas states and paths need more than 512 MB together | Make shorter paths and less text |
| `slow-setup` | error | The page was not ready after 20 seconds | Do less work before the first frame |
| `slow-frame` | error | A promise in `waitUntil` did not end | Give it work that needs no timer and no network |
| `missing-timeline` | warning | A composition has no GSAP timeline in `window.__timelines` | Register it, or add `data-no-timeline` to the element |
| `unknown-timeline` | warning | A timeline has a name that no `data-composition-id` has | Use the same name |
| `unregistered-animation` | warning | A GSAP tween is not in a registered timeline, so it does not follow the film | Add the tween to the timeline |
| `unsupported-script` | error | A script was added after the first frame | Load it while the page starts |
| `late-asset` | error | A file is first used after the first frame | Put it in the HTML, or load it while the page starts |
| `media-control` | error or warning | A script tries to play or move a video or sound | Use `data-start` and `data-media-start` |
| `kept-state` | warning | A picture depends on earlier frames. The video is correct, but a snapshot can be different | Calculate each frame from the time only |
| `counts-frames` | warning | A script adds one step for each frame, for example `x += 1` in `requestAnimationFrame`. The film is faster at 60 fps than at 30 fps | Calculate the value from the time |
| `console` | warning | The script called `console.warn` or `console.error`. `console.log` is not shown | Read the message |
| `invalid-import-map` | error | The import map is not valid JSON | Correct it |
| `unsupported-import-map` | error | The import map uses `scopes` | Use only `imports` |
| `unsupported-media-query` | warning | `matchMedia` got a query that it cannot read, so the answer is false | Use `min-width`, `max-width`, `min-height` or `max-height` |
| `missing-unit` | warning | A script gives a length without a unit, for example `6.6`. The old value stays, as in a browser | Add a unit. In a GSAP tween, write `0px` and not `0` |
| `unsupported-computed-style` | warning | `getComputedStyle` cannot give this property | Keep the value in your script |

## Canvas, WebGL and WebGPU

| Code | Level | Meaning | Fix |
| --- | --- | --- | --- |
| `unsupported-canvas` | error | A context, property or filter that is not supported | Use `2d`, `webgl`, `webgl2` or `webgpu`. See [scripts.md](scripts.md#canvas-2d) |
| `canvas-value` | warning | The canvas ignores a value that it cannot read | Correct the value |
| `canvas-format` | warning | `toDataURL` and `toBlob` always give PNG | Ask for PNG |
| `canvas-size` | error | The canvas is too large | Use a smaller canvas |
| `canvas-memory` | error | All 2D canvases and their pictures use more than 512 MB | Use fewer or smaller canvases |
| `webgl-missing` | error | The ANGLE files are not beside the program, for example `libEGL.dll` and `libGLESv2.dll` on Windows. On Linux, `libX11` can also be missing. The message gives the names | Put them there. The release package for Windows has them. If you build from source, `README.md` tells you how to get them |
| `webgl-slow` | warning | No GPU is available. The processor draws, which is slower | Update the graphics driver, or ignore the message |
| `webgl-shader` | error | A shader does not compile. The message gives the shader line | Correct the GLSL |
| `webgl-error` | error or warning | A WebGL call is wrong, and it does nothing | Correct the call |
| `webgl-lost` | error | The GPU stopped | Make the scene lighter, then render again |
| `webgpu-missing` | error | The wgpu-native file is not beside the program: `wgpu_native.dll` on Windows, `libwgpu_native.so` on Linux, `libwgpu_native.dylib` on macOS | Put it there. The release package for Windows has it. If you build from source, `README.md` tells you how to get it |
| `webgpu-slow` | warning | No GPU is available. The processor draws, which is slower | Update the graphics driver, or ignore the message |
| `webgpu-shader` | error | A WGSL shader does not compile. The message gives the shader line | Correct the WGSL |
| `webgpu-error` | error or warning | A WebGPU call is wrong and does nothing, the film uses too much GPU memory, or the film runs on macOS, where [WebGPU is off](limits.md) | Correct the call. Call `destroy()` on textures and buffers that you do not use |
| `webgpu-lost` | error | The GPU stopped, or one shader ran for more than 20 seconds | Look for a loop without an end, make the scene lighter, then render again |

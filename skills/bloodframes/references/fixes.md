# Fixes

## Findings

For a code that is not here, the hint is enough.

| Code | What to do |
| --- | --- |
| `missing-timeline` | Register the timeline with the name in `data-composition-id`. If the film uses no GSAP timeline, add `data-no-timeline` to the root |
| `unregistered-animation` | A `gsap.to()` is outside the timeline. Move it into `tl` |
| `script-error` with "scripts cannot download this" | Add `<link rel="preload" href="...">` with this address to the HTML |
| `asset` with "outside the film folder" | Copy the file beside the film. Use `--allow-outside` only if the user agrees |
| `asset` with "offline mode" | Run `lint` one time without `--offline` |
| `asset` with a network reason | Run the command again. Then check the address |
| `late-asset` | Load the picture while the page starts: put it in the HTML, or `new Image().src = "..."` at the top of the script |
| `missing-font` | Use a bundled font, or add `@font-face`. The name on the page must be the same |
| `missing-glyph` | Copy the `@font-face` from the hint. For Japanese text, use Noto Sans JP |
| `kept-state` | A frame depends on earlier frames. Search for `+=`, counters and `mixer.update`. |
| `counts-frames` | A script adds a step in each frame, so the speed changes with `--fps`. Write `x = speed * time`. `lint` cannot find this if the same canvas also shows the time |
| `unsupported-value`, `unsupported-property` | See [css.md](css.md) |
| `animation-jumps` | Write the same functions in each keyframe: `translateY(40px) scale(1)` to `translateY(0) scale(1)` |
| `webgl-missing` | The files `libEGL` and `libGLESv2` (`.dll`, `.so` or `.dylib`) must be beside the program. This is an installation problem, so tell the user |
| `webgpu-missing` | `wgpu_native.dll`, `libwgpu_native.so` or `libwgpu_native.dylib` must be beside the program. This is an installation problem, so tell the user |
| `webgpu-shader`, `webgpu-error` | Correct the WGSL code or the call at that line |
| `webgpu-lost` | The GPU stopped. Look for a shader loop without an end, and make the scene lighter |
| `webgpu-slow`, `webgl-slow`, `no-effect`, `console` | Harmless for the picture in most films. Read the message one time |

A finding from a file on a CDN, for example `touch-action` from a three.js addon, is not your mistake.

## Pictures

| You see | Reason |
| --- | --- |
| Nothing | The time is outside the clip, or a tween still has `opacity: 0`. Take a snapshot 0.5 s later |
| The page has an offset of 8 pixels | `body { margin: 0 }` is missing |
| Text is not where you want it | Give the scene `position: absolute; inset: 0` and use flex |
| Text is wider than planned | The font was replaced. Look for `missing-font` |
| An empty canvas | Nothing draws in `hf-seek`, the canvas has no `width` and `height`, or it is behind another element |

## Exit codes

0 success, 1 the film has errors or a file is missing, 3 ffmpeg failed, 4 too much memory (`--memory-limit`), 64 wrong command. ffmpeg must be in the `PATH`: `winget install Gyan.FFmpeg`.

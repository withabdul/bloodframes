# What does not work, and what to use

Flex, grid, absolute positions, nesting, variables, `calc()`, gradients, filters, blend modes, masks, `clip-path`, 3D transforms, `background-clip: text`, `text-wrap: balance` and `aspect-ratio` work.

| Does not work | Use |
| --- | --- |
| `transition` | `@keyframes` or GSAP |
| `position: sticky`, `float`, `columns`, `display: table`, `display: contents` | flex, grid or absolute positions |
| `<table>`, `<input>`, `<details>`, `<iframe>` | `<div>` with grid |
| List markers | `list-style: none` and `::before` |
| `@container`, `@layer`, `@property`, `@scope` | Plain rules. Units such as `cqw` do work |
| `ch`, `ex` | `em` or `px` |
| `min()`, `max()` or `clamp()` with `%` in two values and another unit | `%` in one value only, or `vw`, `vh` or `px` in all parts |
| `lab()`, `color(display-p3 ...)`, gradients with `in oklch` | `oklch()`, `color-mix()`, or more gradient stops |
| `background-attachment: fixed`, `background-blend-mode` | A second layer with `mix-blend-mode` |
| `border-image` | A gradient background with a mask, or an outer box |
| `font-weight: bolder`, `font-variation-settings` | A number: `font-weight: 650` |
| `word-spacing`, `text-indent`, `white-space: pre-line`, `word-break: break-all`, `hyphens: auto` | Margins, `<br>`, `overflow-wrap: anywhere` |
| `writing-mode: vertical-rl` | One letter in each line, or `rotate` |
| `object-fit: scale-down` | `contain` |
| `offset-path` | GSAP MotionPathPlugin |
| `animation-timing-function: linear(...)`, `animation-play-state: paused` | `cubic-bezier()`, `steps()` or GSAP |
| `::first-letter`, `::first-line`, `::marker` | A `<span>` |
| SVG `<pattern>`, `<textPath>`, `<marker>`, `<image>`, `<animate>` | Repeated shapes, `<img>`, GSAP |
| `feImage`, `feTile`, `feConvolveMatrix`, `feDiffuseLighting`, `feSpecularLighting` | Other steps of an SVG `<filter>` |

Things that surprise:

- `body`, headings, `p` and lists have margins, as in a browser. Set them to 0.
- `<div/>` does not close the element. Write `<div></div>`.
- In `@keyframes`, use the same transform functions in the same order in each frame.
- SVG `<filter>` with `filter: url(#id)` works: grain, glow, goo and distortion. GSAP can animate its attributes with `attr: {}`. Use `color-interpolation-filters="sRGB"` for colours as in CSS.
- Film grain as an SVG image in `background-image: url("data:image/svg+xml,...")` works and is drawn one time. Set `background-size`, for example 256px, if the SVG has only a `viewBox`.
- `feTurbulence` that changes in each frame, `backdrop-filter`, large `blur()` and many shadows work, but make the render slower.
- `lint` finds spelling mistakes in timing attributes such as `data-duration`, but not in most other attributes. Look at the snapshot.

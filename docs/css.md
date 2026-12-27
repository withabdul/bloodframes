# HTML, CSS and SVG

Each page of a film is drawn by the engine of bloodframes, not by a browser. This page lists what the engine draws. If a film uses something else, `lint` gives a finding with the file and the line. It does not ignore it.

A test reads the tables on this page. Each value under "Works" is accepted by the engine, and each value under "Does not work" is refused.

- [HTML elements](#html-elements)
- [Properties](#properties): [boxes](#boxes), [flex and grid](#flex-and-grid), [text](#text), [colour and background](#colour-and-background), [transforms and effects](#transforms-and-effects), [animation](#animation), [SVG properties](#svg-properties)
- [Values and units](#values-and-units)
- [Selectors](#selectors)
- [At-rules](#at-rules)
- [SVG](#svg)

## HTML elements

| Group | Elements |
| --- | --- |
| Blocks | `div` `section` `article` `main` `header` `footer` `nav` `aside` `figure` `figcaption` `address` `hgroup` `p` `h1` `h2` `h3` `h4` `h5` `h6` `blockquote` `pre` `hr` |
| Lists | `ul` `ol` `li` `dl` `dt` `dd` |
| Inline | `span` `a` `b` `strong` `i` `em` `u` `ins` `s` `del` `strike` `small` `mark` `code` `kbd` `samp` `var` `sub` `sup` `q` `cite` `dfn` `abbr` `time` `label` `br` `wbr` `button` |
| Media | `img` `picture` `source` `video` `audio` `canvas` |
| SVG | `svg` `g` `path` `rect` `circle` `ellipse` `line` `polyline` `polygon` `text` `tspan` `defs` `use` `symbol` `linearGradient` `radialGradient` `stop` `clipPath` `mask` `desc` |
| SVG filters | `filter` `feGaussianBlur` `feColorMatrix` `feOffset` `feMerge` `feMergeNode` `feBlend` `feComposite` `feFlood` `feDropShadow` `feTurbulence` `feDisplacementMap` `feComponentTransfer` `feFuncR` `feFuncG` `feFuncB` `feFuncA` `feMorphology` |
| Not drawn | `html` `head` `body` `meta` `title` `link` `style` `script` `template` `noscript` `base` `hf-color-group` |

- These elements give the error `unsupported-tag`: `table` `thead` `tbody` `tfoot` `tr` `td` `th` `caption` `form` `input` `select` `textarea` `progress` `meter` `iframe` `object` `embed` `dialog` `details` `summary` `ruby` `math`. Build a table with grid.
- A name that the engine does not know, such as `<my-card>`, gives the warning `unknown-tag` and is drawn like `<span>`.
- List markers are not drawn. Set `list-style: none`, and draw the marker with `::before` or with text.
- `<picture>` uses the first `<source>` with a `type` (PNG, JPEG, GIF, WebP or SVG) and a `media` that fit, compared with the size of the film. In `srcset`, the picture for `1x` is used. Widths such as `800w` give `unsupported-srcset`. This works for the HTML of the film, not for elements that a script adds.
- A `<button>` does not have the look of a browser button. Set its `border` and `background`.
- An element must be closed. HTML closes only void tags such as `<img>` and `<br>` alone. `<div/>` does not close the element.

The body has a margin of 8 pixels, and headings, paragraphs and lists have margins, as in a browser. Start each film with `body, h1, h2, p { margin: 0 }`.

## Properties


### Boxes

| Property | Works | Does not work |
| --- | --- | --- |
| `display` | `block` `inline` `inline-block` `flex` `inline-flex` `grid` `inline-grid` `flow-root` `none` | `table` `contents` |
| `position` | `static` `relative` `absolute` `fixed` | `sticky` |
| `inset` `top` `right` `bottom` `left` `margin` | `auto` `12px` `-10%` `calc(50% - 20px)` | |
| `margin-top` `margin-right` `margin-bottom` `margin-left` | `auto` `-12px` | |
| `margin-inline` `margin-block` `inset-inline` `inset-block` | `auto` `12px 20px` | |
| `padding` `padding-top` `padding-right` `padding-bottom` `padding-left` | `12px` `5%` | `-4px` |
| `padding-inline` `padding-block` | `12px 20px` | |
| `width` `height` | `auto` `320px` `50%` `fit-content` `min-content` `max-content` `calc(100% - 40px)` `min(80vw, 900px)` `clamp(200px, 50vw, 900px)` `min(80%, 900px)` `min(80%, 50% + 90px)` | `min(80%, 50% + 90px, 30% - 1px)` |
| `min-width` `min-height` | `auto` `0` `200px` | `min-content` |
| `max-width` `max-height` | `none` `900px` `100%` | |
| `aspect-ratio` | `16 / 9` `1` `auto` | |
| `box-sizing` | `border-box` `content-box` | |
| `overflow` | `visible` `hidden` `clip` `auto` | |
| `overflow-x` `overflow-y` | `visible` `hidden` | `clip` |
| `z-index` | `auto` `3` `-1` | |
| `isolation` | `isolate` `auto` | |
| `visibility` | `visible` `hidden` | `collapse` |
| `border` `border-top` `border-right` `border-bottom` `border-left` `outline` | `2px solid red` `1px dashed #fff` `3px dotted` `4px double blue` | `2px groove red` |
| `border-width` `outline-width` | `4px` `thin` | |
| `border-style` `outline-style` | `solid` `dashed` `dotted` `double` `none` | `groove` |
| `border-color` `border-top-color` `outline-color` | `red` | |
| `border-radius` | `12px` `50%` `20px 0` `40px / 20px` | |
| `border-top-left-radius` | `12px` `40px 20px` | |
| `outline-offset` | `4px` | |
| `box-shadow` | `none` `0 8px 24px rgb(0 0 0 / 40%)` `inset 0 0 0 2px red` `0 0 4px red, 0 0 40px blue` | |
| `object-fit` | `cover` `contain` `fill` `none` | `scale-down` |
| `object-position` | `center` `20% top` | |
| `container-type` | `inline-size` `size` `normal` | |
| `container-name` | `card` | |
| `container` | `card / inline-size` | |
| `float` `clear` | `none` | `left` |
| `zoom` | `1` | `1.5` |

`auto` and `scroll` for `overflow` cut the content like `hidden`. Nothing scrolls in a film.

### Flex and grid

| Property | Works | Does not work |
| --- | --- | --- |
| `flex` | `1` `none` `auto` `0 0 320px` | |
| `flex-direction` | `row` `column` `row-reverse` `column-reverse` | |
| `flex-wrap` | `wrap` `nowrap` `wrap-reverse` | |
| `flex-flow` | `row wrap` | |
| `flex-grow` `flex-shrink` `order` | `0` `2` | |
| `flex-basis` | `auto` `200px` | `content` |
| `justify-content` | `center` `flex-start` `flex-end` `space-between` `space-around` `space-evenly` | |
| `align-items` `align-self` | `center` `stretch` `flex-start` `flex-end` `baseline` | |
| `align-content` | `center` `stretch` `space-between` | |
| `justify-items` `justify-self` | `center` `stretch` `start` `end` | |
| `place-items` `place-content` | `center` `start end` | |
| `place-self` | `center` `start end` | |
| `gap` `row-gap` `column-gap` `grid-gap` | `24px` `2%` | |
| `grid-template-columns` `grid-template-rows` | `200px 1fr` `repeat(3, 1fr)` `repeat(auto-fit, minmax(200px, 1fr))` `[side] 1fr [end]` `fit-content(300px)` | `subgrid` |
| `grid-auto-columns` `grid-auto-rows` | `100px` `minmax(80px, auto)` | |
| `grid-auto-flow` | `row` `column` `row dense` | |
| `grid-template-areas` | `"a b" "c c"` | |
| `grid-template` | `100px 1fr / 1fr 2fr` | |
| `grid-area` | `side` `1 / 1 / 3 / 2` | |
| `grid-column` `grid-row` | `1 / 3` `span 2` `1 / -1` | |
| `grid-column-start` `grid-column-end` `grid-row-start` `grid-row-end` | `2` `span 2` | |
| `columns` `column-count` `column-width` | `auto` | `2` |

### Text

| Property | Works | Does not work |
| --- | --- | --- |
| `font` | `italic 700 48px/1.1 "Source Serif 4", serif` | |
| `font-family` | `Inter, sans-serif` | |
| `font-size` | `48px` `1.5em` `2rem` `6vw` `clamp(24px, 4vw, 80px)` | |
| `font-weight` | `400` `650` `normal` `bold` | `bolder` |
| `font-style` | `italic` `normal` | `oblique 10deg` |
| `font-stretch` `font-width` | `normal` | `condensed` |
| `line-height` | `1.1` `normal` `60px` `120%` | |
| `letter-spacing` | `-0.02em` `4px` `normal` | |
| `word-spacing` | `4px` `0.2em` `normal` | |
| `text-align` | `left` `center` `right` `justify` `start` `end` | |
| `text-transform` | `uppercase` `lowercase` `capitalize` `none` | |
| `text-decoration` | `underline` `line-through` `underline red 3px` `none` | `underline wavy` |
| `text-decoration-line` | `underline` `overline line-through` | |
| `text-decoration-color` | `red` | |
| `text-decoration-style` | `solid` | `wavy` |
| `text-decoration-thickness` | `3px` `auto` | |
| `text-underline-offset` | `6px` | |
| `text-shadow` | `0 2px 12px black` | |
| `text-overflow` | `ellipsis` `clip` | |
| `text-wrap` `text-wrap-style` `text-wrap-mode` | `balance` `nowrap` `wrap` | `pretty` |
| `text-indent` | `0` | `2em` |
| `white-space` | `normal` `nowrap` `pre` `pre-wrap` | `pre-line` |
| `overflow-wrap` `word-wrap` | `break-word` `anywhere` `normal` | |
| `word-break` | `normal` `break-word` | `break-all` `keep-all` |
| `line-clamp` | `2` `none` | |
| `vertical-align` | `baseline` `middle` `super` `6px` | |
| `direction` | `rtl` `ltr` | |
| `unicode-bidi` | `normal` `isolate` | `bidi-override` |
| `writing-mode` | `horizontal-tb` | `vertical-rl` |
| `text-orientation` | `mixed` | `upright` |
| `text-align-last` | `auto` | `center` |
| `line-break` | `normal` | `strict` |
| `hyphens` | `none` `manual` | `auto` |
| `font-variant-numeric` | `tabular-nums` `normal` | `oldstyle-nums` |
| `font-variant-ligatures` | `none` `normal` | |
| `font-variant` `font-variant-caps` | `normal` | `small-caps` |
| `font-feature-settings` | `"tnum"` `"kern" 1` | `"ss01"` |
| `font-variation-settings` | | `"wght" 600` |
| `list-style` `list-style-type` | `none` | `disc` |
| `font-kerning` `font-optical-sizing` | `auto` | `none` |
| `font-synthesis` | `weight style` | `none` |
| `text-rendering` `text-size-adjust` `-webkit-text-size-adjust` | `auto` | |
| `tab-size` | `4` | |
| `-webkit-text-stroke` | `2px white` | |
| `-webkit-text-stroke-width` | `2px` | |
| `-webkit-text-stroke-color` | `white` | |
| `-webkit-box-orient` | `vertical` | |
| `-webkit-text-fill-color` | `transparent` | |

Use `font-weight` for variable fonts. Other axes cannot be set.

### Colour and background

| Property | Works | Does not work |
| --- | --- | --- |
| `color` `background-color` | `red` `#0af` `#00aaff80` `rgb(0 170 255 / 50%)` `hsl(200 80% 50%)` `hwb(200 10% 10%)` `oklch(0.7 0.15 200)` `oklab(0.7 0.1 0.1)` `color-mix(in oklch, red, blue 30%)` `transparent` | `lab(60% 20 20)` `color(display-p3 1 0 0)` |
| `background` | `#0a1020` `center / cover no-repeat url(photo.png)` `linear-gradient(90deg, red, blue), black` | |
| `background-image` | `linear-gradient(to right, red, blue 60%)` `radial-gradient(circle at 30% 20%, red, transparent)` `conic-gradient(from 45deg, red, blue)` `repeating-linear-gradient(45deg, red 0 10px, blue 10px 20px)` `url(photo.png)` `none` | `linear-gradient(in oklch, red, blue)` `image-set("a.png" 1x)` |
| `background-size` | `cover` `contain` `200px auto` | |
| `background-position` | `center` `20% 30%` `right 20px top 10px` | |
| `background-position-x` `background-position-y` | `20px` `50%` | |
| `background-repeat` | `no-repeat` `repeat-x` `space` `round` | |
| `background-clip` | `text` `padding-box` `border-box` | |
| `background-origin` | `content-box` | |
| `background-attachment` | `scroll` | `fixed` |
| `background-blend-mode` | | `multiply` |
| `image-rendering` | `auto` | `pixelated` |
| `border-image` `border-image-source` `mask-border` | `none` | `linear-gradient(red, blue) 1` |

### Transforms and effects

| Property | Works | Does not work |
| --- | --- | --- |
| `transform` | `translate(20px, 10%)` `scale(1.2)` `rotate(12deg)` `skewX(8deg)` `matrix(1, 0, 0, 1, 0, 0)` `perspective(800px) rotateY(30deg)` `translate3d(0, 0, 40px)` `rotate3d(1, 1, 0, 30deg)` `none` | |
| `translate` | `20px 10px` | |
| `rotate` | `12deg` | |
| `scale` | `1.2` | |
| `transform-origin` | `left center` `50% 100%` | |
| `transform-style` | `preserve-3d` `flat` | |
| `perspective` | `900px` `none` | |
| `perspective-origin` | `50% 20%` | |
| `backface-visibility` | `hidden` `visible` | |
| `opacity` | `0.5` `50%` | |
| `filter` | `blur(8px)` `brightness(1.2)` `contrast(120%)` `saturate(0)` `grayscale(1)` `sepia(1)` `invert(1)` `hue-rotate(90deg)` `opacity(0.5)` `drop-shadow(0 4px 8px black)` `url(#glow) blur(2px)` | `url(looks.svg#glow)` |
| `backdrop-filter` | `blur(12px) saturate(1.4)` | `url(#glow)` |
| `mix-blend-mode` | `multiply` `screen` `overlay` `difference` `soft-light` `plus-lighter` | `plus-darker` |
| `clip-path` | `inset(10% round 20px)` `circle(40%)` `ellipse(40% 20%)` `polygon(0 0, 100% 0, 50% 100%)` `path("M0 0 H100 V100 Z")` `url(#cut)` `none` | `rect(0 10px 10px 0)` |
| `mask` | `linear-gradient(black, transparent)` `url(photo.png) center / contain no-repeat` | |
| `mask-image` | `radial-gradient(black, transparent)` | |
| `mask-size` | `contain` `200px auto` | |
| `mask-position` | `center` | |
| `mask-repeat` | `no-repeat` | |
| `mask-origin` `mask-clip` | `content-box` | |
| `mask-composite` | `add` `subtract` `intersect` `exclude` | |
| `mask-mode` | `alpha` `luminance` | |
| `filter-origin` | `none` | |
| `offset-path` | `none` | `path("M0 0 L10 10")` |

Elements in one `preserve-3d` space are sorted from back to front. Elements in the same plane keep the normal paint order, with `z-index`. Two planes that cut through each other are not split.

### Animation

| Property | Works | Does not work |
| --- | --- | --- |
| `animation` | `rise 0.8s ease-out 0.2s both` `spin 2s linear infinite` | |
| `animation-name` | `rise` | |
| `animation-duration` | `800ms` | |
| `animation-delay` | `0.2s` `-1s` | |
| `animation-timing-function` | `ease` `linear` `cubic-bezier(0.16, 1, 0.3, 1)` `steps(4, end)` | `linear(0, 0.5, 1)` |
| `animation-iteration-count` | `3` `infinite` | |
| `animation-direction` | `alternate` `reverse` | |
| `animation-fill-mode` | `both` `forwards` | |
| `animation-play-state` | `running` | `paused` |

- The time of an animation starts at the start of the nearest clip with `data-start`.
- Use the same transform functions in the same order in every keyframe. If not, the value jumps in the middle, and `lint` gives `animation-jumps`.
- `transition` does not run. The names are `transition`, `transition-property`, `transition-duration`, `transition-delay`, `transition-timing-function` and `transition-behavior`. `lint` gives `no-transition`. A change from a script shows its end value at once. Use `@keyframes` or GSAP.

### SVG properties

These properties work in CSS and as attributes of an SVG element.

| Property | Works | Does not work |
| --- | --- | --- |
| `fill` `stroke` | `red` `none` `url(#paint)` `currentColor` | `context-stroke` |
| `fill-opacity` `stroke-opacity` `stop-opacity` | `0.5` | |
| `fill-rule` `clip-rule` | `evenodd` `nonzero` | |
| `stroke-width` | `4` `4px` | |
| `stroke-dasharray` | `10 6` `none` | |
| `stroke-dashoffset` | `12` | |
| `stroke-linecap` | `round` `butt` `square` | |
| `stroke-linejoin` | `round` `miter` `bevel` | `arcs` |
| `stroke-miterlimit` | `6` | |
| `stop-color` `flood-color` | `red` | |
| `flood-opacity` | `0.5` | |
| `color-interpolation-filters` | `linearRGB` `sRGB` | |
| `paint-order` | `stroke` | |
| `vector-effect` | `non-scaling-stroke` | |
| `transform-box` | `fill-box` `view-box` | |
| `text-anchor` | `start` `middle` `end` | |
| `dominant-baseline` `alignment-baseline` | `middle` `central` `hanging` `auto` | |
| `cx` `cy` `r` `rx` `ry` `x` `y` | `20px` `50%` | |

### Properties without an effect

These properties give the warning `no-effect`, because a video has no pointer and no page: `cursor` `user-select` `pointer-events` `will-change` `contain` `content-visibility` `scroll-behavior` `touch-action` `appearance` `resize` `caret-color` `accent-color` `color-scheme` `shape-rendering` `behavior` `-webkit-font-smoothing` `-webkit-tap-highlight-color` `-webkit-user-drag`. Names that start with `-moz-`, `-ms-` or `-o-` have no effect too, for example `-moz-osx-font-smoothing`.

## Values and units

- Lengths: `px` `em` `rem` `%` `vw` `vh` `vmin` `vmax` `cqw` `cqh` `cqi` `cqb` `cqmin` `cqmax` `pt` `pc` `in` `cm` `mm` `q`. `vw` and `vh` use the size of the film. `ch`, `ex` and `lh` do not work.
- Angles: `deg` `rad` `grad` `turn`. Times: `s` `ms`.
- `calc()`, `min()`, `max()` and `clamp()` work, also inside each other. In `min()`, `max()` and `clamp()`, not more than two of the values can use `%` when the values have different units.
- `var(--name, fallback)` works. A custom property that is not defined gives the error `undefined-variable`.

## Selectors

| Selector | Works | Does not work |
| --- | --- | --- |
| Simple | `div` `#id` `.class` `*` `[data-kind]` `[data-kind="a"]` `[class^="a"]` `[class$="a"]` `[class*="a"]` `[class~="a"]` `[lang\|="en"]` `[title="ABC" i]` `[title="abc" s]` | |
| Combined | `.a .b` `.a > .b` `.a + .b` `.a ~ .b` `.a, .b` | |
| Position | `:first-child` `:last-child` `:only-child` `:nth-child(2n + 1)` `:nth-last-child(2)` `:first-of-type` `:last-of-type` `:only-of-type` `:nth-of-type(odd)` `:nth-last-of-type(2)` `:root` `:empty` | `:nth-child(2 of .a)` |
| Logic | `:not(.a)` `:is(.a, .b)` `:where(.a)` `:has(.a)` `:has(> .a)` | `:has(.a .b)` |
| Drawn parts | `.a::before` `.a::after` | `.a::first-letter` `.a::first-line` `.a::marker` |
| Never true | `.a:hover` `.a:focus` `.a:active` `::selection` | |

CSS nesting works: `.card { & .title { color: red } }` and `.card { .title { color: red } }`.

## At-rules

| At-rule | Works | Does not work |
| --- | --- | --- |
| `@media` | `@media (min-width: 800px)` `@media (orientation: landscape)` `@media (400px <= width <= 4000px)` `@media screen and (prefers-reduced-motion: no-preference)` | |
| `@supports` | `@supports (display: grid)` `@supports not (float: left)` | |
| Not supported | | `@container (min-width: 300px)` `@layer base` `@property --x` `@scope (.a)` `@starting-style` |

- `@media` uses the size of the film, not the size of a window. `print` is never true, and `prefers-color-scheme` is `light`.
- `@keyframes` accepts `from`, `to` and percentages. Custom properties (`--x`) and `content` cannot be animated there.
- `@import` works at the start of a sheet. `@font-face` is described in [fonts.md](fonts.md).
- Container units such as `cqw` work, but `@container` does not.

## SVG

SVG works inside the HTML and as an image. See [SVG images](#svg-images).

- Shapes: `path` `rect` `circle` `ellipse` `line` `polyline` `polygon`, with `transform`, `pathLength` and `viewBox`.
- Reuse: `defs`, `use` and `symbol`.
- Paint: `linearGradient` and `radialGradient`, with `gradientUnits`, `gradientTransform` and `spreadMethod`.
- Cuts: `clipPath` and `mask`.
- Text: `text` and `tspan` with `x`, `y`, `dx`, `dy` and `text-anchor`. `textLength`, `lengthAdjust` and `rotate` do not work.
- These elements give the error `unsupported-tag`: `pattern` `textPath` `marker` `image` `foreignObject` `animate`. Use GSAP or `@keyframes` for movement.

To draw a line slowly, set `pathLength="1"` and `stroke-dasharray: 1 2`, and animate `stroke-dashoffset` from 1 to 0. With GSAP, add `autoRound: false` to the tween. Without it, GSAP rounds the value and the line appears in one step.

### SVG filters

Put a `<filter>` with an `id` in the page. Use it with `filter: url(#id)` on an HTML or SVG element, or with the attribute `filter` on an SVG element. This example makes a moving grain:

```html
<script src="https://cdn.jsdelivr.net/npm/gsap@3.15.1/dist/gsap.min.js"></script>
<svg width="0" height="0"><filter id="grain"><feTurbulence id="noise" type="fractalNoise" baseFrequency="0.8" numOctaves="2" stitchTiles="stitch"/><feColorMatrix type="saturate" values="0"/></filter></svg>
<div style="position: absolute; inset: 0; filter: url(#grain); opacity: 0.2"></div>
<script>
const tl = gsap.timeline({ paused: true });
tl.to("#noise", { attr: { seed: 60 }, duration: 5, ease: "none" }, 0);
window.__timelines = { main: tl };
</script>
```

- `in`, `in2`, `result`, `SourceGraphic`, `SourceAlpha`, `filterUnits`, `primitiveUnits`, and `x`, `y`, `width` and `height` of the filter and of each step work as in a browser.
- The colours are mixed in `linearRGB`. Set `color-interpolation-filters="sRGB"` for the values that you see in CSS. It is also faster.
- Scripts can change each attribute in each frame, for example `scale`, `baseFrequency` and `stdDeviation`.
- `feImage`, `feTile`, `feConvolveMatrix` and the lighting steps give the error `unsupported-filter`.
- A name in `url(#name)` that is not there gives a warning, and the element has no filter. A `<filter>` with no steps hides the element.
- A filter can have 200 steps. `numOctaves` stops at 10.
- Noise costs the most. Noise that does not change is made one time for the film. Small filter regions are faster.

### SVG images

An SVG file or a `data:` address, percent-encoded or `;base64`, works in `<img>`, `background-image`, `mask-image`, `drawImage` and WebGL textures. This example is the usual film grain:

```html
<div style="position: absolute; inset: 0; opacity: 0.3; mix-blend-mode: overlay; background-size: 256px 256px; background-image: url(&quot;data:image/svg+xml,%3Csvg viewBox='0 0 256 256' xmlns='http://www.w3.org/2000/svg'%3E%3Cfilter id='n'%3E%3CfeTurbulence type='fractalNoise' baseFrequency='0.9' numOctaves='4' stitchTiles='stitch'/%3E%3C/filter%3E%3Crect width='100%25' height='100%25' filter='url(%23n)'/%3E%3C/svg%3E&quot;)"></div>
```

- The engine draws the image one time for each size, so grain that does not change is cheap. Small tiles are the fastest.
- The size comes from `width` and `height`, then from `viewBox`. An SVG with only a `viewBox` has no size of its own: as a background without `background-size` it is as large as possible, as in a browser. Set `background-size` for fine grain.
- The image is separate from the page. The CSS and the fonts of the page do not change it. Scripts, animations, `@font-face` and links to other files in it do not work, and give the warning `svg-image`.
- An error in the SVG has the line of the element that uses the image. The message has the line in the SVG.
- An SVG image can have 16 MB. In a 2D canvas or a WebGL texture, it has the pixels of its own size, so give it a large `width` and `height`.

# Scripts and players

Films can use JavaScript. It runs in QuickJS with the browser objects that films need, not in a full browser.

- [Time](#time)
- [GSAP](#gsap)
- [anime.js](#animejs)
- [Lottie](#lottie)
- [three.js and WebGL](#threejs-and-webgl)
- [WebGPU](#webgpu)
- [Canvas 2D](#canvas-2d)
- [Other libraries](#other-libraries)
- [Loading files](#loading-files)
- [What is not there](#what-is-not-there)
- [Limits](#limits)

## Time

The engine sets the time and asks the page for each frame. The clock of the page is the clock of the film: `performance.now()`, `Date.now()`, timers and `requestAnimationFrame` all give milliseconds from the start of the film.

There are three good ways to draw a frame:

| Way | Use it for |
| --- | --- |
| A paused GSAP timeline in `window.__timelines` | HTML and SVG |
| The event `hf-seek` with `event.detail.time` in seconds | Canvas and three.js |
| `requestAnimationFrame((now) => ...)`, where `now` is the film time in milliseconds | Code that you already have |

Rules:

- A length needs a unit. A script that gives `6.6` and not `6.6px` changes nothing, as in a browser, and gives the warning `missing-unit`. GSAP makes such values if one side of a tween has `0` and not `0px`.
- An element with `data-start` that a script hides with `visibility: hidden` before the first frame shows in its own time.
- Calculate each picture from the time only. Do not write `x += speed` in a frame: write `x = speed * time`. A counter gives the warning `counts-frames`, but only if the element or canvas that it changes shows nothing that follows the time.
- `Math.random()` gives the same numbers in each render, but new numbers in each frame. For a fixed random layout, call it while the page starts and keep the results.
- All loading must end before the first frame. Module scripts, `await` and promises are ready before it.
- `event.detail.waitUntil(promise)` in `hf-seek` holds the frame for a promise. The promise must end without a timer and without the network.

## GSAP

GSAP is free to use, but its licence is not an open source licence. It is not a part of bloodframes. Load it from a CDN, or keep your own copy in the folder of the film.

```html
<script src="https://cdn.jsdelivr.net/npm/gsap@3.15.1/dist/gsap.min.js"></script>
<h1 id="title">Hello</h1>
<script>
  const tl = gsap.timeline({ paused: true });
  tl.from("#title", { y: 60, opacity: 0, duration: 0.8, ease: "power3.out" }, 0.2);
  tl.to("#title", { opacity: 0, duration: 0.4 }, 3.5);
  window.__timelines = window.__timelines || {};
  window.__timelines["main"] = tl;
</script>
```

- The timeline must be paused. Its name in `window.__timelines` is the `data-composition-id` of the root.
- Put each tween in this timeline. A lone `gsap.to(...)` does not follow the film, and `lint` gives `unregistered-animation`.
- The time in the timeline is the time of the composition, also for elements in a clip.
- If a tween hides an element (`opacity: 0`) but its clip is still on screen, that is not a problem.
- `borderRadius` cannot have a `/` in a tween, because GSAP splits the value at each space. Animate each corner with `borderTopLeftRadius: "60px 20px"`, or use `@keyframes`. If the start value has only one radius, GSAP starts the second one at 0. Use `fromTo` with two radii in both values.
- `onUpdate` runs, so a tween can change a counter or a three.js object.

The tests use GSAP 3.15.1 with SplitText and MotionPathPlugin. DrawSVGPlugin, MorphSVGPlugin, CustomEase, TextPlugin and ScrambleTextPlugin of the same version were tried by hand and work. ScrollTrigger, Draggable and Observer have no use, because nothing scrolls.

## anime.js

Versions 3 and 4 work. Give your animations to `window.__hfAnime`, and set `autoplay: false`.

```html
<div data-no-timeline><p id="word">anime</p></div>
<script src="https://cdn.jsdelivr.net/npm/animejs@4.0.2/lib/anime.iife.min.js"></script>
<script>
  const move = anime.animate("#word", { translateX: [0, 200], duration: 2000, ease: "linear", autoplay: false });
  window.__hfAnime = [move];
</script>
```

The time of an animation is the time of the film. For version 3, animations that run are found without the list.

## Lottie

Use `lottie-web` with the `svg` renderer. The time starts at the start of the nearest composition. Without `loop: true` the last frame stays.

```html
<div id="logo" style="width: 200px; height: 200px"></div>
<script src="https://cdn.jsdelivr.net/npm/lottie-web@5.12.2/build/player/lottie_light.min.js"></script>
<script type="module">
  const animationData = await (await fetch("logo.json")).json();
  const logo = lottie.loadAnimation({ container: document.getElementById("logo"), renderer: "svg", loop: true, autoplay: false, animationData });
  window.__hfLottie = [logo];
</script>
```

## three.js and WebGL

`webgl` and `webgl2` contexts work. The tests use three.js 0.170.0 and 0.188.0. For `WebGPURenderer`, see [WebGPU](#webgpu).

```html
<canvas id="stage" width="640" height="360"></canvas>
<script type="importmap">{ "imports": { "three": "https://cdn.jsdelivr.net/npm/three@0.188.0/build/three.module.js" } }</script>
<script type="module">
  import * as THREE from "three";

  const renderer = new THREE.WebGLRenderer({ canvas: document.getElementById("stage"), antialias: true });
  renderer.setSize(640, 360, false);
  const scene = new THREE.Scene();
  const camera = new THREE.PerspectiveCamera(40, 640 / 360, 0.1, 50);
  camera.position.z = 5;
  const cube = new THREE.Mesh(new THREE.BoxGeometry(), new THREE.MeshNormalMaterial());
  scene.add(cube);

  window.addEventListener("hf-seek", (event) => {
    cube.rotation.y = event.detail.time;
    renderer.render(scene, camera);
  });
</script>
```

- Give the canvas a `width` and a `height`, and call `setSize(width, height, false)`. Do not call `setPixelRatio`.
- Addons work with the line `"three/addons/": "https://cdn.jsdelivr.net/npm/three@0.188.0/examples/jsm/"` in the import map. GLTFLoader is in the tests. EffectComposer, UnrealBloomPass, RoomEnvironment, RoundedBoxGeometry and OrbitControls were tried by hand and work.
- Instead of `THREE.Clock`, use the time from `hf-seek`. For an `AnimationMixer`, use `mixer.setTime(time)`, not `mixer.update(delta)`.
- `window.__hfThreeTime` has the time in seconds too.
- Models and textures must be loaded before the first frame. Use `await loader.loadAsync("model.glb")` in the module.
- A canvas can be transparent (`alpha: true`) and mixes with the HTML.
- WebGL needs the ANGLE files beside the program: `libEGL.dll` and `libGLESv2.dll` on Windows, or the files for [Linux and macOS](../README.md#linux-and-macos).

## WebGPU

`navigator.gpu` and the `webgpu` context work, with render, compute and WGSL shaders. The tests use `WebGPURenderer` of three.js 0.188.0 with TSL, shadows, instances, bloom and compute.

```html
<canvas id="stage" width="640" height="360"></canvas>
<script type="importmap">{ "imports": {
  "three": "https://cdn.jsdelivr.net/npm/three@0.188.0/build/three.webgpu.js",
  "three/webgpu": "https://cdn.jsdelivr.net/npm/three@0.188.0/build/three.webgpu.js",
  "three/tsl": "https://cdn.jsdelivr.net/npm/three@0.188.0/build/three.tsl.js"
} }</script>
<script type="module">
  import * as THREE from "three/webgpu";
  import { color, mix, positionLocal, sin, uniform } from "three/tsl";

  const renderer = new THREE.WebGPURenderer({ canvas: document.getElementById("stage"), antialias: true });
  renderer.setSize(640, 360, false);
  await renderer.init();
  const scene = new THREE.Scene();
  const camera = new THREE.PerspectiveCamera(40, 640 / 360, 0.1, 50);
  camera.position.z = 4;
  const time = uniform(0);
  const material = new THREE.MeshBasicNodeMaterial();
  material.colorNode = mix(color("#1b8cff"), color("#ff5a1f"), sin(positionLocal.y.mul(8).add(time)).mul(0.5).add(0.5));
  scene.add(new THREE.Mesh(new THREE.SphereGeometry(1, 48, 24), material));

  window.addEventListener("hf-seek", (event) => {
    time.value = event.detail.time;
    renderer.render(scene, camera);
  });
</script>
```

- Call `await renderer.init()` in the module, before the first frame.
- Calculate particles from the time if you can. If a compute shader adds a step for each frame, the frames are still correct and in order, but the speed changes with `--fps`, and `lint` gives `counts-frames`.
- WebGPU needs `wgpu_native.dll`, `libwgpu_native.so` or `libwgpu_native.dylib` beside the program. It uses Direct3D 12 on Windows and Vulkan on Linux. On macOS it is [off](limits.md).
- The first run of a film compiles its shaders. With noise or bloom this can take some seconds. On Windows, the results are kept in `%LOCALAPPDATA%\bloodframes\shaders`, so the next commands start faster. You can delete this folder. Other systems do not keep them.
- `timestamp-query`, `shader-f16`, subgroups and external textures are not available. For a video, use `copyExternalImageToTexture`.
- Write a value to `var<workgroup>` variables before you read them. They do not always start at zero, as they do in a browser.
- An error in a render bundle can come later, when a pass uses the bundle.

## Canvas 2D

```html
<canvas id="plot" width="640" height="360"></canvas>
<script>
  const pen = document.getElementById("plot").getContext("2d");
  window.addEventListener("hf-seek", (event) => {
    const time = event.detail.time;
    pen.clearRect(0, 0, 640, 360);
    pen.fillStyle = "#ffc46b";
    pen.fillRect(40, 200 - time * 20, 80, time * 20);
  });
</script>
```

- Start each frame with `clearRect` or with a full background.
- These parts work: paths, `Path2D`, `roundRect`, clips, gradients, patterns, shadows, text with the fonts of the film, `letterSpacing`, `drawImage` (also from a video or another canvas), `getImageData`, all composite modes, and `filter` with the CSS functions.
- These parts do not work: `wordSpacing`, `direction = "rtl"`, `fontStretch`, `fontVariantCaps`, and `url()` filters.
- `OffscreenCanvas` and `createImageBitmap` work. `createImageBitmap` cannot change the size.

## Other libraries

A library that works on plain HTML, SVG or canvas can work. D3 7.9.0 and Chart.js 4.4.4 (with `animation: false` and `responsive: false`) were tried by hand and work. React, Vue and Tailwind were not tried.

`Element.animate`, `ResizeObserver`, `IntersectionObserver`, `MutationObserver`, `fetch`, `XMLHttpRequest`, `localStorage` (empty in each render) and `structuredClone` are there.

## Loading files

- `fetch("data.json")` reads a file in the folder of the film.
- Scripts can download only the web files that the HTML and CSS name. For another file, write `<link rel="preload" href="...">` in the HTML. See [network.md](network.md).
- A file that is first used after the first frame is an error (`late-asset`).

## What is not there

These give a `script-error` with the name of the missing part:

- `Intl.DateTimeFormat`, `Intl.PluralRules`, and `toLocaleString` for dates. Numbers can be formatted for `en-US` only.
- `fetch` with a method other than `GET`, scrolling, `attachShadow`, `document.write`, `document.createRange`, `elementFromPoint`, `getSelection`, `captureStream`.
- `Animation.reverse()`, and `Element.animate` with `composite`.
- `getComputedStyle` for `::before` and `::after`.

Web workers, WebAssembly, WebAudio, WebSocket, custom elements and `FileReader` are not there at all, so their names are `undefined`. Because of this, three.js loaders that need a worker, such as DRACOLoader and KTX2Loader, cannot work.

## Limits

| Limit | Value |
| --- | --- |
| Memory of the scripts, with the files that they load | 512 MB |
| Time until the page is ready | 20 seconds |
| Time for one frame call | 10 seconds |
| Levels of nested elements | 512 |
| Memory of WebGL | 2 GB |
| Memory of WebGPU | 2 GB |
| Time for one WebGPU job | 20 seconds |
| WebGPU canvases | 16, each with 8192 pixels for a side and 16777216 pixels |
| Memory of all 2D canvases and their pictures | 512 MB |
| Pixels of one 2D canvas | 16777216, and 16384 for each side |

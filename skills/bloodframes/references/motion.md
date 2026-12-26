# Motion with scripts

`performance.now()`, timers and `requestAnimationFrame` follow the film time. Everything must be loaded before the first frame. Modules can use `await` for this.

## GSAP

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

- Give each tween its film time as the last argument. This is easier to control than `"+=0.5"`.
- A lone `gsap.to()` does not follow the film. Put it in the timeline.
- Two tweens on the same property of the same element must not overlap in time. For a `from` that comes after another tween, use `fromTo` or `immediateRender: false`.
- Do not animate one element with GSAP and with CSS `@keyframes`.
- For letters: add `SplitText.min.js` of the same version, then `gsap.registerPlugin(SplitText)` and `SplitText.create("#title", { type: "chars" }).chars`.
- Other plugins load in the same way: `MotionPathPlugin.min.js` with `motionPath: { path: "#route", align: "#route", alignOrigin: [0.5, 0.5] }`.
- GSAP is not open source. Its licence allows normal use without a payment. Do not put the file in an open source repository.

A line that draws itself. The gap in `1 2` is longer than the line, so that a round cap does not leave a dot at the end. `autoRound: false` is necessary, because GSAP rounds pixel values and the line would appear in one step:

```html
<script src="https://cdn.jsdelivr.net/npm/gsap@3.15.1/dist/gsap.min.js"></script>
<svg width="600" height="100" viewBox="0 0 600 100" fill="none" stroke="#ffc857" stroke-width="8" stroke-linecap="round">
  <path id="line" pathLength="1" stroke-dasharray="1 2" stroke-dashoffset="1" d="M20 50 C 200 0, 400 100, 580 50"/>
</svg>
<script>
  const tl = gsap.timeline({ paused: true });
  tl.to("#line", { strokeDashoffset: 0, duration: 1, autoRound: false }, 0.5);
  window.__timelines = window.__timelines || {};
  window.__timelines["main"] = tl;
</script>
```

A counter:

```html
<script src="https://cdn.jsdelivr.net/npm/gsap@3.15.1/dist/gsap.min.js"></script>
<p id="count">0</p>
<script>
  const tl = gsap.timeline({ paused: true });
  const value = { now: 0 };
  tl.to(value, { now: 1250, duration: 2, ease: "power2.out", onUpdate: () => {
    document.getElementById("count").textContent = Math.round(value.now).toLocaleString("en-US");
  } }, 0.5);
  window.__timelines = window.__timelines || {};
  window.__timelines["main"] = tl;
</script>
```

Give numbers `font-variant-numeric: tabular-nums`, so that they do not shake.

## Canvas and three.js

Draw in the event `hf-seek`. It comes one time for each frame, with the film time in seconds.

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

- Clear or fill the full canvas in each frame.
- The root needs `data-no-timeline` if a page loads GSAP but the root has no timeline.
- GSAP and canvas together: let the timeline change a plain object, and draw it in `hf-seek`. The timeline moves first.
- Random positions: calculate them one time while the page starts, not in `hf-seek`.

three.js (0.170.0 and 0.188.0 are tested):

```html
<canvas id="stage" width="640" height="360"></canvas>
<script type="importmap">{ "imports": { "three": "https://cdn.jsdelivr.net/npm/three@0.188.0/build/three.module.js", "three/addons/": "https://cdn.jsdelivr.net/npm/three@0.188.0/examples/jsm/" } }</script>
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

- `setSize(width, height, false)`, and no `setPixelRatio`.
- `mixer.setTime(time)`, not `mixer.update(delta)`. No `THREE.Clock`.
- `await loader.loadAsync("model.glb")` before you add the listener. Draco and KTX2 files do not work.
- A camera move with GSAP: `tl.to(view, { x: 4, z: 9, duration: 2 }, 1)` on a plain object `view`, then in `hf-seek` `camera.position.set(view.x, 1, view.z)` and `camera.lookAt(0, 0, 0)`.
- `InstancedMesh`, shadows, and `CanvasTexture` with a bundled font work. Do not set `shadowMap.type`: three.js 0.188 has removed `PCFSoftShadowMap`.
- Put text in HTML over the canvas, not in the 3D scene. It is sharper and easier to change.

## WebGPU

`navigator.gpu`, `webgpu` canvases and `WebGPURenderer` with TSL work. Import `three` and `three/webgpu` from `build/three.webgpu.js`, and `three/tsl` from `build/three.tsl.js`. Call `await renderer.init()` in the module, and draw in `hf-seek` from `event.detail.time`. Do not use `timestamp-query` or external textures. Start from [webgpu-dust.html](../examples/webgpu-dust.html).

For a glow, add `"three/addons/": "https://cdn.jsdelivr.net/npm/three@0.188.0/examples/jsm/"` to the import map, and draw with a pipeline:

```js
import { pass } from "three/tsl";
import { bloom } from "three/addons/tsl/display/BloomNode.js";

const pipeline = new THREE.RenderPipeline(renderer);
const picture = pass(scene, camera).getTextureNode();
pipeline.outputNode = picture.add(bloom(picture, 0.45, 0.5, 0.55));
```

In `hf-seek`, call `pipeline.render()` and not `renderer.render(scene, camera)`.

The first run of a film with noise or bloom can need some seconds to compile its shaders. Later runs are faster. Put all `--at` times in one `snapshot` command.

## anime.js and Lottie

- anime.js 4: `autoplay: false`, and `window.__hfAnime = [animation]`.
- lottie-web: `renderer: "svg"`, `autoplay: false`, and `window.__hfLottie = [animation]`. Load the data with `await (await fetch("logo.json")).json()` in a module, and give it as `animationData`.
- If `lint` gives `missing-timeline`, add `data-no-timeline` to the root.

## Not there

Web workers, WebAssembly, WebAudio, `Intl.DateTimeFormat`, `toLocaleDateString`, and number formats other than `en-US`. For a point between thousands, write `value.toLocaleString("en-US").replaceAll(",", ".")`.

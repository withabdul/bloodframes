# Architecture

bloodframes reads one HTML file and writes one MP4, WebM, MOV or GIF file. It does not use a browser. The program is in Blood. C files connect it to QuickJS, to WebGL, to WebGPU and to the 2D canvas.

## Folders

A namespace has the same name as its folder. Large folders under `web/` have their own namespace, for example `web.css`. A single file in `web/`, `media/` or `canvas/` can also have its own namespace, for example `media.sound` or `ease`.

| Folder | Work |
| --- | --- |
| `main.blood` | Start of the program. Gives the real services to `command.run` |
| `command/` | Command line, exit codes, and the start code for films written in Blood |
| `web/` | HTML parser, CSS cascade, clip times, layout, and the change from boxes to paint marks |
| `web/film/` | One HTML film: open, check, snapshot and render. `stage.blood` has the frame loop |
| `script/` | JavaScript. Blood side in `*.blood`, browser objects in `js/`, QuickJS connection in `shim/host.c` |
| `gl/` | WebGL 1 and WebGL 2 for scripts. Browser objects in `js/`, ANGLE connection in `shim/webgl.c`. `shim/platform.h` has the locks, folders and libraries of each system, for `gl/` and `gpu/` |
| `gpu/` | WebGPU for scripts. Browser objects in `js/gpu.js`, GPU thread in `shim/lane.c`, connection to scripts in `shim/webgpu.c` |
| `canvas2d/` | The 2D canvas for scripts. Browser objects in `js/`, call recorder in `shim/recorder.c`, drawing in `*.blood` |
| `text/` | Fonts, fallback, text direction, line breaks, shaping, glyph outlines and color glyphs |
| `canvas/` | Pixels: paths, coverage, blur, images and NV12 |
| `media/` | Asset rules and cache, images, video frames, sound mix, ffmpeg calls |
| `pipeline/` | Output formats, codec choice, the ffmpeg encoder, and the frame loops for films written in Blood |
| `films/` | The built-in `intro` film, written in Blood |
| `samples/` | HTML films |
| `bench/` | Speed measurement of the painter |
| `release/` | Package for Windows: build script, check script, README and sample film |

## From HTML to video

1. `command` reads the arguments. `web.film.entry_file` changes a folder to its `index.html`. Then `command` calls `web.film.Film.open`.
2. `web.markup` makes a document tree. `media.assets` finds each file or download.
3. If the page has scripts, `script.Scripted.open` runs them until the page is ready. If not, `web.cascade` calculates the styles directly.
4. `Film.sample` tests some frames and collects findings. It also finds out if the scripts keep a state. If there is an error, the render stops here.
5. For each frame, the film gets its styles at time `t`. With scripts, the script clock moves to `t` first, and the result is a `Shot`: page, styles, images and canvas frames.
6. `web.layout` gives boxes. `web.compose` changes them to a `Picture`, a list of paint marks. `web.paint` paints the marks on an image.
7. The image becomes NV12, or stays BGRA for MOV, GIF and transparent video, and goes to ffmpeg through a pipe. ffmpeg mixes the sound tracks in the same run.

Frames can be painted in any order, because each one has its own `Shot`.

## Output formats

`pipeline/format.blood` has the ffmpeg arguments of each format, and `pipeline/pack.blood` changes a painted image to the bytes for ffmpeg.

- For WebM and MOV, `Film.clear` removes the white base of the picture. The first try writes an opaque file. When `pack` finds a pixel with an alpha of less than 250, it answers `NeedsAlpha`, and `render_stage` stops the encoder, starts the page again and writes all frames with alpha.
- The painter uses premultiplied colours, and both formats need straight colours. `canvas/straight.blood` divides by the alpha. Pixels without cover take a colour from beside them, so 4:2:0 colours and compression do not make dark edges.
- For GIF, ffmpeg makes the palette while it writes the frames without loss to a `.frames` file (FFV1). A second run of ffmpeg applies the palette. Thus the full film is never in memory. The ordered dither (Bayer) keeps still parts still, and is much faster than error diffusion.

## Films that keep a state

The correct picture for frame `n` is the picture after a new start of the page and frames 0 to `n` in order. Render, snapshot and lint use this rule.

- `Film.sample` visits some frames in time order, then goes back to three of them. A print of the document and the canvases shows if the picture is the same again.
- If the print is not the same, `Film.keeps_state` compares what is painted: the marks of the picture and the canvases that it shows, for each frame that was visited. Old values in elements that nobody can see make a new print, but they do not make a new picture. A film with a video uses the print only, because the video is not in the picture yet.
- If the pictures are not the same, `Film.is_same_forward` starts the page again and only goes forward, with more frame calls between the visited frames. A script can remember a value while the engine puts the elements back, so to go back can fail for a film that is correct. If the pictures are the same this time, a snapshot jumps to its frame, and an earlier frame starts the page again.
- If it is the same, the film depends only on time. A snapshot jumps to its frame, which is fast.
- If it is not the same each time, the film counts frames, uses an old value, or keeps a canvas picture. Then `Film.go_to` steps through each frame up to the wanted one. Lint does the same.
- For a film that keeps a state, `web/film/counting.blood` makes the same frame calls at the usual pace and at half pace. A value that changes the same way in both counts frames, and gives `counts-frames`.
- A runtime that `Film.sample` used does not make pictures. `Scripted.restart` starts the page again with the same assets. It uses the same list of allowed web files, and only from the cache.
- The render compares its frames with the three prints, if the prints did not change in `Film.sample`. A difference gives the finding `kept-state`: the video is correct, but a snapshot can be different.

Timers fire at their own time during a jump, and `Math.random` gets its seed from that time.

SVG shapes have one source: `web.compose.shape_steps`. The painter uses it, and `getBBox`, `getTotalLength` and `getPointAtLength` ask for it.

## Speed ramps

- `web/automation.blood` reads the lanes of `data-automation`. `media/ramp.blood` calculates the time in the source: the exact integral of the speed, segment by segment. A segment with `viaX` and `viaY` has no simple formula, so it uses Gauss integration with a fixed number of steps.
- Picture, sound, clip length and `currentTime` in scripts all use this one function. It depends only on the time, not on earlier frames.
- For a ramped video, ffmpeg gets the source times of the next 256 film frames and gives each source picture its film frame. After 256 frames the reader starts again with a seek. Times are absolute (`-copyts`), so a snapshot and a render select the same picture.
- For ramped sound, `media/stretch.blood` reads the source as a stream and joins pieces of 40 ms, each placed so that the wave continues. The result goes to a `.sound-NUMBER` file beside the `.part-NUMBER` file, and is deleted after the render. A ramp with one speed is a usual constant speed.

## Colour grading

- `web/grading` reads `data-color-grading`. `read.blood` checks the JSON and gives a `Grade` with notes. `book.blood` keeps every grade text and LUT of the film one time, and gives the grades of the elements at a time, with the values of the CSS variables. `mixer.blood` has the formulas of HyperFrames, for one colour.
- The formulas are too slow for every pixel. `Table` has the result for 65 x 65 x 65 colours, 4 levels apart, as three numbers in one `u64`. `web/paint/grade.blood` mixes the 4 nearest colours with whole numbers. The table keeps values below 0 and above 255, so the place where a colour becomes white is right.
- `compose` gives a graded `Image` mark its own source number, after the stills, clips and canvases. `Picture.toned` says how to make this source. Without a grade this list is empty, and the painter does nothing more.
- Colours and the vignette change the pixels of the source. Blur, pixelate, bloom and grain need the size on the film, so the picture is first drawn at this size (`needs_canvas`).
- `web/paint/toner.blood` keeps tables and graded stills in the `Store`, shared by all frames without a copy, 512 MB at most. A still with grain or with a grade that a script moves is not kept. The painter holds 3 kept stills at a time without a copy. More stills in one frame are copied.
- The numbers in `web/grading/grading_tests.blood` come from the formulas of HyperFrames, not from this program.

## Sound that changes over time

- `media/envelope.blood` gives the value of a lane at a time. It uses the curves of `media/ramp.blood`.
- `media/shape.blood` calculates the effects of `data-fx-chain`, then multiplies each sample with the `volume` lane. It reads the clip from ffmpeg after speed and loop, and writes a `.shaped-NUMBER` file beside the output. The file is deleted after the render. The fades and the mix stay in ffmpeg. A sound without a lane or an effect does not take this step.
- `media/effects` has the effects. `registry.blood` has the names, limits and tails, `rack.blood` runs a chain in blocks of 4096 samples, `peaks.blood` has oversampling, `saturate` and `truepeak`, and `room.blood` has the reverb, a convolution with an FFT. Each effect uses only sample numbers from the start of the clip, so the result is always the same.
- `saturate` and `truepeak` make the sound late. `Rack.lag` counts these samples and `shape.blood` cuts them.
- `web/effects.blood` reads `data-fx-chain`. `web/automation.blood` puts each `fx.*` lane in its effect.

## CSS, layout and paint

- `web.css.Draft` reads and mixes each property. `web.cascade` finds the winning rules. `script/computed.blood` writes a value back as text, so GSAP can animate it. A new property needs these three places, and its name in `script/js/style.js`.
- `@media` and `@supports` keep their rules in `Rule.when`. `Page.fit_sheets` compares them with the size of the film, not with a window. A nested rule becomes a usual rule with `:is(parent)`.
- Container units need the layout first. `web.layout.settle_containers` lays out the page, sends the container sizes to the cascade, and repeats until the sizes stay the same, but not more than eight times. A page without containers skips this step.
- Text of adjacent inline elements with the same font is one chain in `text/paragraph.blood`, so kerning and joined letters work across the elements. A box edge or an atom ends the chain.
- `canvas/overlap.blood` removes the extra winding where contours of one path overlap, so their edges are smoothed one time.
- Grid layout is in `web/layout/grid.blood`. The recursive layout functions keep small stack frames, because a page can have 512 levels. They read a style with `Scene.style`, which does not copy it.
- An element with a 3D transform becomes a `Warp` layer: the painter draws it flat, then casts it with a 3×3 matrix. Elements in one `preserve-3d` space are sorted by their planes (`Leaf.is_behind`): elements in the same plane keep the normal paint order, with `z-index`, and an element that is fully on one side of a plane is before or behind it. The depth of the center decides only if two planes cut each other. Planes that cut each other are not split.
- Masks, backdrop filters and warps are effects of a layer. A layer without effects takes the old path and costs nothing more.
- An SVG `<filter>` becomes a `web.picture.Graph` in its layer. `web/filter.blood` connects the inputs and checks the limits. `web/compose/filter.blood` reads the attributes in each frame. `web/paint/graph.blood` runs the steps on 8-bit pictures. In `linearRGB`, a picture keeps premultiplied linear light in the sRGB curve, so opaque pixels are the same in both colour spaces.
- An SVG image is a `web.drawing.Drawing`: its own document and styles, with nothing from the page. `web.compose` puts an `Art` in the picture for each use, with its CSS size. `web/paint/art.blood` finds the pixels that it needs, and the usual SVG code draws it one time for `web.paint.Store`. The size in pixels is exact without a `scale`. With one, it goes up in steps, so a moving scale does not draw it for each frame.
- `web.paint.Store` keeps SVG images, noise, and the steps that use only noise, between frames. All paint workers use it. The key is the text of all values that change the picture. It has a limit of 256 MB, and the oldest pictures go first.

What the engine does not know stays a finding. Examples are `@container`, `@property`, `<pattern>`, `<textPath>`, `zoom`, `ch`, `text-indent` and subgrid.

## Threads and runtimes

- One JavaScript runtime makes all shots, in time order, on the main thread. It runs on a fiber, so a script can ask Blood a question and wait for the answer.
- WebGL calls run on the same thread as the script. A lock lets only one runtime use the GPU at a time. The pixels come back through a ring of three buffers.
- A WebGL 1 canvas is a real OpenGL ES 2.0 context in ANGLE. Its extra functions come only from extensions. `getExtension` gives null for each name that is not in the table in `gl/shim/webgl.c`.
- WebGPU does not use this lock. Each runtime has its own GPU thread, called a lane, with its own wgpu instance. `gpu.js` writes the calls to a list of numbers, and the lane checks and runs them in order. The script waits only when it reads a value, such as a mapped buffer or an error scope. For the script, the answer then comes at the same film time on each computer.
- The pixels of WebGPU canvases come back through a ring of four buffers, so a frame does not wait for its own pixels.
- A film with a compute state gets its frames in order, because the one runtime makes all shots in time order. For an earlier time, the page starts again.
- A 2D canvas that the script cannot reach any more is freed. The program collects garbage before it reports `canvas-memory`, so the result does not depend on the time of a collection.
- anime.js and Lottie animations follow the film time in `script/js/extras.js`. Lottie time starts at the start of the nearest composition.
- 2D canvas calls are only recorded. Blood draws them on the same thread when a script reads pixels, when the record is large, and at the end of each frame call. All 2D canvases share one record, so a copy from one to another sees the correct pixels.
- Workers paint a batch while the main thread sends the last batch to ffmpeg and makes the next shots. Workers only read shots.
- A batch has 12 frames. It is smaller for pages with very many elements and for large videos. With WebGL it can be smaller, because each frame then keeps about four copies of the canvas size. `CANVAS_MEMORY` in `web/film/stage.blood` sets the limit. A render does not take the picture of a canvas with `visibility: hidden`, except in the frames that the check before the render remembered.
- The `intro` film uses the GPU window code in `pipeline/window.blood`. HTML films do not.

## State of a page with scripts

`Scripted` has these parts:

- `engine`: the runtime, its limits, and if it stopped.
- `origin`: the page and findings before the first script, for a restart.
- `assets`: fonts, images, media and the asset store.
- `now`: time, styles and layout for the current moment. They are calculated when a script asks for them.
- `due`: work that a change made necessary. Styles are due for nothing, for some nodes, or for everything.

## Who owns what in C

- `script/shim/host.c` owns the QuickJS runtime, the fiber, the time limits, and the text that goes between JavaScript and Blood.
- A C function that film code can reach must read all numbers and names first, and take a pointer into a buffer last. Reading a value can run film code that frees the buffer or selects another canvas.
- The files in `js/` take the built-ins that they use when the runtime starts, so a film cannot replace them.
- `canvas2d/shim/recorder.c` owns the record of the 2D canvas calls and the copies of 2D canvas frames. `canvas2d.Boards` in Blood owns the pixels, the drawing state and the pictures. A canvas without new drawing gives its last copy again.
- `gl/shim/webgl.c` owns the ANGLE display, the contexts, the GPU memory count and the canvas frames. `host.c` uses it only through `webgl.h`.
- `gpu/shim/lane.c` owns the wgpu objects. Scripts have only an index and a count for each object, and the lane checks both, with each size, offset and enum, before a call.
- wgpu-native can stop with a Rust panic, for example after an internal error. The lane catches a panic, a stack overflow and a job of more than 20 seconds, and does not use that thread again. The film gets `webgpu-lost`, and the process continues. After three such threads, WebGPU does not start again in this process.
- On Windows, an exception handler catches the panic and the stack overflow. On Linux and macOS, signal handlers do it: `SIGABRT`, which a Rust panic gives at the end, and `SIGSEGV` or `SIGBUS` in the 1 MB guard below the stack of the lane. The handler only sets a flag and stops the thread, and the script sees the flag in 0.5 seconds or less. It catches each `abort` on the lane thread, also one of the graphics driver. A crash in a different thread of the driver ends the process on all systems. The handlers stay in the process, and give all other signals to the handler that was there before.
- `gpu/shim/compiled.c` keeps the results of `D3DCompile` in memory (64 MB) and in `%LOCALAPPDATA%\bloodframes\shaders` (256 MB), so a restarted page and the next command do not compile the same shaders again. A file is used only if its source, its hash and the version of the compiler are the same. Vulkan and Metal have no such cache here.
- ANGLE keeps compiled programs in memory, so a restarted page does not compile its shaders again.
- Blood must release each canvas frame that it gets. `script.Scripted.release` does this.

## Assets and safety

- A film can read files in its own folder only. `--allow-outside` removes this limit. Network paths are not allowed.
- Only `file`, `data`, `http` and `https` addresses work. A download from `https` cannot continue on `http`.
- A download can have 256 MB and take 60 seconds. It goes to `bloodframes/assets` in the user's local data folder, with a hash that is checked before each use. `--offline` uses only this cache.
- Before a film script starts, `web/prefetch.blood` downloads the web files that the HTML, the linked CSS and the import maps name, and the modules that these files import with a literal name. After that, scripts can use only these files. A script cannot send data out, because no new request is possible. `--allow-script-network` removes this limit.
- A download to a loopback, private, link-local or reserved address is always refused. The program resolves the host itself, checks each address, and gives curl only these addresses. It does this again for each redirect. Relative addresses in downloaded CSS and modules use the address after the redirects.
- A render or a snapshot writes to a `.part-NUMBER` file in the output folder. It gets the final name only after success, so a failure keeps the old file.
- If a video file is damaged or cut off, and the film needs the missing part, the render stops with an error. A video that is only shorter than its clip keeps its last picture.
- Scripts cannot load a new file after the first frame. This keeps each render the same.
- `web/nest.blood` puts each file from `data-composition-src` into the film's document before the other steps. Styles, ids, scripts and variables of a nested file apply only inside its host. A line number of a nested file is `file number * 1048576 + line`, and `web.nest.located` changes it back to a file and a line. Nested files can go 20 levels deep, and the document can have 100000 elements.
- `script/js/nest.js` gives each nested script its own `document`, `gsap` and variables. `script/js/extras.js` has the observers, `Element.animate` and the other small browser APIs.
- Scripts have limits: 512 MB of memory with the files that they load, 512 levels of nested elements, 20 seconds for setup and 10 seconds for each frame call. WebGL and WebGPU each have a limit of 2 GB for each runtime. All 2D canvases and their pictures together have 512 MB, and one 2D canvas can have 16,777,216 pixels.
- One total has the memory of the script engine, the page text, the 2D recorder, `Path2D` objects, and saved canvas states. `Scripted.count_memory` gives the Blood part to `bfscript_hold_memory`, which lowers the QuickJS limit. Native buffers that a script can grow must use `js_realloc_rt`, so QuickJS counts them.
- `command/shim/guard.c` puts the process and its children in a Windows job object. At the limit, it writes a message and ends all of them with exit code 4. A hard limit at 125% stops a very fast growth. Other systems have no such limit.
- The limits stop hostile films, but a large film can still take hours. A service that renders films of other people must also set a time limit and use a separate account.
- `web/rules.blood` sorts CSS rules by id, class and tag, so an element is compared only with rules that can match.
- `bench/fuzz.blood` changes seed files and gives them to the parsers. Build it with `blood build bench.fuzz.main -o OUT`, then run `OUT TARGET SEED SECONDS FILES`. The targets are `woff`, `pam`, `probe`, `path`, `page`, `css` and `gpu`.
- The `gpu` target runs `bench/gpu_fuzz.js` with a new seed in each case: random WebGPU calls with wrong values. Use `bench/gpu_fuzz.js` as the file.
- `bench/filters.blood` measures each filter step at 1920x1080. Build it with `blood build bench.filters.main -o OUT`.
- The program looks for the ANGLE files beside the executable. Without them, WebGL films give a finding. ANGLE compiles shaders with `d3dcompiler_47.dll`. Windows 10 and 11 have this file, and the program loads it only from the Windows system folder. WebGPU uses the same file, and `wgpu_native.dll` also comes only from the folder of the executable.
- On Linux, WebGL asks the Vulkan loader for a graphics card first. Without one, it sets `VK_ICD_FILENAMES` for the process to `vk_swiftshader_icd.json` beside the program, and SwiftShader draws. WebGPU uses the Vulkan driver of the system, also one that draws with the processor, and SwiftShader only without a driver. On macOS, both use Metal, and there is no replacement for it. WebGPU is off there unless `BLOODFRAMES_METAL_WEBGPU` is `1`, because pictures were wrong in CI without an error ([limits](docs/limits.md)).

## Tests

You need Blood, ffmpeg, curl and a POSIX shell such as Git Bash.

```sh
sh setup-tests.sh
blood check
blood lint
blood test
```

`setup-tests.sh` downloads GSAP, anime.js, Lottie, three.js, a test model, ANGLE and wgpu-native for the current system, and checks their hashes. It also makes the sample assets with ffmpeg. These files are not in git. If a file is missing, the test "all downloaded test files are here" gives its name.

To test one part, use `blood test -k TEXT`.

## ANGLE

`sh gl/angle/build.sh` builds `libEGL.dll` and `libGLESv2.dll` from the official ANGLE source and puts them in `gl/vendor/win-x64`. It needs Git Bash, Python 3.9, LLVM, the Visual Studio C++ tools and a Windows SDK. `gl/angle/pins.sh` has the versions. The script downloads the sources, `gn` and `ninja` to `out/angle-work` (about 500 MB in total) and checks them. It uses 5 jobs at low priority. `ANGLE_JOBS` changes this number.

- `gl/angle/root` is a small `gn` workspace. ANGLE is a guest in it (`angle_has_build = false`), so its own `BUILD.gn` selects the source files, and the Chromium build system is not necessary.
- `gl/angle/args.gn` keeps only the Direct3D 11 renderer.
- The C++ runtime is static. The same pins, MSVC tools and Windows SDK give the same bytes in each folder.
- `out/angle` keeps the DLL files, their symbols and the build log.

Without this build, `setup-tests.sh` uses the ANGLE files of headless-gl. They are good for development, but not for a release. `gl/vendor/SOURCES.md` tells you more.

`gl/angle/build.sh` is only for Windows. Linux and macOS always use the files of headless-gl. `gl/angle/files.sh` has their hashes.

## wgpu-native

`wgpu_native.dll` gives WebGPU on Direct3D 12. On a PC without a suitable GPU, it uses WARP, the software renderer of Windows. `sh gpu/fetch-wgpu.sh` gets the official file and checks its hash. That file needs `vcruntime140.dll`, which a clean PC does not have, so it is for development only.

`sh gpu/wgpu/link.sh` links the official static library of the same release again, with the static C runtime and with only the functions that `lane.c` uses. It needs LLVM, the Visual Studio C++ tools and a Windows SDK, but not Rust. `gpu/wgpu/pins.sh` has the version and the hashes. The same tools give the same bytes. If you change the version, also change `gpu/vendor/include` and part 3 of `THIRD_PARTY_NOTICES`.

On Linux and macOS, `gpu/fetch-wgpu.sh` gets the official shared library. `gpu/wgpu/files.sh` has the hashes. On Linux it also gets SwiftShader and the Vulkan loader from headless-gl.

## Release

`sh release/build.sh` makes `out/release/bloodframes-VERSION-windows-x64.zip`. Run `sh gl/angle/build.sh` and `sh gpu/wgpu/link.sh` before it: the script stops if our own files are not there. It also runs `release/check.sh`, which extracts the package to a new folder and uses it with a clean `PATH`. The version is in `command/version.blood` only.

`libvcruntime` in `package.blood` links the Visual C++ runtime into the program, so a user does not need to install it. The check stops if the program needs a DLL that is not a part of Windows.

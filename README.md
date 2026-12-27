# bloodframes

[![CI](https://github.com/withabdul/bloodframes/actions/workflows/ci.yml/badge.svg)](https://github.com/withabdul/bloodframes/actions/workflows/ci.yml)

bloodframes turns HTML into video. You write a film as one HTML file with CSS, JavaScript, GSAP, three.js or canvas, and the program writes an MP4, WebM, MOV or GIF. It does not use a browser: layout, text, painting, WebGL and WebGPU are in one program, written in the [Blood](https://github.com/anomalyco/blood) language. ffmpeg reads and writes the video and the sound.

[![Teaser of bloodframes, made with bloodframes](docs/images/teaser.webp)](samples/teaser)

This teaser is a bloodframes film too. Its source is one HTML file: [`samples/teaser/film.html`](samples/teaser/film.html).

The film format is the one of HyperFrames, so many of its films work here. See [Moving from HyperFrames](docs/hyperframes.md).

| | | |
| --- | --- | --- |
| [![Chart with wind turbines](docs/images/angin.jpg)](samples/angin) | [![3D model of Borobudur](docs/images/candi.jpg)](samples/candi) | [![Cards above the sea at night](docs/images/mercusuar.jpg)](samples/mercusuar) |
| [`angin`](samples/angin): SVG and GSAP | [`candi`](samples/candi): three.js and GSAP | [`mercusuar`](samples/mercusuar): video and sound |

## Status

- Version 0.1.0. **There is no release yet.** There is no download, so you must [build it from source](#build-from-source).
- It runs on Windows, Linux and macOS, with WebGL and three.js on each of them. WebGPU is off on macOS:

| System | WebGL uses | WebGPU uses | Tested with |
| --- | --- | --- | --- |
| Windows 10 or 11, x86-64 with AVX2 | Direct3D 11 | Direct3D 12 | An Intel GPU, and without a GPU |
| Linux, x86-64 or arm64, tested on Ubuntu 24.04 | Vulkan | Vulkan | Only without a GPU |
| macOS 15, Apple silicon | Metal | Off, see [limits](docs/limits.md) | Tests only, on the virtual GPU of the test machine. A full render is not verified |

Without a GPU, the processor draws WebGL and WebGPU on Windows and Linux. This is slower.

- It is not a full browser. It supports a large part of HTML, CSS and SVG, but not all. If a film uses something that is not supported, `lint` tells you the file and the line. Read [Known limits](docs/limits.md).

## What it can do

| Part | Support |
| --- | --- |
| Layout | Block, inline, flex, grid, absolute positions, container units |
| CSS | Variables, nesting, `@keyframes`, `@media`, filters, blend modes, masks, clip paths, 3D transforms |
| Text | Four bundled font families, web fonts, colour emoji, Arabic, Hebrew, Devanagari, Thai |
| SVG | Shapes, gradients, masks, text, filters such as `feTurbulence` and `feDisplacementMap`. No patterns |
| Scripts | GSAP, anime.js, Lottie, three.js, D3 |
| Canvas | 2D, WebGL 1, WebGL 2 and WebGPU with compute shaders |
| Media | Pictures with SVG, video with transparency, colour grading, sound with volume, fades and effects, speed ramps |
| Parts | Nested HTML files with variables |
| Output | MP4 (H.264), WebM (VP9), MOV (ProRes) and GIF, 1 to 240 frames per second. WebM and MOV can be transparent |

## Install

1. [Build the program](#build-from-source). Keep the files from `gl/fetch-angle.sh` and `gpu/fetch-wgpu.sh` beside the program. On Windows, they are `libEGL.dll` and `libGLESv2.dll` for WebGL films, and `wgpu_native.dll` for WebGPU films.
2. Install FFmpeg: `winget install Gyan.FFmpeg`, `sudo apt install ffmpeg` or `brew install ffmpeg`. Then open a new terminal.
3. Check it: `bloodframes --version`.

These pages write `bloodframes` for the program. Put its folder in your `PATH`, or write the full path.

## A first film

Save this as `film.html`:

```html
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <style>
    body, h1, p { margin: 0; }
    #film { position: relative; width: 1280px; height: 720px; overflow: hidden; background: #0a1020; color: #f7f3ea; font-family: Inter, sans-serif; }
    .words { position: absolute; left: 96px; bottom: 96px; }
    h1 { font-size: 112px; line-height: 1; letter-spacing: -0.03em; animation: rise 0.8s cubic-bezier(0.16, 1, 0.3, 1) 0.2s both; }
    p { margin-top: 24px; font-size: 36px; color: #ffc46b; animation: rise 0.8s cubic-bezier(0.16, 1, 0.3, 1) 0.5s both; }
    @keyframes rise { from { opacity: 0; transform: translateY(48px); } to { opacity: 1; transform: translateY(0); } }
  </style>
</head>
<body>
<div id="film" data-composition-id="main" data-start="0" data-width="1280" data-height="720" data-duration="3">
  <div class="words">
    <h1>Hello, film</h1>
    <p>Made from one HTML file</p>
  </div>
</div>
</body>
</html>
```

Then run the three commands:

```sh
bloodframes lint film.html
bloodframes snapshot film.html --at 2 -o frame.png
bloodframes render film.html -o film.mp4
```

`lint` finds problems and writes nothing. `snapshot` writes one picture. `render` writes the film: end the name with `.webm`, `.mov` or `.gif` for another format. `--quality draft` makes a small file to check your work, and `--quality publish` is for YouTube, Instagram and TikTok. All options are in the [CLI reference](docs/cli.md).

More films are in [`skills/bloodframes/examples`](skills/bloodframes/examples) and [`samples`](samples).

## Documents

**[All documents](docs/README.md)**, in groups. The most used pages:

- [Film format](docs/film-format.md): timing, media, nested files, variables
- [HTML, CSS and SVG](docs/css.md): each property that works
- [Command line](docs/cli.md): commands, options, video formats
- [Findings](docs/findings.md): each code of `lint`, with its fix
- [Architecture](ARCHITECTURE.md), for people who change the program

## For AI agents

[`skills/bloodframes`](skills/bloodframes/SKILL.md) is a skill that teaches an agent to write films with this program. Copy the folder to the skills folder of your agent, for example `.claude/skills/bloodframes`.

## Build from source

### Windows

You need [Blood](https://github.com/anomalyco/blood) 0.0.25 with the LLVM and Visual Studio C++ tools that it uses on Windows, FFmpeg, curl, and a POSIX shell such as Git Bash.

```sh
blood pkg fetch
blood build --release -o out/bloodframes.exe
sh gl/fetch-angle.sh out
sh gpu/fetch-wgpu.sh out
```

The first command downloads the Blood packages. The third downloads the two WebGL files, and the last downloads the WebGPU file. They check the hashes. If you made the files with `sh gl/angle/build.sh` and `sh gpu/wgpu/link.sh`, they copy your files. [Architecture](ARCHITECTURE.md#angle) tells you more. To run the tests:

```sh
sh setup-tests.sh
blood test
```

### Linux and macOS

You need [Blood](https://github.com/anomalyco/blood) 0.0.25, Clang 19 or newer, FFmpeg and curl. The tests also need `sha256sum` and Python. On Ubuntu 24.04, install `clang-20` and `lld-20`, and put `/usr/lib/llvm-20/bin` first in your `PATH`. On macOS, use Xcode 16.4 or newer.

```sh
blood pkg fetch
blood build --release -o out/bloodframes
sh gl/fetch-angle.sh out
sh gpu/fetch-wgpu.sh out
```

The last two commands download the WebGL and WebGPU files for your system and check the hashes. They need `unzip`. Keep all these files beside the program:

| System | WebGL | WebGPU |
| --- | --- | --- |
| Linux | `libEGL.so`, `libGLESv2.so`, and the driver files | `libwgpu_native.so`, and the driver files |
| macOS | `libEGL.dylib`, `libGLESv2.dylib` | `libwgpu_native.dylib` |

The driver files are `libvulkan.so.1`, `libvk_swiftshader.so` and `vk_swiftshader_icd.json`. They draw with the processor if the computer has no GPU with a Vulkan driver. For a GPU, install its Vulkan driver, for example `mesa-vulkan-drivers` for Intel and AMD. That package also makes WebGPU without a GPU much faster. On Linux, WebGL also needs `libx11-6` and `libxcb1`, but no X server.

To run the tests:

```sh
sh setup-tests.sh
blood test
```

One test writes a WebP picture. On macOS, it needs `ffmpeg-full` from Homebrew. Put it in your `PATH`: `export PATH="$(brew --prefix ffmpeg-full)/bin:$PATH"`.

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md). Report a security problem [in private](SECURITY.md).

## Licence

[Apache 2.0](LICENSE). The work of other people in the program is listed in [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES).

GSAP and three.js are not in this repository. GSAP is free to use, but its [licence](https://gsap.com/licensing/) is not an open source licence. Films load these files from a CDN or from their own folder.

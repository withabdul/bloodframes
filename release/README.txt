bloodframes VERSION
Turns HTML and CSS films into MP4, WebM, MOV or GIF files, without a browser.

You need
- Windows 10 or 11, 64-bit, on a processor with AVX2.
- FFmpeg: run `winget install Gyan.FFmpeg`, then open a new terminal.

Try the sample, from this folder
  .\bloodframes.exe lint sample\film.html
  .\bloodframes.exe snapshot sample\film.html --at 2 -o frame.png
  .\bloodframes.exe render sample\film.html -o film.mp4

All commands: .\bloodframes.exe help

Keep libEGL.dll, libGLESv2.dll and wgpu_native.dll beside bloodframes.exe.
WebGL films need the first two, and WebGPU films need the last one.

Documents: the docs folder. Start with docs\film-format.md.

For AI agents: copy skills\bloodframes to the skills folder of your agent, for
example .claude\skills\bloodframes, and add this folder to your PATH.

License: Apache 2.0, see LICENSE. Work of other people: THIRD_PARTY_NOTICES.

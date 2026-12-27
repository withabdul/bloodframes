# Known limits

- **The systems are not tested equally.** The tests run on Windows, Ubuntu 24.04 (x86-64 and arm64) and macOS 15 (Apple silicon). On Linux, WebGL and WebGPU were tested only with drivers that draw on the processor, and on macOS only with the virtual GPU of the test machine. A real GPU on these two systems is not tested. The memory limit works only on Windows. On x86-64, the processor must have AVX2.
- **Not a browser.** The engine has its own layout, text and painting. The result is close to a browser, but not equal in each pixel. Always look at snapshots.
- **HTML and CSS are not complete.** [css.md](css.md) has the list. What is missing gives a finding.
- **JavaScript runs without a JIT compiler.** Heavy calculations in each frame are much slower than in a browser. Calculate once while the page starts.
- **No sound from scripts.** Sound comes only from `<audio>` and `<video>`.
- **Output is MP4, WebM, MOV or GIF**, with even sizes up to 8192 pixels. Only WebM and MOV can be transparent. In MP4 and WebM, thin red or blue lines lose some sharpness, as in most video. A GIF has 256 colours for the full film, so many different colours show as a pattern of dots.
- **A film that keeps a state is slow to check.** For a snapshot at 20 seconds, the engine must first run all earlier frames.
- **Right-to-left text in the 2D canvas** always starts with `direction = "ltr"`.
- **WebGL and WebGPU pictures can be a little different** on different graphics cards and systems. For the same pixels each time, render on the same computer.
- **The sizes of the parts are limited.** See the table in [scripts.md](scripts.md#limits). A CSS picture can have 67 million pixels, and a nested file 16 MB.
- **Most attributes that the engine does not know give no finding.** `lint` finds spelling mistakes in timing attributes such as `data-durration`, but not in others, so look at your snapshots.

## Not a protected sandbox

A film is code. The engine limits what a film can read and download, but it has had no independent security review. Do not render films from people that you do not trust on a machine with secrets.

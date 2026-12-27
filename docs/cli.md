# Command line

```text
bloodframes lint film.html [--json]
bloodframes snapshot film.html --at 2.5 -o frame.png
bloodframes render film.html -o film.mp4 [--fps 30]
bloodframes render film.html -o film.webm
```

The film is an HTML file or a folder. For a folder, the program uses the `index.html` in it. Without `index.html`, the command stops and tells you what to do.

## Commands

| Command | Work |
| --- | --- |
| `lint` | Opens the film, tests some frames in the full length, and prints all findings. It writes no file |
| `snapshot` | Writes one PNG for each `--at` |
| `render` | Writes an MP4, WebM, MOV or GIF. See [Video formats](#video-formats) |
| `intro` | Renders a short built-in film. It is a test of the GPU, and is not made from HTML |
| `help`, `--help`, `-h` | Prints all commands |
| `version`, `--version`, `-V` | Prints the version |

## Options

| Option | For | Meaning |
| --- | --- | --- |
| `-o`, `--output` | `snapshot`, `render` | Output file. For `render`, the end of the name selects the format. Without it, the name of the film with `.png` or `.mp4`, beside the film. For the folder `intro`, this is `intro/index.mp4` |
| `--at` | `snapshot` | Time in seconds. Write it again for more frames |
| `--fps` | all | Frames per second, a whole number from 1 to 240. The default is 30 |
| `--quality` | `render` | `draft`, `full` or `publish`. The default is `full`. See [Quality](#quality) |
| `--json` | `lint` | Prints the findings as JSON |
| `--offline` | all | Uses only files that were downloaded before. See [network.md](network.md) |
| `--allow-outside` | all | Allows local files outside the folder of the film |
| `--allow-script-network` | all | Allows scripts to download any public address |
| `--memory-limit` | all | Stops the command when the engine and ffmpeg together use more than this number of MB. The least is 256. The default is 8192, or 3/4 of the memory of the computer if that is less. `off` removes the limit. The environment variable `BLOODFRAMES_MEMORY_LIMIT` does the same. This works only on Windows |

With one `--at`, the picture has the name from `-o`. With more, the time is added: `-o frame.png --at 1 --at 2.5` writes `frame-1.0s.png` and `frame-2.5s.png`.

A snapshot shows the frame that is nearest to the time. A time after the end of the film is a wrong command.

A file that exists is replaced, but only after the command succeeds. If the command fails, the old file stays.

## Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Success. There can be warnings |
| 1 | The film has errors, or a file or a tool is missing |
| 2 | The GPU did not work. Only `intro` uses this code |
| 3 | ffmpeg failed, or the output file could not be written |
| 4 | The engine and ffmpeg used more memory than `--memory-limit` allows. Files with `.part` in the name can stay in the output folder |
| 64 | Wrong command or option |

## Output

`lint` prints its result to standard output. `snapshot` and `render` print findings and progress to standard error. A finding is two lines:

```text
film.html:12: error[unsupported-value]: `position: sticky` is not supported
  hint: Use a simpler value for this property
1 errors, 0 warnings
```

`lint --json` prints one JSON object:

```json
{
  "ok": false,
  "errors": 1,
  "warnings": 0,
  "findings": [
    {
      "severity": "error",
      "code": "unsupported-value",
      "message": "`position: sticky` is not supported",
      "file": "film.html",
      "line": 12,
      "hint": "Use a simpler value for this property"
    }
  ]
}
```

- `ok` is true if there are no errors.
- `severity` is `error` or `warning`. `code` is in the [table of findings](findings.md). `hint` can be empty.
- If the film cannot be opened, for example because the file or ffmpeg is missing, there is no JSON. The reason is on standard error, and the exit code is 1.

## Video formats

The end of the `-o` name selects the format. Another end, such as `.mkv`, is a wrong command.

| End | Picture | Sound | Transparent | Use |
| --- | --- | --- | --- | --- |
| `.mp4` | H.264, 4:2:0, 8 bits | AAC, 192 kbit/s | no | Everywhere. This is the default |
| `.webm` | VP9, 4:2:0, 8 bits | Opus, 128 kbit/s | yes | Web pages |
| `.mov` | ProRes 422 HQ, or ProRes 4444 if the film is transparent | PCM, 24 bits | yes | Video editors. The files are 20 to 40 times larger than MP4 |
| `.gif` | 256 colours, made from the full film | none | no | Short loops, for example in a README |

MP4, WebM and MOV use the same BT.709 colours in video range. If your ffmpeg does not have the encoder for a format, the command stops before the render, with exit code 3.

### Quality

`--quality` changes MP4 and WebM. MOV and GIF are the same with each quality.

| Quality | Use | MP4 | WebM |
| --- | --- | --- | --- |
| `draft` | To check your work. The file is small | Encoder of the graphics card at quality 30, or `libx264` `ultrafast` CRF 28. AAC 192 kbit/s | CRF 36, `realtime`, speed 8 |
| `full` | The default | Encoder of the graphics card at quality 20, or `libx264` `veryfast` CRF 18. AAC 192 kbit/s | CRF 20, `realtime`, speed 5 |
| `publish` | YouTube, Instagram and TikTok | Always `libx264` `fast` CRF 16, High profile, a key frame each 2 seconds, and a limit for the bitrate. AAC 320 kbit/s, 48 kHz | CRF 16, `good`, speed 2 |

The limit of `publish` is 20 Mbit/s for 1080p at 60 fps. It changes with the size and the fps, from 12 to 68 Mbit/s.

Measured one time on a laptop with Quick Sync, 1080p at 60 fps:

| Film | `draft` | `full` | `publish` |
| --- | --- | --- | --- |
| `samples/teaser`, 28 s | 36.8 s, 8.5 Mbit/s, 30 MB | 36.6 s, 19.1 Mbit/s, 68 MB | 46.9 s, 6.6 Mbit/s, 24 MB |
| A film of 60 s with SVG, filters and WebGL | 144 s, 5.9 Mbit/s, 44 MB | 142 s, 15.7 Mbit/s, 117 MB | 177 s, 5.6 Mbit/s, 42 MB |

With an encoder on the graphics card, `draft` is not faster than `full`, because the time goes to painting the frames. Use a smaller `--fps` for a faster check.

### MP4

For `draft` and `full`, it uses the encoder of the graphics card if ffmpeg has one that works: NVENC, Quick Sync or AMF. If not, it uses `libx264`. The choice is kept in `%LOCALAPPDATA%\bloodframes\codec`, or in `~/.cache/bloodframes/codec` on Linux and macOS. If `XDG_CACHE_HOME` is set, that folder replaces `~/.cache`. To choose, set the environment variable `BLOODFRAMES_CODEC` to `libx264`, `h264_nvenc`, `h264_qsv` or `h264_amf`.

### Transparent video

WebM and MOV are transparent where the film paints nothing. Do not give `html`, `body` or the root a background. If one of them has an opaque background, the film is opaque, and the file has no alpha channel.

- You do not need an option. The render starts without alpha. At the first frame that is not opaque, it starts again with alpha. Thus a film that becomes transparent late can take almost two times as long.
- The colours are straight, not premultiplied. Select "straight" or "unmatted" if your editor asks.
- Most browsers show the alpha of a WebM, but most editors do not. Use MOV for editors. ffmpeg shows the alpha of a WebM only with `-c:v libvpx-vp9` before `-i`.
- MP4, GIF and `snapshot` show white where the film paints nothing. To see a transparent film on a colour, give `html` a background for the snapshot.

### GIF

- A GIF loops forever. Its frame times are in 1/100 s, so at 30 frames per second they are 0.03 s and 0.04 s, and the length stays correct.
- Browsers do not play a frame time of less than 0.02 s correctly. For more than 50 frames per second, the render uses 50 and tells you.
- If the film has sound, the render tells you that the GIF does not have it.
- GIF files are large. Use a small film and `--fps 15`.
- While it works, the render keeps its frames without loss in a file beside the output, and deletes this file at the end. A long film needs much free disk space.

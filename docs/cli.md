# Command line

```text
bloodframes lint film.html [--json]
bloodframes snapshot film.html --at 2.5 -o frame.png
bloodframes render film.html -o film.mp4 [--fps 30]
```

The film is an HTML file or a folder. For a folder, the program uses the `index.html` in it. Without `index.html`, the command stops and tells you what to do.

## Commands

| Command | Work |
| --- | --- |
| `lint` | Opens the film, tests some frames in the full length, and prints all findings. It writes no file |
| `snapshot` | Writes one PNG for each `--at` |
| `render` | Writes an MP4 |
| `intro` | Renders a short built-in film. It is a test of the GPU, and is not made from HTML |
| `help`, `--help`, `-h` | Prints all commands |
| `version`, `--version`, `-V` | Prints the version |

## Options

| Option | For | Meaning |
| --- | --- | --- |
| `-o`, `--output` | `snapshot`, `render` | Output file. Without it, the name of the film with `.png` or `.mp4`, beside the film. For the folder `intro`, this is `intro/index.mp4` |
| `--at` | `snapshot` | Time in seconds. Write it again for more frames |
| `--fps` | all | Frames per second, a whole number from 1 to 240. The default is 30 |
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
| 4 | The engine and ffmpeg used more memory than `--memory-limit` allows. A `.part` file can stay in the output folder |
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

## Video format

`render` writes H.264 (4:2:0, BT.709) with AAC sound at 192 kbit/s. It uses the encoder of the graphics card if ffmpeg has one that works: NVENC, Quick Sync or AMF. If not, it uses `libx264`. The choice is kept in `%LOCALAPPDATA%\bloodframes\codec`. To choose, set the environment variable `BLOODFRAMES_CODEC` to `libx264`, `h264_nvenc`, `h264_qsv` or `h264_amf`.

MP4 has no transparency. There are no options for quality or for other formats. Convert the file with ffmpeg if you need them.

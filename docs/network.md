# Files and network

## Local files

- A path is relative to the HTML file. A path in a CSS file is relative to the CSS file.
- A film can read files only in its own folder and below. A path such as `../photo.png` gives the error `asset`. `--allow-outside` removes this limit.
- Network paths such as `\\server\share` are never allowed.

## Files from the web

- `http` and `https` addresses work for scripts, styles, fonts, pictures, video and sound.
- Each file is downloaded one time. The copy is in `%LOCALAPPDATA%\bloodframes\assets`, and its hash is checked before each use. You can delete this folder.
- The copy has no end date. Use addresses with an exact version, for example `gsap@3.15.1`, not `gsap@3` or `gsap@latest`.
- One download can have 256 MB and take 60 seconds.
- Addresses in a local or private network, for example `http://localhost`, are always refused.
- A download can fail for a short time. Run the command again.

## `--offline`

With `--offline`, the engine uses only the copies that it already has. A file that is not there gives the error `asset` with the text "not in the cache". To prepare a film, run `lint` one time with a network. Then use `--offline` for a render that cannot change.

## Network for scripts

A script cannot send data out. Before the first script runs, the engine downloads the web files that the page names:

- `src` and `href` in the HTML, addresses in CSS, and the import map
- modules that these files import with a fixed name

After this, `fetch` and loaders can use only these files. If a script needs another file, name it in the HTML:

```html not-tested
<link rel="preload" href="https://example.com/model.glb">
```

`--allow-script-network` removes this limit for all public addresses. Use it only for films that you trust.

# Contributing

## Before you start

- For a bug, open an issue with a small film that shows it.
- For a large change, open an issue first, so that we can agree on the design.
- Read [ARCHITECTURE.md](ARCHITECTURE.md). It tells you what each folder does.

## Set up

[Build from source](README.md#build-from-source) lists the tools. Then get the test files and run the tests:

```sh
blood pkg fetch
sh setup-tests.sh
blood check
blood test
```

`blood test canvas` runs the tests of one folder.

## Branches

- `main` is the only permanent branch. It must always build and pass the tests.
- Make a short branch for each change, for example `feat/svg-images` or `fix/grid-gap`, and open a pull request to `main`.
- A tag such as `v0.1.0` marks a release.

## Rules

- Do not use Chromium or another browser in the engine.
- Do not commit GSAP, three.js, DLL or HyperFrames files. `setup-tests.sh` downloads what the tests need.
- A feature that is not supported must give a clear finding in `lint`. It must not fail silently.
- Add a test for new behaviour, and correct the pages in `docs/` and `skills/bloodframes/`.
- If you add the work of other people, add its licence to `THIRD_PARTY_NOTICES`.

Your contribution has the [Apache 2.0](LICENSE) licence of the project.

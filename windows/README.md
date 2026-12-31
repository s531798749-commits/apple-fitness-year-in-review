# Windows · Offline browser edition

[中文使用教程](../README.md#windows) · [English guide](../README.en.md#windows)

Open the top-level `Windows.html` after extracting the complete project. This directory contains the local JavaScript, styles and animation data required by that page. The application does not upload files or contact a server.

The importer reads one HealthData XML stream directly or through the ZIP central directory. It checks ZIP length and CRC, rejects declared entities, and limits its parser to the fields used by Apple Health exports. The export path decodes the silent AVC frames, draws metrics and charts on Canvas, and muxes the encoded video and optional audio into a local MP4. System fonts, available codecs and hardware affect rendering. The text-free layer is 1080p even when the output canvas is 4K.

## Test on a development machine

The app has no runtime package dependencies. For development, use Python 3, Node.js 22 or later, and a recent Chrome or Edge. Run from the repository root.

```sh
python tools/sample.py
node --test tests/windows.test.cjs
```

The optional browser smoke test expects `playwright-core` in the Node module path. It uses a fresh browser profile and synthetic data, checks for unexpected web requests, and saves its output under `build/browser-test`. On Windows, use PowerShell.

```powershell
$env:ENGINE = "msedge"
$env:LANG_UI = "en"
$env:SIZE = "1080"
node tests/browser.cjs
```

Use `ENGINE=chrome`, `LANG_UI=zh`, `SIZE=2160`, `NO_BODY=1` or a local `AUDIO` path for additional checks. Test files and screenshots stay in the ignored build folder.

## Rebuild the silent layer on macOS

The browser loads `media/part*.js` locally, including under the file protocol. Each part encodes a segment of the original video byte stream, without audio, labels, names or health values. The first 505 frames use a separate intro if both body metrics are missing. To check a new build in an empty directory before replacing any bundled files, run the following commands on a Mac.

```sh
make build/Assets
mkdir -p build/web-motion
build/Assets plate build/web-motion/plate.mp4 --web
build/Assets intro build/web-motion/intro.mp4 --web
python3 tools/pack_motion.py build/web-motion build/web-motion/media
```

The packer is specific to the project's single-track, contiguous, non-reordered output. Do not use personal videos as input.

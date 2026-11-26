# Antic's Counter — Windows / Geode v6 source recreation

**Target:** Windows x64 · Geometry Dash 2.2091 · Geode v6.0.0

This project continues from the C++ files in the supplied Claude chatlog. It bundles the recovered original assets and the old Windows DLL as a reference, while building a separate source implementation.

## Build requirements

- Windows 10/11 x64
- Geode SDK v6.0.0
- Geode CLI v4 or newer
- CMake and a supported C++ toolchain configured by Geode
- Internet access for the first CMake configure, because GDReplayFormat is fetched through CPM

Set `GEODE_SDK` to the Geode SDK folder, open a PowerShell terminal with the C++ toolchain available, then run:

```powershell
.\build-windows.ps1
```

Or use `geode build` from this directory.

## Macro inputs

- `.gdr2`: parsed with maxnut/GDReplayFormat.
- `.txt`: simple text format, one event per line: `tick button down [player2]`.
  - Optional first line: `fps 240`
  - `down` is `1` for press and `0` for release.
  - `player2` is optional (`0` or `1`).
- Legacy GDR v1 is not currently implemented in this draft.

## What has been carried forward

- The macro model and per-input window search from the Claude source draft.
- Pause menu entry, macro picker, progress HUD, results table and CSV output draft.
- The original recovered font, visual assets and seven frame-window SFX files.

## Known work remaining

This is **not yet a 1:1 copy** and has not been compiled or tested. In particular, the original five-tab interface, manual/bands/display/render features, original TTR replay engine, and accurate game-frame timing still need to be reconstructed and validated. See `about.md` and `BUILD_STATUS.txt` before attempting a build.

The old DLL under `reference/` targets Geode 5.10.1 / GD 2.2081. It is included for offline reference only and is not linked into this project.

## Cloud build with GitHub Actions (no local compiler required)

This repository includes `.github/workflows/build-windows.yml`. After pushing the project to a GitHub repository, open **Actions**, select **Build Antic's Counter (Windows)**, and choose **Run workflow**. The workflow uses the official `geode-sdk/build-geode-mod` action to build the Win64 target using the Geode version in `mod.json`, then uploads the resulting package as an Actions artifact named `antics-counter-windows-geode`.

If the workflow fails, open the failed run and copy the first relevant CMake/compiler error from the build log. A successful workflow is required before an installable `.geode` can be claimed.

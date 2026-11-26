# Antic's Counter — Windows Geode v6 recreation project

This is an unofficial community source recreation based on recovered files and a Claude-generated C++ draft. The original author is anticroom. This project is not an official release and is not yet a verified 1:1 replacement.

## Original mod description (recovered)

> What is auto frame counting?
>
> It's a way to automatically find the window of the amount of frames/ticks you'd usually have on a specific input of a level, say if you're curious on how hard your level is then you could frame window count everything and figure out how tight those harder inputs actually are.
>
> Or if you're already familiar with window counting, this can be a easy tool to assist with the counting process while also getting a clean counter ui baked into the game without worrying about editing.

Original usage: open the auto counter button in the pause menu, import a macro, then press **count macro**.

## Credits from the original mod description

- NaN — inspiration and UI reference.
- Exiled_Shade — window ding audio and inspiration.
- Viwi — playtesting and feedback.
- Peony — rendering reference.
- Toastx — counting/ETA inspiration and permission to use TTR v2.2.4 for macro playback.
- Sizzy — inspiration and tick-splitting implementation.
- Razyy — logo design inspiration.

## Current recreation scope

- Windows x64 only.
- Geode v6.0.0 / Geometry Dash 2.2091 manifest target.
- Macro import draft: GDR2 via GDReplayFormat and a simple text format.
- Automatic frame-window search draft, HUD, results list, and CSV export draft.
- Original recovered image, font, and sound resources are included.

## Important limitations

- The supplied chatlog contains newly drafted C++ code, not anticroom's original source.
- The original TTR v2.2.4 playback engine was not included in the recovered source files. This draft does not contain TTR and must not be treated as behavior-equivalent to the original engine.
- Legacy GDR v1 files are not currently supported by the importer; convert them to GDR2 or use the included text format.
- The recovered original UI textures are bundled but the current UI code does not yet recreate the original five-tab UI or its exact layout/behavior.
- The current game-frame clock hook has not been validated against an in-game 2.2091 run. Accurate timing must be verified before trusting window results.
- This source has not been compiled against a local Geode v6 SDK in this environment, and no `.geode` binary is provided.

Do not install this draft into a main game profile until it has been compiled and tested in a separate test setup. It is currently a development source snapshot only.

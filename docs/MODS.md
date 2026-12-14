# Mods (RomFS overlay, LayeredFS style)

Put mods in `Internal storage/Persona 5 Royal/mods/<ModName>/romfs/...`, with the same paths as inside the game's RomFS
(the same layout as Switch LayeredFS: `atmosphere/contents/<titleid>/romfs/...`).

- A file there replaces the game's file with the same path; a new file is added.
- Folders starting with `.` or `_` are ignored: rename `MyMod` to `_MyMod` to turn a mod off.
- Several mods apply in alphabetical order; the last wins.
- Paths are case sensitive on Android: match the game's case exactly.
- Mods are scanned each time the game starts. The log (`adb logcat -s p5r:V`) shows `fs: mod active: <name>` and
  `fs: mod file <path>` for each file served from a mod.
- The game file is never modified.


## Atmosphere-style cheats

Put P5R cheat text files directly in `Internal storage/Persona 5 Royal/mods/cheats/`.
The runtime scans `.txt` files at game startup and applies direct 16-, 32-, and 64-bit writes
when both the Title ID and Build ID match Persona 5 Royal US 1.0.0.

The `Restore Code` section and FPS pointer-chain sections (30/60 FPS) are not applied.
FPS remains controlled by the Android port's existing `NX_FPS_CAP` / P5R frame-rate settings.
Unsupported Atmosphere instructions are logged and skipped. Cheat writes are applied once during
game initialization; restart the game after changing the files.

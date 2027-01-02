# Mods (RomFS overlay and Costume Framework)

Install mods under `Internal storage/Persona 5 Royal/mods/<ModName>/`. The launcher can import either a single `PATCH1.CPK` archive or a directory tree. Directory imports are copied into `<ModName>/romfs/`; if the selected folder contains a top-level `romfs/` directory, its contents are used as the RomFS root.

Supported layouts include:

- Multi-CPK: `romfs/CPK/PATCH1.CPK`.
- LayeredFS: `romfs/<game RomFS path>`.
- Costume Framework: `romfs/costumes/<Character>/...`, `romfs/characters/<Character>/<slot>/...`, and optional `romfs/bind/...`.
- Existing direct-root layouts containing `costumes/`, `characters/`, or `bind/` remain discoverable by the native scanner.

The first entry in `.load_order` has the highest priority. Loose-file overlays are searched from lowest to highest priority, so the first entry wins conflicts. CPK archives are bound highest-priority first. The launcher keeps one enabled/disabled state per mod; disabled mods are excluded from both loose-file and CPK mounting.

The Mod Manager labels recognized Costume Framework folders separately from Multi-CPK and generic LayeredFS mods. It also preserves the existing priority, enable/disable, selection, and delete controls. Import staging folders are hidden and removed after success or failure; installed content remains visible under the user-facing mods directory.

Costume Framework directory discovery and metadata resolution do not by themselves activate game-side costume selection, CRI loose-file binds, character SPD/BF/PAK consumers, ITEM.TBL virtual entries, or equipment/menu hooks. Those require verified native runtime interfaces and are not claimed as active until integrated.


The Mod Manager also provides per-character Costume Framework asset profile selectors. They persist in the existing `config.txt` as `P5R_COSTUME_ASSETS_<CHARACTER>=0..16` and are applied by the Android native runtime on the next game start.

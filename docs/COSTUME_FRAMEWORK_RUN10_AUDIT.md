# Costume Framework Android Port — Run #10 Audit

Date: 2027-01-02
Audit branch: `analysis`
Ghidra source: `Rahmann04/mewmew`, branch `costume-framework-analysis`, workflow run `53274846423`
Artifact: `p5r-run10-ghidra.zip` (9 files; 5,806,835 uncompressed bytes)

## Executive result

Run #10 materially improves the native asset-path audit. It confirms the GMD and GAP path builders and provides direct callers. It does **not** identify a verified equivalent of the PC Costume Framework's CRI loose-file `AddBind` callback, and it does not complete the equipment/menu/save pipeline mapping.

The current Android work is a discovery/registry foundation only. It is not yet a usable in-game Costume Framework. Do not enable speculative hooks or copy PC table offsets.

## Verified native findings

### 1. Model path construction

`FUN_7100e22b30` at `main+0xE22B30` (size 1104) is a path builder. Its switch cases generate model paths for characters, personas, enemies, weapons, field objects, items, cameras and other resources.

Relevant observed formats include:

- Player character model: `model/character/%04d/c%04d_%03d_%02d.GMD`
- Persona model: `model/character/persona/%04d/ps%04d.GMD`
- Enemy model: `model/character/enemy/%04d/em%04d.GMD`
- Weapon models: `model/weapon/wp%04d*.GMD` and `model/weapon/gun%04d*.GMD`

Direct callers in `costume-target-xrefs.tsv` include:

- `FUN_7100df2910`
- `FUN_7100df3b10`
- `FUN_7100ae0b50`
- `FUN_7100e0f160`
- `FUN_7100e0fa80`

The first two callers contain repeated resource lifecycle code and are important next targets. The builder itself only formats a path; it is not an outfit-selection hook.

### 2. Animation path construction

The following functions format GAP paths:

- `FUN_7100e05ed0` at `main+0xE05ED0`, size 252.
- `FUN_7100e05fd0` at `main+0xE05FD0`, size 252.
- `FUN_7100e060d0` at `main+0xE060D0`, size 236.

Observed categories include common animation, character battle/field/event animation, persona animation, enemy animation and item animation. Their direct callers overlap with the model resource callers, especially `FUN_7100df2910` and `FUN_7100df3b10`.

These are path builders, not proven animation replacement hooks. No EMT/GAP redirection has been implemented.

### 3. Resource wrapper candidates

`FUN_7100e23100` and `FUN_7100e23180` are each 128 bytes. Their exported decompilation shows both:

1. Allocate a 0x28-byte object using `thunk_FUN_7100fc6060`.
2. Call `FUN_7100e20150` with the input path and fields in the allocated object.
3. If that call reports failure, call `FUN_7100e21260`.
4. If the latter returns zero, call `FUN_71008a7990` or `FUN_71008a79c0`.

The two wrappers differ in their final fallback call. This is evidence of resource lookup/open construction, **not** evidence of PC-style bind registration. The helper implementations `e20150`, `e21260`, `08a7990`, and `08a79c0` still need decompilation and call-context analysis before their exact semantics can be named.

Additional resource lifecycle functions referenced by callers include `e23200`, `e23240`, `e23260`, `e23290`, and `e232d0`. Their contracts are not established by the current export.

### 4. Existing CPK binder

`FUN_71008a92e0` at `main+0x8A92E0` (size 236) starts a request through `thunk_FUN_71013017f0`, polls the returned work/status through `FUN_7101302a50`, handles a failure state through `FUN_7101302ed0`, and returns success/failure.

Its direct caller `FUN_71008a90a0` builds paths ending in `PATCH1.CPK`, then loads the base `ALL_USEU.CPK` (or the region-specific equivalent). This confirms that the existing Android hook is an archive-binding path. It is not the PC loose-file CRI bind registration API.

### 5. Table loader remains unresolved

`FUN_710089bf90` was previously identified as a table loader that references ITEM.TBL, UNIT.TBL, PLAYER.TBL, NAME.TBL and VISUAL.TBL. Run #10's exported target-xref list does not provide a decompilation for this function. The Switch ITEM.TBL layout, section boundaries and virtual outfit behavior therefore remain unverified.

## Android source audit

### Registry and ID mapping

- Character enum values are 1–10 and the per-set stride is 10.
- Built-in catalog contains 27 sets per character; mod capacity is 256 slots per character.
- First mod ID is `0x711E`; the current upper allocation range stays below `0x8000`.
- Built-in records, disabled-state rules and the special Akechi Dark Suit record are populated in the portable registry.
- New outfit model paths are stored separately as CRI-relative paths and Android host paths.

**Fixed during this audit:** `resolve_equipped()` previously accepted any active outfit ID, even if it belonged to another character. It now checks that the requested record's character matches the character being resolved. A regression assertion was added.

### Mod discovery and metadata

- Roots are consumed low-to-high priority, matching the LayeredFS documented ordering.
- Character folders are matched case-insensitively; GMD extension matching is case-insensitive.
- New outfits are found as top-level GMD files. Existing outfit candidates are found as subfolders and may carry `costume.gmd`, config, description, bind folder and known named assets.
- Symlink files/directories are rejected by the scanner's `symlink_status` checks.
- Config parsing supports only the flat scalar keys `name`, `is_default`, and `character_assets`. Invalid supported values mark the config invalid and prevent partial config application.
- Metadata application preserves lower-priority values when a higher-priority layer does not provide a replacement.

Caveats:
- A nested directory under a character folder is currently emitted as an existing-costume candidate even if it contains no `costume.gmd`. This permits metadata/assets-only overrides but can also produce unmatched candidates for unrelated directories.
- Named asset discovery is limited to the 13 hard-coded filenames. It is not a general PC File Emulation Framework port.
- The scanner records global `romfs/bind` and `romfs/costumes/bind` roots in `ModSource`, but the runtime currently only logs source-level bind presence. It does not enumerate/register files from either global root.
- Per-costume bind directories are stored as metadata paths, but their files are not registered with CRI.
- `description.msg` is only retained as a path; no message parser/lookup hook consumes it.
- `set_character_asset_profile()` has no game-side caller yet. Non-default character asset profiles cannot become active through current runtime integration.

### Runtime integration

- `game::after_init()` installs `set_mod_roots_callback`.
- `MountRom()` scans mod roots while holding the filesystem lock, copies the root list and callback, releases the lock, and only then invokes the callback. This avoids re-entering LayeredFS under its lock.
- The callback initializes the persistent registry.
- The runtime currently has no consumers of the registry in game logic: no ITEM.TBL extension, no outfit UI hooks, no equipment ID mapping, no save-load validation, no GMD/GAP redirection and no CRI loose-file binding.

### Build/test wiring

- CMake's game source glob includes the new `costume_framework_*.cpp` files.
- Standalone core and mod scanner tests are wired under `NX_TESTS AND NOT ANDROID`.
- The tests have been authored but were not compiled or executed as part of this audit.
- No Android APK build or in-game validation was performed.

## Severity-ranked remaining work

### Blocker — runtime cannot load an added costume

1. No Switch-verified ITEM.TBL virtual outfit section or alternative menu registration.
2. No equipment/save-load hook to map the game's selected item ID to the registry.
3. No model GMD request redirection to `model_bind_path`.
4. No CRI loose-file binding mechanism. Existing CPK hook is not a substitute.
5. No character/weapon/AOA/cutin/portrait/description asset hook family.
6. No GAP/EMT animation replacement integration.

### High — incomplete source/metadata integration

1. Global bind roots are discovered but unused.
2. Per-costume bind roots are stored but unused.
3. Character asset profile is never populated from game state.
4. Existing replacement candidates can be emitted without a model or recognized metadata.
5. Known asset list is only a partial subset of the PC framework's file-emulation behavior.

### Verification — evidence still missing

1. Compile and execute `costume_framework_core_test` and `costume_framework_mods_test`.
2. Build Android arm64 with the manual workflow only.
3. Verify target Build ID before any native hook is activated.
4. Test mod priority, duplicate names, disabled mods, malformed config, missing files, and save/load.
5. Test one small sample outfit in-game and verify model, animation, weapon and portrait behavior.

## Recommended next Ghidra pass

A focused Run #11 should export full decompilation and xrefs for:

- `FUN_7100e20150`
- `FUN_7100e21260`
- `FUN_71008a7990`
- `FUN_71008a79c0`
- `FUN_7100e230d0`
- `FUN_7100e23200`
- `FUN_7100e23240`
- `FUN_7100e23260`
- `FUN_7100e23290`
- `FUN_7100e232d0`
- `FUN_710089bf90`
- `FUN_7100df2910` and `FUN_7100df3b10` with relevant callees and callers.

For each target, export callers, callees, strings, call-site addresses, and decompilation. Prioritize proving whether the resource wrappers consume a CRI virtual path, a native file handle, a CPK entry, or a cache object. Do not assume a helper name or return value from its address alone.

## Final assessment

**Status: foundation only; not game-functional.** Run #10 identifies model/animation path construction and narrows the resource lookup area. The remaining blocker is no longer just finding the path builders: it is proving and integrating the native resource lookup/bind layer, plus the outfit table/equipment consumers. The audit fix to cross-character equipped-ID validation is committed to this analysis branch, but all tests remain unrun.

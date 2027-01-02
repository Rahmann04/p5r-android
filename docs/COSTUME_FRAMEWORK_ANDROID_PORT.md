# P5R Costume Framework — Android Native Port Audit

Status: architecture audit / implementation plan. This document is intentionally separate from upstream game files so future upstream merges do not overwrite the port.

## Scope

Port the behavior of T-PoseRatkechi/P5R.CostumeFramework into the native C++ P5R Android fork. Preserve the PC framework's costume registration and runtime behavior where possible. Replace only platform-specific integration: Reloaded-II, Windows/.NET hosting, x64 ABI/assembly hooks, and PC-specific filesystem APIs.

BGME, costume music scripts, and battle-theme integration are explicitly out of scope for this port. Costume assets that are required for outfit rendering remain in scope.

Target game: Persona 5 Royal Switch 1.0.0, Build ID `708BCACA873EA32B`.

## Existing Android integration points

- `games/p5r/game.cpp`: `game::after_init()` resolves the loaded main module with `module_at(find_symbol("nnMain"))`, obtains the main base, and already installs native hooks using `hook_function()`.
- `runtime/include/nx/runtime.h`: exposes `LoadedModule`, `module_at()`, `find_symbol()`, `hook_function()`, `add_virtual_file()`, and `read_game_file()`.
- `runtime/src/hle_fs.cpp`: owns the Android data root and mod scanner. It implements LayeredFS roots, `.load_order`, `.disabled`, case-insensitive path lookup, and CRI-facing Multi-CPK binds. Its private path helpers are not directly callable from game code.
- Root-level `games/p5r/*.cpp` files are included by the existing CMake glob. New implementation files should use a dedicated prefix and remain separate from `game.cpp` and upstream game logic.

The current `build-p5r-android.yml` workflow is manual-only (`workflow_dispatch`). The separate `build-apk.yml` has push triggers for `main` and `test`, not `development`. Commits in this work must target `development` and must not dispatch a build.

## PC framework inventory and behavior

### Core data and registration

- `Models/Character.cs`, `CostumeSet.cs`, `EquipSlot.cs`, and `WeaponType.cs`: character, costume-set, equipment-slot, and weapon-type identifiers.
- `Costumes/Costume.cs`: per-costume state: character, item ID, enabled state, name/config, GMD path, description, and optional character/weapon asset binds.
- `Costumes/GameCostumes.cs`: creates the built-in outfit catalog and virtual slots. It includes Akechi Dark Suit at item ID `0x700D`; regular entries begin at `0x7010`, with 10 character entries per set. The PC source declares 27 game sets and 256 mod sets.
- `Costumes/CostumeFactory.cs`: allocates a free per-character mod slot; creates costumes from top-level GMD files; applies optional per-costume config, description, GMD, bind assets, GUI/cutin, and weapon assets. It can also attach replacement GMDs to existing game costume folders.
- `Costumes/CostumeRegistry.cs`: owns the list, active-state checks, default/first/game-default fallback, mod directory discovery, bind registration, and scan of each character folder.
- `Costumes/CostumeRegistryUtils.cs`: optional existing in-game model registrations (Akechi, Sumire, Ann, Haru).
- `Characters/CharacterAssetsSettings.cs` and `CharacterAssetsLoader.cs`: optional per-character asset-set selection and loading of CRI binds plus File Emulator SPD/BF/PAK directories. The Android port must not assume those PC emulator APIs exist; only port an asset type when the corresponding Switch runtime path is identified.

### Runtime hooks

- `Hooks/VirtualOutfitsHook.cs`: PC hook for ITEM.TBL virtual section handling and the custom outfit section in memory.
- `Hooks/EquippedItemHook.cs`: hooks outfit/equipment ID calculation and SetEquippedItem behavior; refreshes/repairs equipped outfit IDs, including after save load.
- `Hooks/CostumeGmdHook.cs`: redirects costume and weapon GMD loads based on the currently equipped costume.
- `Hooks/CharacterAssetsHook.cs`: redirects GUI portrait, cut-in, Futaba skill, and Futaba goodbye asset paths.
- `Hooks/GoodbyeHook.cs`: redirects character AOA goodbye BCD paths.
- `Hooks/EmtGapHook.cs`: fixes Morgana's EMT/GAP model ID for mod outfits.
- `Hooks/ItemNameHook.cs`: returns configured or registered costume names, with a safe fallback for invalid virtual IDs.
- `Hooks/ItemCountHook.cs`: reports active virtual outfits as owned and suppresses invalid/unregistered virtual slots.
- `Hooks/OutfitDescriptionHook.cs` and `Costumes/CostumeDescriptions.cs`: build and substitute the outfit-description BMD. The PC implementation uses AtlusScriptLibrary's message compiler; this is a platform-independent behavior but needs a native-compatible message compiler or a verified prebuilt message format.
- `Hooks/PartyHook.cs` and `FieldChangeHook.cs`: notify party/field transitions. Their current use is primarily costume music refresh/randomization; do not port those music-only effects in this scope.
- `Costumes/CostumeMusicService.cs`: BGME and battle-theme integration; excluded from this port.

### PC-only dependencies to replace

- Reloaded-II mod loader and dependency metadata: replace with the existing Android mod scanner and a documented folder convention.
- `ICriFsRedirectorApi.AddBind`: replace with a native CRI path-bind registry integrated with the existing CRI hook / Multi-CPK path. Do not create a second filesystem or bypass mod priority.
- Reloaded.Hooks, X64 asm hooks, Microsoft x64 calling convention, x64 register names, and PC signature scans: replace with ARM64-specific hook sites and ABI handling only after the Switch target function and register contract are verified.
- Windows/.NET APIs, managed memory allocation, YamlDotNet, and AtlusScriptLibrary: use native C++/Android filesystem and memory facilities, plus a small validated config parser and a verified message format/compiler path.
- PC-only File Emulator APIs (SPD/BF/PAK): replace only if a matching Switch/Android loading mechanism is proven. Do not silently treat them as CRI file binds.

## Virtual outfit and ITEM.TBL rules from the PC source

- Item IDs occupy the `0x7000..0x7FFF` range.
- The PC virtual section has 16 reserved entries before the regular character outfit records.
- Each outfit set has 10 entries in character order: Joker, Ryuji, Morgana, Ann, Yusuke, Makoto, Haru, Futaba, Akechi, Sumire.
- The PC constants are `GAME_OUTFIT_SETS = 27`, `MOD_OUTFIT_SETS = 256`, and `NUM_OUTFITS = (27 + 256) * 10 + 16`.
- The PC `ItemTbl.WriteItemTbl` copies the original prefix through `0x1CE94`, changes the outfit section size at `0x1AAD0`, appends 10 32-byte entries per added set, aligns, then copies the remainder.
- These values are reference behavior, not yet proof that Switch's runtime accepts the PC's full table rewrite. The port must validate Switch section boundaries, endian representation, alignment, and loader bounds before enabling table expansion.
- Do not modify UNIT.TBL unless an identified native costume path requires it. Its involvement in outfit registration has not been established.

## Android mod folder contract

Use the existing mod root and mod priority. A framework-enabled mod may contain:

```text
mods/
  Example Costume Pack/
    romfs/
      costumes/
        Joker/
          Neon Suit.gmd
          School Uniform/
            costume.gmd
            config.yaml
            description.msg
            bind/
              MODEL/...
        Ann/
          Red Dress.gmd
```

Rules:
- Mod enabled/disabled state and priority come from the existing `.disabled` and `.load_order` mechanisms.
- Keep the PC folder conventions: character directory names are exact English character names; top-level `*.gmd` files create new outfit slots; subfolders with `costume.gmd` target an existing costume entry by its canonical game costume name.
- `config.yaml` supports the original semantic fields `name`, `is_default`, and `character_assets`. Invalid config must not crash game startup.
- `description.msg` is optional.
- `bind/` files are relative to the bind root and must be registered with deterministic conflict precedence.
- Asset paths must be normalized and validated; reject absolute paths, parent traversal, symlink escapes, and duplicate virtual item IDs.
- A mod with no `costumes/` directory remains a normal LayeredFS mod and must not be treated as a framework mod.

## Runtime flow required for a usable additional outfit

1. After the mod scan is complete and before the game first consumes outfit tables, initialize the costume subsystem once.
2. Enumerate enabled mod roots in the same effective priority order used by LayeredFS.
3. Register global costume binds and scan each character folder.
4. Build the game costume catalog, preserving all built-in names/disabled states and the special Akechi entry.
5. Allocate one free mod slot per character per new top-level GMD. Attach optional folder-based replacements to existing entries.
6. Build a stable mapping from virtual item ID to costume record, model path, optional weapon/character assets, and description.
7. Extend or virtualize ITEM.TBL using a Switch-verified layout. The game must see valid entries for all added IDs.
8. Install ARM64 hooks for every proven consumer: item list/count/name/description, equipped item ID, GMD path, weapon GMD path, character assets, AOA goodbye, and Morgana EMT/GAP behavior where applicable.
9. On selection, resolve the equipped item ID to the registry record and redirect the model/assets.
10. On save load or party/field refresh, validate equipped IDs. If a mod was disabled or a slot is unavailable, use the framework's default-costume, first-active-costume, then game-default fallback.
11. Keep bind strings and registry storage alive for the full lifetime of hooks. Avoid temporary pointers to strings or paths.

## Ghidra findings and unresolved native mappings

Run #9 is not a complete analysis: its status/log reports the main NSO analysis timed out at 600 seconds. It indexed 31,183 functions and exported 447 candidate decompilations, but this does not establish that the costume hook equivalents were found.

Previously identified path/table candidates:
- `main+0xE05FD0`, `main+0xE05ED0`, `main+0xE060D0`: path construction candidates.
- `main+0xE22B30`: model path builder candidate.
- `main+0x89BF90`: battle table loader candidate, including ITEM.TBL, UNIT.TBL, PLAYER.TBL, NAME.TBL, VISUAL.TBL.

These are not yet proven costume hooks. The next Ghidra pass must force decompilation and xrefs for these addresses and their callers/callees, then identify functions from behavior and data flow. Do not transplant PC signatures or assume similarly named Switch functions are equivalent.

Required proof before enabling runtime hooks:
- exact Switch function address and call-site(s);
- ARM64 argument/result register mapping and stack contract;
- overwritten instruction span and safe trampoline behavior;
- function lifecycle (constructor/load/field transition/save load);
- relevant object/table layout and bounds;
- compatibility with P5R 1.0.0 Build ID.

## Implementation plan and commit boundaries

1. **Audit and portable core:** document PC behavior and add isolated native types, ID/slot mapping, config parsing, and registry tests. No game hooks or table mutation.
2. **Filesystem bridge:** add an isolated native bind-registration API that consumes existing mod roots and preserves priority/disabled semantics. Do not alter the existing LayeredFS resolver's behavior.
3. **ITEM.TBL/virtual section:** implement parser/serializer with bounds-checked unit tests, only after Switch layout verification.
4. **ARM64 hook layer:** add one separate source file per hook family, with addresses/signatures gated by exact Build ID and no activation until each mapping is proven.
5. **Asset routing and equipment:** connect GMD, weapon, character assets, names/count/descriptions, equip validation, and save-load fallback.
6. **Integration and verification:** manual Android build, static checks, in-game test with a small sample outfit mod, save/load test, mod priority/disable test, and regression test for ordinary LayeredFS/CPK mods.

Every new source file should use a `costume_framework_` prefix under `games/p5r/` (or a dedicated subdirectory explicitly added to CMake). Avoid edits to `game.cpp` except a minimal initialization call and avoid edits to `hle_fs.cpp` except a minimal exported bridge if necessary. This keeps the port isolated and upstream-friendly.

## Current verification status

- Source inventory and core PC behavior: audited.
- Android runtime and mod filesystem integration points: inspected.
- Manual-only P5R build workflow: verified.
- Native Switch hook map: incomplete.
- Switch ITEM.TBL compatibility: incomplete.
- Native implementation and build: not yet performed.
- In-game outfit selection/save-load: not yet tested.

Do not describe the framework as working until the final in-game test proves an added outfit can be selected, loaded, and retained through save/load.


## Additional audit: CRI loose-file binding

The PC framework's `ICriFsRedirectorApiExtensions.AddBind` is not a direct file-open redirect. It registers an `AddBindCallback` that adds a case-insensitive relative path mapping under the CRI bind prefix `R2\\`. The callback supplies a host file path, modification timestamp, and mod ID. The CRI redirector later builds a file list and binds those files to the game's CRI binder at maximum priority before the game's CPK is bound.

Consequences for Android:

- Existing P5R Android `cpk_bind_hook` at `main+0x8A92E0` handles additional PATCH1.CPK archives only. It is not equivalent to PC's loose-file `BindFiles` registration.
- Existing HLE LayeredFS `mod_file()` resolves guest filesystem paths; it does not itself add loose files to CRI's internal binder namespace.
- The costume model redirect path must resolve to the exact CRI namespace path (PC's `R2\\<relative bind path>`). The native port needs a persistent path-to-host-file registry and an ARM64-compatible CRI bind-files path, or a verified equivalent route.
- Bind precedence must match PC: costume binds are installed before the original CPK and use higher priority, while conflicts among mod-provided binds must be deterministic and consistent with Android `.load_order`.
- The native binder must handle CRI's bind work buffer, bind ID/status lifecycle, file-count capacity, and path encoding. Merely intercepting CPK binding or adding files to LayeredFS is insufficient.
- The original PC framework also relies on File Emulation Framework for SPD/BF/PAK character asset sets. These APIs are separate from CRI binds and must be evaluated individually; they must not be silently mapped to the loose-file registry.

## Additional Run #9 observations

The candidate decompilation output shows:
- `FUN_7100e22b30` builds GMD paths including `model/character/%04d/c%04d_%03d_%02d.GMD`. Its direct callers found in the candidate export include `FUN_7100df3b10` and `FUN_7100df2910`.
- `FUN_7100e05fd0` and `FUN_7100e05ed0` build battle/field/event/persona GAP paths. Their candidate-export callers also include `FUN_7100df3b10` and `FUN_7100df2910`.
- `FUN_710089bf90` is a table-loading function that requests ITEM.TBL, UNIT.TBL, PLAYER.TBL, NAME.TBL, VISUAL.TBL, and other battle tables.
- These findings identify asset path construction and table loading, not the full outfit equipment/menu/save pipeline. They are not sufficient to activate a costume hook.

The Ghidra export script on the `mewmew/costume-framework-analysis` branch was extended to force-decompile these target functions and export their direct callers to `costume-target-xrefs.tsv` and `costume-target-functions.txt`. This new export has not yet been run; Run #9 remains incomplete due to the 600-second analysis timeout.

## Stage 1 implementation committed

The P5R Android `development` branch now contains:
- `games/p5r/costume_framework_core.h`
- `games/p5r/costume_framework_core.cpp`
- `tests/costume_framework_core_test.cpp`
- A CMake test target guarded by the existing `NX_TESTS AND NOT ANDROID` condition.

The isolated core mirrors the PC character enum values (1..10), item-ID layout, 27 game sets, 256 mod sets, per-character slot allocation, active costume checks, character-asset profile matching, and invalid-equipped-ID fallback. It does not yet scan folders, register CRI binds, mutate ITEM.TBL, or install game hooks. The unit test source is committed but has not been compiled or executed in this environment.

## Updated verification status

- PC framework source inventory, registry/factory, hook families, and CRI bind callback semantics: audited.
- Android mod scanner and Multi-CPK path: inspected.
- Isolated native registry core and unit-test source: committed.
- Unit tests: not executed.
- CRI loose-file BindFiles ARM64 equivalent: unresolved.
- Native outfit menu/equipment/save-load function mapping: unresolved.
- Switch ITEM.TBL expansion and virtual section loader: unresolved.
- Android build and in-game outfit test: not performed.


## Stage 2 implementation committed: built-in costume catalog

The native registry now mirrors the PC framework's 27 built-in costume sets for all 10 characters, including:
- the exact character enum values 1..10 and item-ID ordering;
- per-character default costume names;
- special Catherine, Butler Suit, Yumizuki, Morgana, and Akechi names;
- the original disabled-state rules for Morgana, Akechi, Futaba, Sumire, Loungewear, Yumizuki High, and Moonlight Outfit;
- the special Akechi Dark Suit record at `0x700D`.

The core still deliberately does not allocate the 256 mod slots as records at startup. It allocates the first free slot per character when a real GMD is registered, matching the PC factory's `GetAvailableModCostume` behavior.

The unit-test source now checks representative built-in names/disabled states and the mod slot boundary. It remains unexecuted until a build/test environment is available.

## Ghidra target list update

The targeted export now also includes:
- `main+0x8A92E0`: the CRI CPK binder already hooked by P5R Android;
- `main+0xFC5190`: the function used by the table loader to open table files;
- `main+0xE23100` and `main+0xE23180`: downstream asset/file lookup candidates.

These are added to the forced decompilation and direct-caller export. The workflow remains manual-only; no analysis run has yet been started from these script changes.


## Stage 3 implementation committed: isolated mod discovery

Added `costume_framework_mods.h/.cpp` and a separate discovery test target. The scanner consumes an ordered list of existing LayeredFS roots, with low priority first, and recognizes:

- the ten original English character folder names (case-insensitive);
- top-level `.gmd` files as new outfit candidates;
- subfolders containing `costume.gmd` as existing-outfit replacement candidates;
- optional per-folder `bind/` directories for replacement candidates;
- regular files/directories only; symlink entries are rejected.

The scanner is intentionally discovery-only. It does not modify the registry, parse `config.yaml`, bind CRI files, rewrite ITEM.TBL, or install hooks. Existing-outfit candidate matching still needs the original PC canonical-name rules before it can update a built-in record. Root order is preserved exactly so the later registration stage can allocate slots in the same effective priority order as LayeredFS.

The current `hle_fs.cpp` keeps `g_mod_roots` private inside its anonymous namespace and invokes `scan_mods()` while holding `g_fs` during `MountRom`. Do not call back into HLE filesystem operations while that lock is held. The next integration step should expose a one-way snapshot of the already-scanned roots after the lock is released, or use a callback that only copies root paths and does not perform filesystem I/O under `g_fs`.

## Updated implementation status

- Stage 1-2 native registry/catalog: committed; tests authored but not executed.
- Stage 3 mod folder discovery: committed; tests authored but not executed.
- Scanner-to-registry factory/config mapping: not yet implemented.
- CRI loose-file binding and ARM64 BindFiles equivalent: unresolved; no runtime binds installed.
- Switch ITEM.TBL virtual section: not implemented pending Switch layout proof.
- Outfit equipment/menu/save-load and asset hooks: not implemented pending Ghidra mapping and ARM64 ABI proof.
- No build or workflow was triggered by these commits.


## Stage 4 implementation committed: runtime registry and metadata parity

The development branch exposes the persistent runtime registry through runtime_registry(). The runtime header now includes the core registry declaration directly, fixing a standalone-header type declaration issue.

A correctness pass aligned the native registry with the PC factory:
- Morgana's set-10 built-in name is the specific Trish Costume v1, not the generic St. Hermelin High.
- Existing costume configuration is replaced only when a valid config.yaml exists. Missing or invalid config no longer erases a configuration previously supplied by a lower-priority mod.
- Config parsing stages values and applies them only after the supported config parses successfully.
- Regression assertions cover the Morgana name and config overlay preservation.

These changes improve metadata correctness but do not make loose-file CRI binds or outfit hooks functional.

## Latest progress snapshot

- Native registry/catalog: implemented; unit tests authored, not executed.
- Mod source discovery and metadata parser: implemented; unit tests authored, not executed.
- Runtime registry access and config overlay semantics: implemented; tests extended, not executed.
- CRI loose-file binding: not implemented. The PC AddBind callback maps files under R2\\<relative path>; Android's current main+0x8A92E0 hook only appends CPK archives. These are distinct paths.
- ITEM.TBL virtual section and menu/equipment/save-load hooks: not implemented pending verified Switch layout and ARM64 function/ABI mapping.
- Android build and in-game verification: not performed.


## Stage 5 implementation committed: separate CRI virtual paths from host paths

The native costume record now keeps the CRI-relative bind path separate from the Android filesystem path. This follows the PC factory, which registers a host file under an R2-relative path and later redirects game asset requests to that virtual path.

- New outfit GMD paths are computed relative to the mod's costumes root (for example, Joker/Neon Suit.gmd).
- The host path is retained independently as model_file_path for the eventual native binder.
- Existing outfit replacements use the same relative-path rule.
- Relative paths escaping the costumes root are rejected during runtime registration.

This fixes a foundational mismatch in the earlier registry implementation. It still does not bind the loose file into CRI; the Android CRI BindFiles equivalent remains the next major integration task.


## Stage 6 implementation committed: global bind-root discovery

The scanner now distinguishes both fork-style global bind roots (romfs/bind) and the original PC framework's global costume bind root (romfs/costumes/bind). Per-costume bind folders remain attached to their costume entries and are not conflated with either global root.

This is discovery only. It does not register files with CRI, and no claim of loose-file binding support is made.

## Ghidra Run #9 and next analysis pass

Run #9 completed its GitHub Actions job successfully, but Ghidra logged an analysis timeout at 600 seconds. It exported 31,183 functions and 447 string-xref candidate decompilations. The artifact did not contain the newer costume-target-xrefs.tsv / costume-target-functions.txt exports because the targeted-export script was updated after Run #9.

The current analysis branch contains the targeted export script, with seed addresses for the model/GAP path builders, table loader, existing CPK binder, and downstream file lookup candidates. Run #10 must be dispatched on the costume-framework-analysis branch to produce those direct-caller decompilations. No dispatch capability is available in this session, so that analysis run has not been started.

## Current implementation state after Stage 6

- Runtime registry and mod metadata application: implemented.
- Built-in catalog and per-character mod slot allocation: implemented.
- Existing costume replacement discovery: implemented.
- New costume GMD host path and CRI-relative path are stored separately: implemented.
- Both global bind-root conventions are detected; per-costume bind roots are retained: implemented.
- CRI loose-file binder and actual BindFiles registration: not implemented.
- Switch ITEM.TBL virtual section: not implemented pending target layout verification.
- ARM64 equipment, GMD, item name/count, description, character-asset and save-load hooks: not implemented pending target decompilation and ABI proof.
- Native tests/build: not executed. The local container cannot resolve GitHub to clone the repository, and no P5R build workflow was dispatched.
- Latest P5R development commit at this update: fcde008d7ddf4bd5c05cc7e75c3fd968d380e7e1.


## Stage 3 implementation: per-costume bind manifest

The Android scanner now recursively enumerates files under each costume's `bind/` directory, matching the PC `CostumeFactory.AddCostumeCharAssets` behavior. Each file is recorded using its path relative to that bind root, while its Android host path is retained separately. The manifest is carried into the persistent native costume registry so a later CRI integration layer can consume it without rescanning mod folders.

This stage does **not** register files with the game's CRI binder. The Android fork still needs a proven native BindFiles-equivalent path before these manifests can affect in-game asset loading. Root-level `romfs/bind` and `romfs/costumes/bind` are still only detected at source level and are not treated as costume-specific binds.

Verification added:
- scanner test checks nested bind file discovery and the relative virtual path;
- registry test checks that the bind manifest survives metadata application.

These test sources have not yet been compiled or executed. No APK build or Ghidra run was started.


## Native fork audit update — 2027-01-02

The scanner-to-registry handoff was corrected in the native fork:

- Per-costume `bind/` files are now copied from the discovery manifest into each persistent `CostumeRecord::bind_assets` map. The map keys are CRI-relative paths and values are Android host paths.
- Both supported global bind roots (`romfs/bind` and `romfs/costumes/bind`) are recursively enumerated and retained in the registry-wide global bind map.
- Root processing follows LayeredFS low-to-high order; later roots overwrite matching virtual paths, preserving higher-priority mod precedence.
- Tests were extended for per-costume and global bind manifest retention.
- The registry remains metadata only. These changes do not install files into the game's CRI binder and must not be described as functional in-game loose-file binding.

The PC framework's dependency filter (`ModDependencies.Contains("P5R.CostumeFramework")`) has no direct equivalent in the current Android mod-root API. Do not infer framework ownership solely from a folder name in a way that changes ordinary LayeredFS behavior. A native opt-in marker/metadata contract must be defined and integrated with the fork's mod manager before claiming dependency parity.

Remaining native blockers:
- CRI loose-file binder registration and lifetime/priority semantics.
- Native character asset emulation for SPD/BF/PAK payloads.
- ITEM.TBL virtual outfit section and menu consumers.
- Equipment/save-load hooks.
- GMD, weapon, GUI, cut-in, AOA/Futaba and animation hooks.
- Music and battle-theme service.

No PC x64 signatures or PC hook implementations are to be copied into Android. Native hooks require verified P5R 1.0.0 ARM64 addresses, ABI/register contracts, and object layouts. Until those are established, the native port must keep the affected integration points isolated and inactive.

Verification status for this update: source-level changes committed; unit tests and Android build have not been executed. No workflow was dispatched.


## Native bind-path validation hardening (2027-01-02)

The native scanner now validates every discovered per-costume and global bind destination as a relative CRI virtual path component-by-component. Rooted paths, empty/dot components, parent traversal components, backslashes, and colon-bearing components are rejected before insertion into the registry. This is stricter than checking only a leading `../`, which could miss embedded traversal such as `MODEL/../../outside.bin`.

This is a defensive discovery-layer change only. It does not claim to implement PC `ICriFsRedirectorApi.AddBind`: the Android runtime still has no verified CRI loose-file consumer for these registry entries. The PC framework's x64 hooks and its ITEM.TBL file-rewrite routine must not be copied directly into the ARM64 runtime. The PC `ItemTbl.WriteItemTbl` routine also relies on fixed file offsets and an assumed original section size; a native implementation needs the actual loaded ITEM.TBL section layout and bounds verified against the target game build before changing data.


## Native virtual outfit table model (2027-01-02)

Added a native C++ data model and pure builder for the PC framework's `VirtualOutfitsSection`: 16 reserved entries, 27 built-in sets of 10 characters, and 256 mod sets of 10 characters (2,846 entries total). The 32-byte entry layout, character equip flags, reserved Akechi slot, and per-entry constants follow the upstream structure. The section byte-size value is emitted in big-endian form, matching the upstream section header.

The builder is currently isolated and unit-tested; it is **not yet installed into the live ITEM.TBL**. Upstream `ItemTbl.WriteItemTbl` modifies a file using fixed offsets and an assumed base section length. That operation is not safe to transplant without validating the exact loaded table layout and the native game's data ownership. The next integration step is to locate the Android/ARM64 table-consumption point and safely patch or expose this section there.


## Registry bind resolution using the existing native mod model (2027-01-02)

The registry now exposes a single lookup for a CRI-relative bind destination. It first checks the selected costume's own bind manifest, then falls back to the global bind manifest. This uses the existing mod-root scan and registry rather than introducing a second mod discovery or staging system. The lookup is deterministic and returns the host file path for the future native resource-request adapter.

This is still a registry-level resolver, not a CRI hook. No file redirection is activated in the game until a verified native resource request path can call it. Existing LayeredFS and `add_virtual_file` are not assumed to be equivalent to CRI's `ICriFsRedirectorApi.AddBind`; they serve the guest filesystem and do not prove interception of CRI's internal binder.


## Native model mapping contract — 2027-01-02

The registry now exposes `resolve_model(item_id)`, returning the pair already retained for a costume: the CRI-relative virtual GMD path and its Android host-file path. It returns no mapping for built-in outfits or records that do not have both paths. This keeps the two path domains explicit for a future verified resource-request adapter and prevents callers from accidentally treating an Android filesystem path as a CRI path.

This API is not itself a CRI bind, GMD hook, or equipment hook. The PC framework's `CostumeFactory.AddGmdFile` passes this pair to `ICriFsRedirectorApi.AddBind`; the Android fork still needs a proven ARM64 resource interception point and binder lifetime/priority behavior before this mapping can affect game loads. The API and unit assertions have been added, but tests have not been compiled or executed.


## Native registry hardening — 2027-01-02

The Android-side registry now publishes complete immutable snapshots. A rescan builds a separate registry and atomically publishes it only after discovery and metadata application finish. Readers can retain a `shared_ptr<const Registry>` snapshot across reloads; the previous registry remains alive until its last reader releases it. This removes the earlier reset-in-place race and prevents readers from observing a partially rebuilt registry.

CRI-relative bind keys are canonicalized case-insensitively at registry insertion and lookup. Both slash styles are accepted as separators, while rooted paths, empty components, dot components, parent traversal, colons, and control characters are rejected. Costume-local mappings still take precedence over global mappings, and later/higher-priority mod roots still overwrite earlier global mappings.

Costume replacement discovery now requires a real supported payload (model, config, description, named framework asset, or a real file beneath `bind/`). Empty placeholder directories and empty nested bind directories no longer become false costume replacements or consume outfit slots.

Regression coverage added:
- empty costume and bind-only directory rejection;
- case-insensitive CRI bind lookup and slash normalization;
- traversal rejection;
- immutable runtime snapshot lifetime across a rescan.

The new runtime snapshot test is registered in CMake. These tests have **not yet been compiled or executed** in this session. No Android workflow was dispatched.

## Remaining integration blockers

The native scanner and registry are still not an in-game Costume Framework implementation. The following must not be represented as complete:

- No ARM64 CRI loose-file BindFiles adapter consumes the model and bind manifests. The existing `main+0x8A92E0` hook appends CPK archives only.
- The virtual outfit table builder is not connected to the live ITEM.TBL loader.
- Equipment, save/load, menu item names/counts/descriptions, GAP/EMT and GMD path hooks are not connected to verified ARM64 call contracts.
- PC character asset emulation for SPD/BF/PAK has no Android-native equivalent wired in.
- GUI, cut-in, AOA/Futaba animation, music and battle-theme consumers are not connected.
- The Android Mod Manager has not yet exposed the PC framework's per-character asset-profile settings or opt-in framework dependency metadata.

These are not safe to activate by reusing PC x64 hooks or by guessing Switch offsets/ABIs. Existing source and the already committed analysis are insufficient to prove those contracts. The current changes deliberately harden the native foundation without enabling unverified hooks.


## Native named-asset and description lookup contract — 2027-01-02

The native registry now exposes read-only lookup functions for optional named assets collected from each PC-style costume folder and for its `description.msg` path. Asset lookup is case-insensitive. Missing records or missing payloads return no result rather than a fabricated path.

This makes registry metadata consumable by future verified ARM64 asset adapters. It does not redirect GUI, cut-in, weapon, BCD, or description requests in-game; those hooks and their native ABI contracts remain separate integration work.


## Named-asset key canonicalization — 2027-01-02

Named asset keys are now normalized to lowercase when metadata enters the registry, not only when queried. This makes the documented case-insensitive lookup contract hold for all registry callers, including callers that supply mixed-case keys. Duplicate keys differing only by case resolve deterministically using the same later-entry-wins rule as metadata overlays.


## Runtime resolver facade — 2027-01-02

The costume runtime now exposes a read-only facade for equipment fallback, model mapping, named assets, descriptions, and CRI bind assets. Each operation retains one immutable registry snapshot for the duration of the lookup. Future verified game hooks can use this facade without managing snapshot lifetime or retaining pointers into a registry that may be replaced during a mod rescan.

The facade is an integration boundary only. It does not install game hooks or redirect game resource loads; ARM64 consumers remain disabled until their function and ABI contracts are established.


## Per-character asset profile state — 2027-01-02

The runtime exposes a validated profile-selection API for each character (default profile 0, framework slots 1–16). Profile changes publish a new immutable registry snapshot, and selected values are reapplied when mod roots are rescanned. The runtime test now covers profile matching, invalid profile rejection, and persistence across a rescan. This completes native profile state management only; it does not add a Mod Manager control or connect profiles to game asset hooks.


## Character asset directory discovery and native resolver — 2027-01-02

The native scanner now recognizes the PC framework's per-mod `characters/<Character>/<numeric slot>/` layout for all ten supported characters and slots 0–16. It retains each payload using a relative virtual path and its separate Android host path, including files beneath `femulator/spd`, `femulator/bf`, and `femulator/pak`. Empty slots, unknown character folders, invalid slot names, symlinks, and unsafe relative paths are not registered.

The immutable costume registry stores these per-character/per-slot manifests and exposes a case-insensitive, traversal-safe resolver. Higher-priority mod roots overlay lower-priority roots in scan order. This is metadata/resolver work only: it does not emulate SPD/BF/PAK behavior, call CRI AddBind, or redirect live game asset requests. Those consumers remain inactive pending verified native interfaces.


## Mod Manager profile controls and persistent selection

The launcher Mod Manager exposes a per-character asset profile selector for Joker, Ryuji, Morgana, Ann, Yusuke, Makoto, Haru, Futaba, Akechi, and Sumire. Each selector stores `P5R_COSTUME_ASSETS_<CHARACTER>=0..16` in the existing user-visible `config.txt`. Android runtime initialization reads these settings when mod roots are mounted, applies them to the immutable registry, and preserves the selected profile across process restarts and rescans. Profile 0 is the default; 1–16 select the corresponding framework asset slot. This controls registry profile matching and resolver selection; it does not itself install missing game-side asset hooks.


## Global bind resolver facade (2027-01-02)

The runtime facade now exposes `resolve_global_bind_asset(virtual_path)` in addition to the per-costume `resolve_bind_asset(costume_id, virtual_path)` lookup. The per-costume lookup keeps local-first/global-fallback behavior; the global-only lookup exposes the final high-priority mapping without requiring callers to reach into registry internals. Both resolve against one retained immutable registry snapshot. Host-side runtime tests cover case-insensitive lookup, local-over-global precedence, global fallback, high-priority root replacement, and rejection of traversal paths.

At this point it was a resolver API only; the HLE RomFS bridge described below now consumes the global bind mapping for requests that pass through `nn::fs`. It still does not prove integration with CRI resource wrappers.


## HLE RomFS loose-file replacement bridge

The Android runtime now exposes a P5R-agnostic `ModFileResolver` callback for read-only paths relative to the game RomFS. The HLE `nn::fs::OpenFile` path consults this callback before generic LayeredFS roots and opens the returned host file directly. A miss or failed host open falls through to the existing file lookup unchanged.

P5R registers this callback against `resolve_global_bind_asset`, so global Costume Framework `bind/` entries can replace matching RomFS virtual paths when the game's resource request is serviced through the HLE `nn::fs` implementation. This is a real integration point for global loose-file binds, but it does **not** establish that CRI resource wrappers `main+0x8A7990` / `main+0x8A79C0` route through HLE `nn::fs`. The callback is not proof of a CRI `AddBind` equivalent.

Costume-local bind assets remain unresolved until the game’s active equipped costume can be obtained through a verified ARM64 contract. Model replacement, ITEM.TBL, equipment/save-load, and generated GUI/cut-in/BCD/music consumers remain separate blockers. Do not infer that these are activated by the global bind bridge.


The mod-root callback registration also immediately publishes the currently scanned roots after releasing the HLE filesystem lock. This handles both startup orders: registration before the first RomFS scan and registration after roots have already been scanned. Subsequent scans continue to publish updated roots.

## CRI resource-open audit follow-up (2027-01-02)

A follow-up review of the already committed Run 10 decompilation artifacts has confirmed the descriptor-builder fallback chain in `main+0xE23100` and `main+0xE23180`, and a direct caller of both shared open wrappers in `main+0xE05890`. The shared `0x8A7990` wrapper is also used for unrelated BMD, BF, FTD, and minigame resources, so it is a generic resource-open path, not a costume-specific hook.

The artifacts still do not expose the two wrapper implementations, the matching close/read/seek/async contract, or proof that either wrapper reaches HLE `nn::fs`. Therefore no CRI adapter or hook has been added. The exact evidence and safe implementation gate are recorded in [CRI resource-open audit](COSTUME_FRAMEWORK_CRI_OPEN_AUDIT.md). This supersedes any assumption that the HLE RomFS bridge alone completes PC-style CRI `AddBind` behavior.

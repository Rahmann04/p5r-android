# Costume Framework Android integration audit — Switch main Run 10

Date: 2027-01-02  
Scope: remaining Costume Framework runtime integration gaps, using the existing Run 10 artifacts in this branch and the current Android fork source. No new Ghidra analysis was run. This report is analysis only; it does not modify `development`.

## Executive conclusion

The executable artifacts identify a real resource path pipeline that is more useful than the earlier speculative table-loader address:

1. Resource identifiers are converted into virtual resource paths.
2. The path is passed into a resource descriptor builder.
3. The descriptor builder tries internal resolution and then falls back to one of two file-open wrappers.
4. The Android fork's current LayeredFS implementation serves loose files through HLE `nn::fs` operations, while the P5R resource path shown here uses its own resource descriptor/open path. There is not yet proof that those CRI/resource reads pass through the same HLE `nn::fs::OpenFile` implementation.

Therefore, the strongest remaining integration target is the resource-open/redirect boundary, not the existing CPK archive binder. The current evidence does not yet identify a safe CRI BindFiles equivalent or an ITEM.TBL loader.

## Evidence and findings

### 1. Character model path construction

Artifact: `analysis/ghidra/run-10/costume-target-functions.txt`

- `FUN_7100e22b30` at `main+0xE22B30` is a path builder. It receives an output buffer plus a resource category and packed resource fields.
- Its cases include character GMD paths. The character model case emits `model/character/%04d/c%04d_%03d_%02d.GMD`.
- Other cases emit weapon GMD, item GMD, DDS texture, SPD sprite, camera GMD, script BF, and other resource paths.
- Direct callers in the xref artifact include `FUN_7100df2910`, `FUN_7100df3b10`, `FUN_7100e0f160`, `FUN_7100e0fa80`, and `FUN_7100ae0b50`.

Assessment: high confidence that this is a shared resource-path construction point. It is a candidate for path-level redirection, but it is not itself a file-open or CRI bind function. A hook here alone cannot prove that a host-side loose file will be opened.

### 2. Character animation path construction

The three path builders are distinct:

- `FUN_7100e05fd0` at `main+0xE05FD0`: common, battle, field, persona, event, enemy and item GAP paths.
- `FUN_7100e05ed0` at `main+0xE05ED0`: alternate GAP naming, including `bb...`, `bf...`, `bps...`, `be...`, and enemy variants.
- `FUN_7100e060d0` at `main+0xE060D0`: alternate `...a.GAP` variants.

Their direct callers include the resource state machines `FUN_7100df2910` and `FUN_7100df3b10`, plus small state-update helpers `FUN_7100e05890`, `FUN_7100e05530`, and `FUN_7100e059e0`.

Additional evidence: `FUN_71005acbfc` in `candidate-functions.part-03.txt` creates character battle animation paths `bb%04d_%03d_%03da.GAP`, `...b.GAP`, and `...c.GAP` for particular character/action branches. It then obtains resources for those paths.

Assessment: high confidence that GAP path construction is part of character animation loading. This can support a later animation-redirection phase once the file-open boundary and costume/equipped-character context are proven. It is not evidence of a costume equip hook.

### 3. Resource descriptor and file-open pipeline

Artifact: decompilation of `FUN_7100df2910` and `FUN_7100df3b10`, plus the decompilation of `FUN_7100e23100` and `FUN_7100e23180`.

- `FUN_7100e23100` allocates a 0x28-byte descriptor, calls `FUN_7100e20150(path, ...)`, and if that does not resolve the request, calls `FUN_7100e21260(path, ...)`.
- If that fallback also returns zero, it calls `FUN_71008a7990(path, 0)` and stores the returned handle in the descriptor.
- `FUN_7100e23180` follows the same shape but uses `FUN_71008a79c0` as its final open wrapper.
- The animation helpers call `FUN_71008a7990` or `FUN_71008a79c0` directly after constructing a GAP path.
- The large resource state machines use both descriptor builders repeatedly for GMD/GAP/EMT resource work.

Assessment:
- High confidence that `0xE23100` and `0xE23180` are resource-descriptor construction functions and that `0x8A7990` / `0x8A79C0` are distinct final resource-open wrappers.
- The exact semantics of `0xE20150`, `0xE21260`, `0x8A7990`, and `0x8A79C0` are not established by the current decompilation set. The function metadata only gives small sizes for the two open wrappers; their bodies are not present in the exported candidate decompilation.
- Do not invent a descriptor layout or replace its pointer/handle fields until these callees and their ownership/lifetime are understood.

Best next investigation target: the two open wrappers and the internal resolution helpers. A hook at this boundary is more likely to support generic loose-file redirection for model, animation, texture, sprite and bind payloads than separate hooks for every asset type.

### 4. Existing CPK binder is not the loose-file binder

Artifact: `FUN_71008a90a0` and `FUN_71008a92e0`.

- `FUN_71008a90a0` builds the path to `PATCH1.CPK`, passes it to `FUN_71008a92e0`, then builds and passes the regional `ALL_USEU.CPK`, `ALL_JP.CPK`, or `ALL_ASIA.CPK` path.
- `FUN_71008a92e0` invokes the CRI archive operation at `FUN_71013017f0`, polls its returned operation state, and completes or cancels the archive operation.
- The Android fork currently hooks `main+0x8a92e0` for multi-CPK mounting.

Assessment: high confidence that this hook is an archive/CPK bind path. It is not evidence of a loose-file AddBind/BindFiles API. Extending it to register arbitrary GMD/GAP files would be a category error unless a separate CRI loose-file API is identified.

### 5. The `0xFC5190` linked-list helper is not yet identified as AddBind

Artifact: `FUN_7100fc5190` at `main+0xFC5190`.

The decompilation shows it:
- allocates a variable-sized object,
- stores a path string,
- stores the second argument as a pointer-sized field,
- initializes several 16-bit fields,
- links the object into a global mutex-protected linked list keyed by path.

This looks like a path-keyed registry/cache record, but the current xref only shows a thunk caller at `0xFC5070`. No evidence ties it to CRI BindFiles, loose-file redirection, or the PC framework's `ICriFsRedirectorApi.AddBind`.

Assessment: low confidence for any CRI-bind interpretation. Keep it as a secondary investigation lead only; do not wire it into the costume runtime based on its shape.

### 6. ITEM.TBL and virtual outfit table

The Run 10 string artifact contains `battle/table/ITEM.TBL` at `0x71015AB27E`, but the TSV has no function/xref fields for that string. The xref artifact reports `0x710089BF90` as `(no function)`, and `functions.tsv` does not identify it as a function start.

Other table strings also appear without function xrefs, including UNIT.TBL, PLAYER.TBL, NAME.TBL and VISUAL.TBL.

Assessment:
- The earlier claim that `main+0x89BF90` is a verified ITEM.TBL loader is not supported by these Run 10 artifacts.
- It may be an interior address, data, an unresolved function boundary, or an address from a different analysis context. The current artifacts do not decide which.
- Do not install an ITEM.TBL hook there and do not use the PC fixed-offset rewrite routine.
- The virtual outfit table builder in the fork remains a pure data builder. It should stay disconnected until the actual table read, section layout, entry count, ownership and lifetime are established.

Next investigation: trace the table path/string pointer through the static data and its consumers, then identify the actual loader function and the point where the section is materialized. The current exported string/xref files are insufficient.

### 7. Equipment, save/load and outfit selection

The current costume-target decompilation set does not establish the equivalent of the PC framework's `GET_EQUIP`, set-equipped-item, or save-load hooks. The large functions around `0xDF2910` and `0xDF3B10` operate on packed resource identifiers and resource state; they should not be mislabeled as outfit-equipment handlers.

Assessment: no verified ARM64 equip-selection hook yet. The current registry's `resolve_equipped` is not called by the game. A later hook needs a proven equipment getter/setter and character identity mapping, not a guess based on the resource ID bitfields.

### 8. GUI, cut-in, AOA, Futaba BCD and music

The referenced-string artifact includes five generic battle cut-in GMD paths and many BCD paths. It contains no matches for `Futaba`, `goodbye`, `aoa`, `portrait`, `music`, `.pme`, or `battle_cutin`. It has only two `.SPD` strings, neither identified as a character costume asset.

This does not prove the game has no such consumers; paths may be generated or referenced through tables. It does mean the current string/xref export does not yet identify the PC framework's named asset hooks.

Assessment: these consumers remain unhooked and need separate call-chain discovery. Do not wire the existing profile resolver into these asset types until the path format and active costume context are proven.

## Android fork integration implications

Current fork architecture:
- `game.cpp` installs HLE hooks with `hook_function(main_base + offset, callback)`. The callback receives a `CPU&`; the hook API returns an address that can call the original guest function. It supports native NCE patching and recompiled function-table replacement.
- `hle_fs.cpp` serves mod files through HLE `nn::fs` operations, resolving paths under the RomFS mount using the LayeredFS roots.
- Costume Framework scanning and immutable registry publication happen after the mod roots are scanned.
- The registry already resolves a costume model to both its virtual destination and host file path, and resolves costume-local/global bind manifests.

Important distinction: the HLE LayeredFS path resolver is only proven for the HLE filesystem APIs it implements. The decompiled resource pipeline above does not yet prove that its final CRI/resource open wrappers route through those HLE APIs. Therefore current mod discovery and resolver APIs do not yet equal runtime resource redirection.

## Recommended implementation order

1. **Prove the file-open boundary.** Obtain or reconstruct the bodies and callers of `0x8A7990`, `0x8A79C0`, `0xE20150`, and `0xE21260`; identify the returned handle type, error behavior, ownership and close path. Determine whether they ultimately use the HLE `nn::fs` calls or a separate CRI reader.
2. **Implement one generic redirect adapter.** Only after step 1, map normalized CRI virtual paths to the existing registry's local/global host-path results. Preserve original open behavior on misses and all handle lifetime/close semantics. Reuse existing mod priority; do not add a second scanner.
3. **Validate model and animation paths.** Use `0xE22B30` for character GMD path generation and `0xE05FD0`/`0xE05ED0`/`0xE060D0` for GAP path generation as observation/target points. Confirm the request actually corresponds to an equipped character costume before applying a model replacement.
4. **Identify equipment state.** Find the ARM64 equivalent of current equipped costume retrieval and save/load normalization. Then connect it to `resolve_equipped` and per-character profile selection.
5. **Trace ITEM.TBL independently.** Do not use `0x89BF90` until its function boundary and data flow are established. Then adapt the virtual table builder using actual section bounds and lifecycle.
6. **Trace optional assets.** Find the actual request paths and equipped-character consumers for GUI, cut-in, AOA, Futaba skill/goodbye BCD, weapon assets and music.
7. **Only then activate runtime hooks.** Add focused host tests for resolver decisions and native integration tests where possible. Keep all hooks guarded by the matched game build ID.

## Explicit non-claims

- No loose-file CRI BindFiles adapter has been found yet.
- `0xFC5190` has not been proven to be AddBind.
- `0x8A92E0` is the existing CPK/archive binder, not a demonstrated loose-file binder.
- `0x89BF90` is not a verified ITEM.TBL loader.
- `0xE22B30` and the GAP builders are path construction points, not proven equipment hooks.
- No new Ghidra run, APK build, workflow run, or native test run was performed for this audit.


## Correction from existing Run 9 artifacts (2027-01-02)

The earlier Run 10-only review stated that `0x710089BF90` was not a function and that no ITEM.TBL loader could be identified. That conclusion was scoped to the Run 10 export and must not be generalized across all available analysis. The existing Run 9 candidate export contains `FUN_710089bf90` (1,612 bytes), and the Run 9 referenced-string map associates it with ITEM.TBL, PLAYER.TBL, UNIT.TBL, VISUAL.TBL, NAME.TBL, and other battle tables.

The decompilation shows a staged loader that requests 12 tables through `thunk_FUN_7100fc5190`, polls them through `thunk_FUN_7100fc5330`, retrieves their data through `thunk_FUN_7100fc5340`, and passes ITEM.TBL data to `FUN_710089ff30`. It later calls `thunk_FUN_7100fc5090` and `thunk_FUN_7100fc5360` for table request lifecycle handling. The exact wrapper ownership contracts and ITEM table layout are still unresolved.

New evidence is preserved under [Run 9 extracted table-loader artifacts](../run-9/extracted/TABLE-LOADER-AUDIT.md). The next target is now the ITEM consumer `FUN_710089ff30` (3,500 bytes in the Run 9 function index), followed by PLAYER consumer `FUN_710089f310` and equipment/save-load consumers. No new Ghidra run was performed.

# Costume Framework — PC-to-Switch native hook map

Reference PC implementation: [T-PoseRatkechi/P5R.CostumeFramework](https://github.com/T-PoseRatkechi/P5R.CostumeFramework/tree/b15e9df1a49bc1ca835c5612e8bf1069f97519c7), commit `b15e9df1a49bc1ca835c5612e8bf1069f97519c7`.
Switch evidence: Run 15 decompilation, source revision `b12b0223f3c6c5bb25222df6990caa45773f7779`.

## PC virtual outfit data matches the Android builder

The PC framework creates 2,846 entries, each 32 bytes: 16 reserved entries + 27 built-in sets x 10 characters + 256 mod sets x 10 characters. Android's `costume_framework_table.cpp/.h` mirrors the PC entry defaults, reserved entries, character flags, and item-ID ranges. The Android builder is currently not wired into the game parser.

PC's `ItemTbl.WriteItemTbl` describes the original outfit payload as 9,152 bytes (286 x 32). PC's runtime `VirtualOutfitsHook` substitutes the virtual section size and data pointer during parsing while preserving the original section size for advancing to the next section.

## Native ITEM.TBL candidate

Switch `FUN_710089bf90` requests `battle/table/ITEM.TBL` for bit 8 and passes the loaded buffer to `FUN_710089ff30`. That parser reads ten length-prefixed sections. Its seventh section uses a 0x20-byte stride and stores:
- pointer at global `0x71022ab5b0`;
- count at global `0x71022ab4f8`, computed as section length >> 5.

This is a high-confidence structural match to PC's 32-byte outfit entry, but not a semantic proof. Run 15 did not export a consumer xref or the actual section count. The expected original count from the PC source is 286. Verify that count and the consumers/cleanup path before changing the table.

Do not confuse the ten ITEM.TBL sections with the ten sibling table processors called by the multi-resource loader; they are different layers.

## PC hook responsibilities

| PC component | Responsibility | Native candidate/status |
|---|---|---|
| `VirtualOutfitsHook` | Replace outfit-section pointer/size while ITEM.TBL is parsed | `FUN_710089ff30`, seventh 0x20-stride section; strong structural candidate, exact hook point and ownership unverified |
| `CostumeGmdHook` | Select equipped costume GMD and weapon GMD binds | `FUN_7100e22b30` formats model paths, but is lower-level and its arguments are not semantically matched to the PC LoadAsset hook |
| `EquippedItemHook` | GET/SET equipped item, fix invalid IDs after save load, temporary GAP ID alias | Native GET/SET/save-load chain not found |
| `ItemNameHook` | Return costume display name | Native item-name consumer not found |
| `ItemCountHook` | Override inventory count and suppress count writes for costume IDs | Native item-count/set consumers not found |
| `EmtGapHook` | Special Morgana EMT/GAP model handling | Native equivalent not found |
| CRI `AddBind` | Redirect loose files by virtual path and owner/priority | Native resource backend and handle lifecycle unresolved |

## Model path key facts

`FUN_7100e22b30` accepts an output buffer, resource type, a 16-bit field, a 12-bit field, and an 8-bit field. Resource types 1 and 2 select the same character-model path format. `FUN_7100e0f160` and `FUN_7100e0fa80` decode these fields from a packed key:
- resource type: bits 58..63;
- 16-bit field: bits 20..35;
- 12-bit field: bits 0..11;
- 8-bit field: bits 12..19.

None of these fields is proven to be the equipped costume ID. Matching the five-argument shape of a PC hook is not sufficient to establish equivalent semantics or calling convention.

## Current implementation boundary

Android's registry and mod discovery are usable infrastructure. The virtual outfit table builder matches the PC data model, but it remains intentionally disconnected from the native parser. The global ModFileResolver only handles read-only paths that actually reach HLE `nn::fs::OpenFile`; it is not proven to replace PC CRI AddBind.

Do not add a parser-global replacement or path hook until:
1. the seventh section is confirmed by its live/base size and consumers;
2. the allocator and cleanup path for the section buffer are understood;
3. the equipped item getter/setter and save/load path are found;
4. the CRI backend and full read/seek/release/async lifecycle are recovered.

No runtime source was changed, and no workflow/build/test was run during this audit.


## Final manual audit addendum — Run 15

The seventh-section parser details were rechecked directly against the exported function body:

- Its buffer is allocated by `FUN_7100fc5f40`, not a static C++ buffer. That helper obtains the game's heap service and calls its allocator interface with 16-byte alignment.
- The seventh-section byte-swap loop processes 0x20-byte records. It transforms 32-bit fields at offsets 0, 4, 8, 20 and 24, and 16-bit fields at offsets 12, 14, 16 and 18. This is a raw layout clue only; no field meaning is established.
- The pointer/count globals appear in the exported parser body and byte-swap loop only. The Run 15 table-data-xref file is empty, so no native consumer is established by this artifact.
- The matching game deallocator thunk `FUN_7100fc5fa0` dispatches through the same heap service, but Run 15 does not show it freeing `0x71022ab5b0`.
- Correction: `FUN_71008a2a60` is the tenth-section processor (stride `0x14`) and handles a separate set of globals. It is not proof of seventh-section cleanup. The seventh-section ownership/teardown path remains unknown.

The two callbacks used by the resource manager are distinct:
- `FUN_71008b72f0` dispatches global `0x7102206fb8` with object+0x88.
- `FUN_71008b7300` dispatches global `0x7102206fc0` with object+0x88.
Their targets are not present in the Run 15 export, so neither is identified as open/read/release.

Android code audit also found that `Registry::is_outfit_id` previously accepted `0x7b1e..0x7fff`, outside the PC framework's valid range. This invariant was corrected to the exclusive upper bound `0x7b1e` in commit `21c621773409bb18ecd17efcd8d041de827770db`.

The full consolidated evidence and remaining implementation gates are recorded in `docs/COSTUME_FRAMEWORK_FINAL_AUDIT.md` (and mirrored in the `mewmew/analysis` Run 15 results). No native hook was added; no workflow, build or test was run.


## Native table expansion implementation

The table identity is now corroborated: the P5R ITEM.TBL map identifies segment 6 as Outfits with 286 entries, matching the native parser's seventh 0x20-stride section and the PC framework's original 286-entry payload.

A guarded post-parse hook is implemented in `games/p5r/game.cpp` (commit `ea3e73054e57004e685ac6441fc74a7f391bc045`). It calls the original parser, validates count=286 and a non-null data pointer, allocates 2,846 entries using the game's heap allocator (`main+0xfc5f40`), writes the existing PC-compatible builder output into guest memory, then replaces the table pointer/count. It deliberately retains the original 9,152-byte buffer because its release site is still unknown.

This is a real implementation of the virtual outfit table expansion stage. It does not yet implement equipped-item state, names/counts, model binding, local bind selection or the full CRI backend. Build and in-game behavior remain unverified.


Hook installation was decoupled from the frame-pacing hook in commit `86d1bc2d01accdd188945a84814a743f2c9e2ccf`. The ITEM.TBL hook now initializes whenever the P5R `nnMain` module is found; a failure to hook the frame interval setter no longer disables Costume Framework table expansion.


## Android runtime integration update

The virtual outfit table expansion is now hooked after the native ITEM.TBL parser (see the implementation update in the final audit). The existing HLE RomFS resolver has also been extended: it checks global bind assets first, then the selected character asset profile. Profile lookup is rejected when multiple different host files match the same virtual path, avoiding arbitrary cross-character selection.

This is only the profile/global asset path. PC-style per-costume bind redirection still needs the native equipped costume ID, and all file replacement remains conditional on the resource open reaching HLE `nn::fs::OpenFile`. The native CRI backend path is still unresolved.

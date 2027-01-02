# Costume Framework Android port — consolidated audit result

Date: 2027-01-02

## Result

The audit of the available Run 15 binary export, PC reference source and current Android implementation is complete. The Android Costume Framework is **not yet a complete in-game port**. The remaining blockers require native reverse-reference/producer evidence that Run 15 did not export. No safe substitute can be inferred from the current call shapes.

## Confirmed native findings

1. `FUN_710089bf90` requests `battle/table/ITEM.TBL` for bit 8 and passes its buffer to `FUN_710089ff30`.
2. `FUN_710089ff30` parses ten length-prefixed sections with strides `0x40, 0x30, 0x30, 0x0c, 0x2c, 0x30, 0x20, 0x18, 0x84, 0x14`.
3. The seventh section is 0x20-stride, allocated at `0x7100fc5f40`, stored at `0x71022ab5b0`, and counted at `0x71022ab4f8` (size >> 5). This structurally matches the PC framework's 32-byte outfit entries.
4. PC source reports 9,152 original outfit bytes / 286 records; Switch's actual seventh-section count is not present in Run 15.
5. `0x7100fc5f40` uses the game heap service and 16-byte-aligned allocation. Its corresponding deallocator thunk `0x7100fc5fa0` uses the same heap service. The export does not show the seventh-section pointer being freed.
6. `FUN_71008a2a60` processes the tenth section (0x14 stride) and must not be treated as the seventh-section cleanup function.
7. `FUN_7100e22b30` formats model paths from packed resource fields. The 16-bit field is not proven to be the equipped item ID.
8. `FUN_71008a7990` / `FUN_71008a79c0` are path-keyed resource-entry manager functions, not proven filesystem open functions.
9. Resource callbacks at object+0x88 dispatch through two different global function pointers (`0x7102206fb8`, `0x7102206fc0`). Their targets and open/read/seek/release semantics remain unknown.

## PC feature mapping

| PC feature | Native Switch result |
|---|---|
| VirtualOutfitsHook | Seventh ITEM.TBL section is a strong structural candidate; semantic consumers and insertion/teardown point missing |
| EquippedItemHook (GET/SET/save-load) | Not identified |
| CostumeGmdHook | Model path formatter candidate exists; equipped ID/key producer and ABI not proven |
| ItemNameHook | Not identified |
| ItemCountHook | Not identified |
| EmtGapHook | Not identified |
| CRI AddBind | Resource manager identified at cache/entry layer; backing file backend and lifecycle not recovered |

## Android code status

The following remain valid infrastructure:
- registry and costume ID allocation;
- mod folder/config/description/GMD discovery;
- global/per-costume bind mapping;
- character asset profile discovery;
- immutable runtime registry snapshots;
- pure PC-compatible 32-byte virtual outfit builder;
- global bind resolver for read-only RomFS requests handled by HLE `nn::fs::OpenFile`.

They are not yet fully connected to native game behavior. Per-costume bind selection has no verified live equipped ID. Named optional payloads and character profiles have no proven native consumers. The HLE ModFileResolver has not been shown to be the backend used by the native CRI resource manager.

One definite range invariant was fixed in `games/p5r/costume_framework_core.h`: `is_outfit_id` now rejects IDs at and above PC's exclusive upper bound `0x7b1e`. Commit: `21c621773409bb18ecd17efcd8d041de827770db`.

## Remaining gates before implementation

1. Obtain the actual ITEM.TBL seventh-section size/count or a targeted native consumer reference; expected base count is 286.
2. Trace all readers/writers and the correct allocator/deallocator lifecycle for `0x71022ab5b0`.
3. Identify equipped costume GET/SET, character mapping, save/load propagation and invalid-ID behavior.
4. Trace packed model-key producers and prove the meaning of each field.
5. Recover both object+0x88 callback targets and the actual backing open/read/seek/release/async lifecycle.
6. Map item-name, inventory-count and EMT/GAP behavior to native consumers.
7. Implement adapters only after these contracts are proven, on `development`.

## Workflow decision

Run 15 decompiled 192 functions (the configured cap), but exported local xref candidates were zero and `table-data-xrefs.tsv` was empty. A repeat of the same broad workflow would not resolve the missing references. If a further analysis run is authorized, it should be one consolidated, narrowly scoped run for seventh-section globals, equipment-key writers, callback targets and resource release/read/seek paths.

No workflow was dispatched. No build/test was run. No speculative native hook was added. No branch was created and no `main` branch was modified.


## Implementation update after the audit

The semantic identity of ITEM.TBL segment 6 is now corroborated by the published P5R table map: segment 6 is Outfits and contains 286 entries. This matches the Switch parser's seventh section (zero-based segment 6), its 0x20-byte stride and the PC framework's 286-record original payload.

A guarded native expansion has now been committed in `games/p5r/game.cpp`:
- hooks the known 1.0.0 ITEM.TBL parser at `main+0x89ff30`;
- calls the original parser first;
- proceeds only when the parsed outfit count is exactly 286 and the original data pointer is non-null;
- builds the PC-compatible 2,846-entry table;
- allocates replacement storage through the game's own heap allocator at `main+0xfc5f40`;
- writes the entry fields into guest memory and publishes the new pointer/count;
- keeps the original allocation alive because its release site is not yet mapped.

Implementation commit on `development`: `ea3e73054e57004e685ac6441fc74a7f391bc045`.

This is the first live native Costume Framework integration step, not completion of the full PC feature set. It expands the outfit table only. Equipped costume GET/SET, item name/count hooks, model/weapon selection, costume-local binds and CRI backend redirection remain separate work. No build or runtime test has been run, so compile/runtime correctness is not yet verified. The original buffer is intentionally retained (a bounded 9,152-byte allocation) to avoid guessing its release contract.


Hook installation was decoupled from the frame-pacing hook in commit `86d1bc2d01accdd188945a84814a743f2c9e2ccf`. The ITEM.TBL hook now initializes whenever the P5R `nnMain` module is found; a failure to hook the frame interval setter no longer disables Costume Framework table expansion.


## Follow-up implementation — runtime profile asset routing

Commits on `development`:
- `c2b1bfc58010a3164d5b95721df68c416fe5ca20`: expose a combined runtime asset resolver.
- `24873b1a4e270a790487dd0caec3eba812904c3f`: resolve global binds first, then selected character-profile payloads.
- `b60b3ba25a9a44e9180b91e77690fcf4b7bd9831`: connect that resolver to the existing read-only HLE RomFS file resolver.

The resolver only returns a character-profile replacement when the virtual path has one unambiguous selected-profile match. A collision between different host files falls through to the game's original asset. This does not solve per-costume binds because the live equipped costume ID is still unmapped. It also remains conditional on the native asset open reaching HLE `nn::fs::OpenFile`; the CRI resource manager's backend path has not been proven to do so.

No build, test, workflow or in-game runtime validation was run.

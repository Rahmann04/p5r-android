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

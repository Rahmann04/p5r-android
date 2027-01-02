# Selective MAIN extraction manifest

Source: `Rahmann04/mewmew` branch `costume-framework-analysis`, commit `c80df0c4e31830767752b80a0dea0fe0ecaadd87`.

## Extracted function set

The 18 decompilations in `costume-target-functions.txt` are the current seed set.

### Character asset path construction
- `0x7100E05FD0` — GAP path builder.
- `0x7100E05ED0` — alternate GAP path builder.
- `0x7100E060D0` — `a.GAP` path builder.
- `0x7100E22B30` — character/model/resource path builder.
- `0x7100E05890`, `0x7100E05530`, `0x7100E059E0` — callers/consumers of GAP path builders.
- `0x7100AE0B50` — caller of the general resource path builder.

### Resource descriptor and state machine
- `0x7100E23100`, `0x7100E23180` — resource descriptor builders.
- `0x7100DF2910`, `0x7100DF3B10` — resource state machines.
- `0x7100E0F160`, `0x7100E0FA80` — additional descriptor-builder callers.

### CPK/archive and path-keyed state
- `0x71008A90A0`, `0x71008A92E0` — regional/patch CPK archive mounting path.
- `0x7100FC5190` — path-keyed object/list insertion candidate; semantics are not proven to be CRI AddBind.

### Expanded character-asset consumers
- `0x7100B3B3C0` — field-character state machine; directly constructs the field-character GAP path and calls the `0x8A7990` open / `0x8A7DB0` readiness / `0x8A7920` release family. This establishes a concrete consumer path, not the wrappers' ABI or costume binding semantics.
- `0x7100E05690` — derives character EMT GAP paths from entity/type state and passes them to a resource helper.
- `0x7100960930` — builds Persona GT GAP path, creates a resource descriptor, and queues it through `fclCmbModel`.

Exact decompilations are stored in `character-asset-consumers.txt`.

### Expanded battle-character GAP consumer
- `0x71005ACBFC` — constructs battle-character `bb...a/b/c.GAP` variants, uses the EMT GAP helper, and participates in resource lifecycle operations. Exact decompilation is stored in `battle-character-gap-consumer.txt`.
- `0x710043F670` references the same battle GAP variants, but its existing decompilation export failed by timeout; it is not copied or treated as analyzed.

### Expanded event and battle-GUI consumers
- `0x71005B698C` — battle GUI resource setup; requests multiple `battle/gui/*` assets through `0x8A7EF0`.
- `0x710064EE30` — dynamic battle-event BCD path consumer; calls `0x8A7990` after path preparation.
- `0x71006EE8F0` — Hold Up/event BCD and EPL resource setup through `0x8A7EF0`.

Exact decompilations are stored in `event-gui-asset-consumers.txt`. These examples confirm the shared resource path family is used beyond character GAP files, but they do not prove AddBind or costume-specific priority semantics.

## Deliberately not treated as proven
- `0x710089BF90` is marked `(no function)` in the xref export. It is not an ITEM.TBL loader hook.
- `0x71008A7990` and `0x71008A79C0` are referenced as wrappers, but their bodies are not present in this curated 18-function set.
- No equipment getter/setter, save/load hook, or CRI close/read/seek implementation has been proven by this seed set.

## Dependency expansion queue

Expand the selection in this order, using the copied function index and referenced-string map:
1. Resource open wrappers and their direct callees, plus matching close/read/seek/async paths.
2. Resource descriptor allocation/release and asynchronous completion.
3. ITEM.TBL loader and all consumers of outfit/equipment identifiers.
4. Equipment getter/setter and save/load serialization.
5. GUI, cut-in, AOA/Futaba BCD, weapons, and music resource consumers.
6. Any path normalization or archive priority code needed to preserve PC bind semantics.

Only copy a function when it has a concrete relationship to one of these requirements (xref, data reference, known path string, or caller/callee edge). Keep unresolved functions labeled as candidates, not confirmed hooks.


## Additional Run 9 seed: table loader and ITEM consumer

Run 9 contains a confirmed decompilation for `FUN_710089bf90` at `0x710089BF90`, size 1,612 bytes. It requests 12 battle tables, including ITEM.TBL (mask bit 8), then dispatches ITEM data to `FUN_710089ff30` (3,500 bytes in the Run 9 function index). It also dispatches PLAYER.TBL to `FUN_710089f310`. This corrects the Run 10-only absence noted earlier; see `analysis/ghidra/run-9/extracted/TABLE-LOADER-AUDIT.md`.

Priority dependency queue is now:
1. `FUN_710089ff30` — ITEM.TBL consumer/parser.
2. `FUN_710089f310` — PLAYER.TBL consumer/parser.
3. Table request/status/data/release wrappers at `0xFC5190`, `0xFC5330`, `0xFC5340`, `0xFC5090`, and `0xFC5360`.
4. Equipment ID access and save/load callers reachable from the ITEM/PLAYER consumers.
5. CRI resource-open wrappers and handle lifecycle bodies at `0x8A7990`, `0x8A7DB0`, `0x8A7E50`, and `0x8A7920`.

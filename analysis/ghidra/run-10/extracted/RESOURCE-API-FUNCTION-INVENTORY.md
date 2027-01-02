# MAIN resource API function inventory (Run 10)

Source: `Rahmann04/mewmew` branch `costume-framework-analysis`, commit `c80df0c4e31830767752b80a0dea0fe0ecaadd87`.

This inventory combines the Run 10 function index with direct caller references found in the existing 330-function candidate decompilation. Function sizes are bytes as reported by the function index. Caller lists mean only that the candidate pseudocode references the target address; they do not define the target's ABI or semantics.

| Address | Function | Size | Candidate callers observed |
|---|---|---:|---|
| `0x71008A7910` | `FUN_71008a7910` | 4 | none |
| `0x71008A7920` | `FUN_71008a7920` | 72 | `0xB3B3C0`, `0x4E5DC4`, `0xD9798C`, `0xDF3B10`, `0xDF2910`, `0xBA9970`, `0xD3B630` |
| `0x71008A7970` | `FUN_71008a7970` | 16 | none |
| `0x71008A7980` | `FUN_71008a7980` | 12 | none |
| `0x71008A7990` | `FUN_71008a7990` | 36 | `0x64EE30`, `0x6E4288`, `0xB3B3C0`, `0x648DA0`, `0xBD5770`, `0xD9798C`, `0xD3AD00` |
| `0x71008A79C0` | `FUN_71008a79c0` | 12 | none in the candidate export |
| `0x71008A79D0` | `FUN_71008a79d0` | 984 | none in the candidate export |
| `0x71008A7DB0` | `FUN_71008a7db0` | 40 | `0xB3B3C0`, `0x4E5DC4`, `0x676960`, `0xD9798C`, `0xDF3B10`, `0xDF2910`, `0xBA9970` |
| `0x71008A7DE0` | `FUN_71008a7de0` | 16 | none |
| `0x71008A7DF0` | `FUN_71008a7df0` | 96 | none |
| `0x71008A7E50` | `FUN_71008a7e50` | 152 | `0x676960`, `0xD9798C`, `0xDF3B10`, `0xDF2910`, `0x7308B0`, `0xD3B630` |
| `0x71008A7EF0` | `FUN_71008a7ef0` | 452 | `0x5B698C`, `0x6EE8F0`, `0xB3B3C0`, `0x4E5DC4`, `0xDD0170`, `0xBA9970` |
| `0x71008A80C0` | `FUN_71008a80c0` | 316 | none |

## Observed caller behavior

- `0x8A7990` is repeatedly called with a path and literal second argument `0`; callers retain the returned 64-bit value.
- `0x8A7DB0` is used as a readiness/status gate; multiple callers return early when its result is zero.
- `0x8A7E50` is called with the retained value, literal `0`, and an output pointer. One caller uses the returned pointer and reported size to copy file bytes.
- `0x8A7920` is called after consumption; callers then clear the stored handle field.
- `0x8A7EF0` is used as a distinct path/data helper by several resource state machines; its exact contract is not established.
- `0x8A79D0` has a substantial body size (984 bytes) but no caller in the candidate export. It is a high-priority candidate for future inspection, not a confirmed bind API.

## Newly extracted consumer evidence

`FUN_7100B3B3C0` is now preserved in `character-asset-consumers.txt`. It directly builds the field-character GAP path and invokes:

- `FUN_71008A7EF0(path, output)` before opening the resource;
- `FUN_71008A7990(path, 0)` to obtain a retained resource value;
- `FUN_71008A7DB0(handle)` as a readiness/status check;
- `FUN_71008A7920()` on completion/release paths.

This is the strongest currently extracted link between character GAP loading and the shared resource API family. It still does not prove the wrapper implementations, the meaning of the second argument, or whether any wrapper is CRI `AddBind`.

Additional consumer examples are preserved: `FUN_7100E05690` (EMT GAP path selection) and `FUN_7100960930` (Persona GT GAP descriptor queued via `fclCmbModel`). They broaden the character-asset path map but do not identify an equipped-outfit getter/setter.

Event and battle-GUI consumers are now also preserved in `event-gui-asset-consumers.txt`:

- `FUN_71005B698C` requests battle GUI GMD/PLG assets through `FUN_71008A7EF0`.
- `FUN_710064EE30` builds a dynamic BCD path and calls `FUN_71008A7990`.
- `FUN_71006EE8F0` requests the Hold Up BCD/EPL asset set through `FUN_71008A7EF0`.

This confirms the same broad resource helper family services multiple asset classes. It does not establish that every helper is the same backend or that the helpers implement CRI bind overrides.

Battle-character GAP coverage is extended by `FUN_71005ACBFC`, preserved in `battle-character-gap-consumer.txt`. It constructs the `bb...a/b/c.GAP` paths and uses `FUN_7100E05690` plus resource lifecycle helpers. A larger related candidate, `FUN_710043F670`, references the same paths but its existing decompilation failed by timeout; no body is fabricated or inferred for it.

## Limits

The 330-function candidate export does not include the bodies for these resource API functions. The function index proves that the functions exist and provides their sizes; it does not expose their machine instructions, calling convention, argument meanings, or internal calls. The small wrapper sizes suggest some entries may be thunks, but size alone is insufficient to classify them.

Table strings `battle/table/ITEM.TBL`, `PLAYER.TBL`, `UNIT.TBL`, `VISUAL.TBL`, and `NAME.TBL` appear in the referenced-string map without a referring-function field. No ITEM.TBL loader or equipment hook can be selected from those string rows alone. `0x710089BF90` is not present as a function in the function index and remains invalid as a hook target.

## Next selection

Highest priority: the implementation bodies and xrefs for `0x8A7990`, `0x8A7920`, `0x8A7DB0`, `0x8A7E50`, and `0x8A79D0`; then their callers/callees and error branches. After that, expand `0xB3B3C0` callers for character/GAP context and find an actual function/data-reference path for ITEM.TBL and equipment IDs.


## Cross-subsystem clarification from Run 9

The Run 9 table-loader decompilation shows `thunk_FUN_7100fc5190(path, 0, 0, 0)` being used to create asynchronous requests for battle table files such as ITEM.TBL, PLAYER.TBL, UNIT.TBL, and VISUAL.TBL. It is then polled via `thunk_FUN_7100fc5330`, data is obtained through `thunk_FUN_7100fc5340`, and request lifecycle functions `thunk_FUN_7100fc5090` / `thunk_FUN_7100fc5360` are called in later states.

This gives `0xFC5190` a concrete table-loading use. It must not be treated as a CRI loose-file AddBind hook based only on its path argument or its path-keyed object/list shape. Its table-request behavior and the CRI resource-open family at `0x8A7990` are separate evidence tracks until a direct call relationship is demonstrated.

# Targeted decompilation scope — Costume Framework

Date: 2027-01-02

## Scope and branch boundary

This request is deliberately limited to the `analysis` and `development` branches of `Rahmann04/p5r-android`. No other branch is an input source for this pass.

The existing candidate exports were searched across all eight Run 10 part files. They contain call-site references to the resource functions but no standalone decompilation headers for the target wrappers. The Run 9 extracted table-loader file contains the loader body, but not the ITEM consumer body.

The recursive tree of the allowed `analysis` branch contains no NSO/ELF executable or Ghidra project. It contains the previously exported pseudocode, function indexes, xrefs, and audit notes. No Ghidra executable or decompilation tool is available through the current GitHub tool connection. Therefore this document defines the exact minimal decompilation set; it does not claim that new decompilation has already been performed.

## Priority 1 — ITEM.TBL parser

**Required target:**
- `FUN_710089FF30` at `0x710089FF30`, Run 9 function-index size: 3,500 bytes.

**Why:** The extracted `FUN_710089BF90` loader requests `battle/table/ITEM.TBL` when mask bit 8 is set, obtains its data buffer, and passes that buffer to `FUN_710089FF30`. This is the narrowest confirmed path to the ITEM table section parser.

**Decompile exactly:**
1. Full body of `FUN_710089FF30`.
2. Its direct callers (one level) and direct callees (one level), but retain only those touching ITEM table offsets, section lengths, section pointers, equipment/item IDs, or object initialization.
3. Referenced global data and string/data xrefs used by those retained blocks.
4. The instruction ranges around any section-size read, pointer advance, bounds check, and next-section calculation.

Do not decompile the other 11 table consumers. Do not decompile `FUN_710089F310` (PLAYER.TBL) unless the ITEM parser directly calls it, shares a relevant structure, or the ITEM parser's required state is demonstrably initialized there.

## Priority 2 — table-buffer contract

Only after the ITEM parser body is available, inspect these wrappers used by the existing loader:

| Function | Address | Run 9 indexed size | Required question |
|---|---:|---:|---|
| `FUN_7100FC5190` | `0x7100FC5190` | 332 | What does the request token own and return? |
| `FUN_7100FC5330` | `0x7100FC5330` | 16 | What does the readiness result mean? |
| `FUN_7100FC5340` | `0x7100FC5340` | 20 | What are the data pointer and output-length semantics? |
| `FUN_7100FC5090` | `0x7100FC5090` | 20 | What resource is released, and when? |
| `FUN_7100FC5360` | `0x7100FC5360` | 88 | What is the alternate/cancel cleanup path? |

These five functions are the direct table-loader dependency set. Do not expand into the entire asynchronous resource subsystem unless one of these bodies directly calls another required function.

## Priority 3 — equipment ID path

Do not guess equipment functions by name or decompile broad character systems.

After Priority 1, follow only proven reads/writes of the ITEM record fields that represent equipped costume IDs. Extract:
- the exact getter and setter call targets or field accessors;
- direct callers needed to identify the character/object context;
- save/load serialization only if the same ID is persisted there.

Maximum dependency depth: three from the ITEM parser, with each addition justified by a concrete call edge, data reference, or field flow. Stop if the path becomes unrelated to equipped costume state.

## Priority 4 — CRI asset replacement (separate phase)

The CRI resource wrappers are not required to understand the ITEM table parser and should not be decompiled in this pass.

Only after a verified equipment-ID path exists, inspect the smallest wrapper lifecycle needed for bind replacement:
- open: `0x71008A7990`;
- readiness: `0x71008A7DB0`;
- read/data: `0x71008A7E50`;
- release: `0x71008A7920`.

For each, obtain its body and only direct callees/callers necessary to establish ABI, ownership, and close/read/seek/async behavior. Do not assume these are equivalent to `nn::fs::OpenFile`.

## Exclusion list

Do not include:
- all-function or whole-binary decompilation;
- GUI, BCD, event, battle, weapon, music, or unrelated character consumers;
- the other table consumers unless a direct dependency is demonstrated;
- PC x64 hook signatures or fixed ITEM.TBL offsets as implementation evidence;
- speculative hook code or an adapter based on unknown handles.

## Required output per extracted function

Every function added to the extraction must include:
1. address and function size;
2. source binary hash and analysis revision;
3. direct caller/callee relationship to the target;
4. the exact code region relevant to the integration requirement;
5. what the body proves and what remains uncertain;
6. a reason why it is needed rather than merely nearby.

## Current hard blocker

The allowed `p5r-android` branches do not currently contain the source executable or a Ghidra project, and the current tool connection cannot execute Ghidra. The previous source binary was recorded in a different repository/branch, which is intentionally not used under the current branch restriction.

To perform the actual targeted decompilation without violating that restriction, the exact NSO/`main` executable (about 18.5 MB according to the existing provenance record) or a Ghidra project containing it must be made available under `analysis` (or attached directly). No game data archive such as `all_useu.cpk` is needed. Once the input exists in the allowed scope, process only the functions listed above.

## Current status

- Confirmed ITEM loader-to-consumer edge: yes.
- ITEM parser body: not yet available.
- Table wrapper bodies: not yet available.
- Equipped costume ID getter/setter: not yet identified.
- CRI adapter contract: not yet verified.
- Android implementation change justified by this pass: none.
- Build/test/workflow: not run.

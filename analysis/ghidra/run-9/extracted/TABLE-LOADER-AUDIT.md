# Run 9 table-loader evidence — correction and expansion

Source: `Rahmann04/mewmew`, branch `costume-framework-analysis`, commit `c80df0c4e31830767752b80a0dea0fe0ecaadd87`.

## Correction to the Run 10-only conclusion

The earlier Run 10 export did not include a decompilation for `0x710089BF90`, and the Run 10 function index does not list that address as a function. However, the source repository's existing **Run 9** artifacts do contain `FUN_710089bf90` at that address, size 1,612 bytes, with table-path strings mapped to it. Therefore the prior statement must be scoped to Run 10 only; it is not true across all existing analysis runs.

This is a valuable existing artifact. No new Ghidra run was performed.

## What the Run 9 function proves

`FUN_710089bf90(param_1)` is a staged table-loading routine. It reads a 12-bit selection mask from `*(uint *)(*(long *)(param_1 + 0x48) + 4)` and, for enabled bits, calls `thunk_FUN_7100fc5190(path, 0, 0, 0)` for these files:

| Mask bit | Table |
|---:|---|
| 0 | `battle/table/SKILL.TBL` |
| 1 | `battle/table/UNIT.TBL` |
| 2 | `battle/table/ENCOUNT.TBL` |
| 3 | `battle/table/AICALC.TBL` |
| 4 | `battle/table/PERSONA.TBL` |
| 5 | `battle/table/PLAYER.TBL` |
| 6 | `battle/table/NAME.TBL` |
| 7 | `battle/table/ELSAI.TBL` |
| 8 | `battle/table/ITEM.TBL` |
| 9 | `battle/table/VISUAL.TBL` |
| 10 | `battle/table/TALKINFO.TBL` |
| 11 | `battle/table/EXIST.TBL` |

It stores each returned value in the table-state object. Subsequent states wait on each non-null result using `thunk_FUN_7100fc5330`, retrieve data using `thunk_FUN_7100fc5340(handle, &size)`, and pass the returned data into table-specific consumers. The ITEM table path (bit 8) is passed to `FUN_710089ff30`. The PLAYER table path (bit 5) is passed to `FUN_710089f310`; UNIT (bit 1) to `FUN_710089ce40`; VISUAL (bit 9) to `FUN_71008a0ce0`; NAME (bit 6) to `FUN_71008a2a60`.

At the end, it calls `thunk_FUN_7100fc5090` for each non-null table request. In a separate state, `thunk_FUN_7100fc5360` is called for each table request. Their exact ownership/release contracts still require wrapper-body analysis.

## Why this matters to Costume Framework

This is the first direct evidence in the available exports tying `ITEM.TBL` to a real function and to a table-specific consumer. The ITEM table is not just an unreferenced string. The next target is now concrete: `FUN_710089ff30` (3,500 bytes by the Run 9 function index), plus the consumers that read/write equipment identifiers and any save/load path that serializes them.

Do not yet assume the function's input table layout is the same as the PC framework's fixed-offset ItemTbl layout. The loader copies/obtains data through its table API, and the parser/consumer must be inspected before any Android-side rewriting is designed.

## Extracted dependency index

`table-loader-dependencies.tsv` contains the exact Run 9 function-index rows for the table loader, all 12 table consumers, and the associated request/status/data/release wrappers. `table-string-xrefs.tsv` contains the relevant Run 9 table-string mapping rows.

## Next extraction targets

1. `FUN_710089ff30` — ITEM.TBL consumer/parser.
2. `FUN_710089f310` — PLAYER.TBL consumer/parser.
3. Any callers and data references for the ITEM/PLAYER consumers.
4. Equipment ID read/write and save/load code reached from those consumers.
5. Table API wrapper bodies `0xFC5190`, `0xFC5330`, `0xFC5340`, `0xFC5090`, and `0xFC5360` to determine request, wait, data, and release semantics.

No Android hook or ITEM.TBL binary rewrite is added until these contracts and actual table layout are established.

# Run 9/10 targeted artifact coverage check

Date: 2027-01-02

Scope: continue the costume-framework port using only the existing committed Run 9/Run 10 exports. No Ghidra invocation, no new binary analysis, and no external PC source branch was used in this check.

## Source provenance checked

- Source repository: `Rahmann04/mewmew`
- Source branch: `costume-framework-analysis`
- Run 9 candidate export: `analysis/results/run-9/candidate-functions.txt`
- Run 10 candidate export: `analysis/results/run-10/candidate-functions.txt`
- Run 9 function index: `analysis/results/run-9/functions.tsv`
- Existing source revision recorded in the extracted audit set: `c80df0c4e31830767752b80a0dea0fe0ecaadd87`

The two candidate exports were read from the authorized source branch and searched for standalone decompilation headers of the exact functions below. The checks were made against the complete text content, not just the existing curated excerpts.

## Exact results

| Function | Existing caller evidence | Standalone body in Run 9/10 candidate exports |
|---|---|---|
| `FUN_710089FF30` | ITEM.TBL data dispatch from `FUN_710089BF90` | Not present |
| `FUN_710089F310` | PLAYER.TBL data dispatch from `FUN_710089BF90` | Not present |
| `FUN_71008A7990` | Generic path-open callers | Not present |
| `FUN_71008A7DB0` | Resource readiness checks | Not present |
| `FUN_71008A7E50` | Resource data retrieval callers | Not present |
| `FUN_71008A7920` | Resource release callers | Not present |

For each target, the exact `// FUNCTION <name> @` header was absent from both complete candidate exports. References to the names inside other functions are not standalone bodies and do not establish the target ABI.

## What this confirms

1. The previous Run 9 ITEM.TBL loader extraction is still the only direct evidence for the ITEM.TBL dispatch chain:
   - request `battle/table/ITEM.TBL`;
   - retain the returned token in the loader state;
   - wait for readiness;
   - retrieve the data buffer;
   - pass it to `FUN_710089FF30`;
   - release the request token in the terminal state.
2. The table consumer's parser logic, record layout, virtual section boundaries, and equipment-ID interpretation remain unknown from these exports.
3. The resource API callers show a lifecycle pattern, but not the open/readiness/read/release implementations or their ABI and ownership rules.
4. There is no new evidence that the existing Android HLE `nn::fs::OpenFile` callback intercepts CRI's internal resource-open path.

## Implementation decision

No additional Switch hook, ITEM.TBL mutation, resource-handle adapter, or costume-local bind activation is justified by this evidence. Do not substitute the unknown resource handles with `FILE*`, Android FDs, or HLE handles. Do not infer parser offsets from the PC implementation.

The existing Android registry, mod-root scanning, and global HLE read-path bridge remain unchanged. This is a verified evidence gap, not a claim that the Costume Framework port is complete.

## Narrow next source search

Only search already-existing, authorized artifacts outside these two candidate exports for:
1. a decompilation or disassembly export of `FUN_710089FF30` and its direct callers;
2. the corresponding ITEM.TBL section-size and section-pointer calculations;
3. the four resource API wrapper bodies and their matching close/read/seek/async operations.

If no such existing artifact is found, stop at the evidence boundary. Do not start Ghidra or broaden extraction into unrelated table consumers, GUI, BCD, or battle code.

## Repository-wide artifact inventory

The recursive Git tree for the recorded source revision `c80df0c4e31830767752b80a0dea0fe0ecaadd87` was also inspected (72 tracked paths, not truncated). Under `analysis/`, it contains only the Run 9/Run 10 result exports, the analysis README, and the Ghidra export script. There is no additional checked-in decompilation bundle, alternate function-body export, xref database, or Ghidra project in that source revision to supply the missing target bodies.

This closes the search within the authorized, currently tracked source artifacts. It does not prove that no such material exists outside that repository revision or in untracked local data; none of that material is assumed.

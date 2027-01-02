# Costume Framework Android port — follow-up status

Date: 2027-01-02

This is a status record for the current Android port work. Implementation and documentation changes are restricted to the `development` branch; supporting reverse-engineering artifacts are kept on `analysis`.

## Work retained in development

The existing native implementation remains in place:

- native costume registry and mod-root scanner;
- global and costume-local bind path resolution;
- callback registration from `game::after_init()`;
- read-only HLE `nn::fs::OpenFile` redirection for global bind replacements.

The filesystem bridge is only effective for requests that actually pass through this HLE open path. It is not yet a verified CRI AddBind replacement, and costume-local bind selection is not live because the equipped outfit ID has no verified ARM64 source.

## New targeted artifact check

The complete existing Run 9 and Run 10 candidate-function exports in `Rahmann04/mewmew` branch `costume-framework-analysis` were checked for standalone decompilation bodies of:

- `FUN_710089FF30` — ITEM.TBL consumer;
- `FUN_710089F310` — PLAYER.TBL consumer;
- `FUN_71008A7990`, `FUN_71008A7DB0`, `FUN_71008A7E50`, and `FUN_71008A7920` — resource open/readiness/read/release wrappers.

None of those exact function bodies is present in either candidate export. Their appearances as call targets in other pseudocode do not establish their ABI or implementation. The loader-to-ITEM.TBL-consumer dispatch is confirmed, but the consumer/parser body and table layout remain unavailable.

Detailed evidence and the exact source paths are recorded on the `analysis` branch:
`analysis/ghidra/run-10/extracted/RUN9-RUN10-ARTIFACT-COVERAGE-CHECK.md`.

## Current implementation boundary

Do not add a speculative ARM64 hook, ITEM.TBL rewrite, or resource-handle adapter. In particular:

- do not transplant PC fixed offsets or x64 hook signatures;
- do not treat unknown resource tokens as `FILE*`, Android file descriptors, or HLE file handles;
- do not claim the HLE resolver intercepts CRI internal opens;
- do not activate costume-local bind resolution until a verified equipped-item ID source exists.

The existing registry and global HLE bridge are retained without behavior changes. No source-code behavior change was justified by the newly checked artifacts.

## Verification state

- Existing Run 9/10 artifacts inspected; no Ghidra rerun.
- No build, test, or workflow was run.
- No workflow dispatch was triggered.
- No branch other than `analysis` and `development` was used or modified.

## Next gate

Continue searching only existing, authorized source artifacts for the ITEM.TBL consumer body, its direct callers, equipment-ID access, and the resource API implementations/lifecycle. If those artifacts do not exist, preserve the current safety boundary rather than inventing hooks.


## Targeted decompilation scope (2027-01-02)

The next reverse-engineering pass is intentionally narrowed to the ITEM.TBL parser rather than whole-binary extraction:

1. First target: `FUN_710089FF30` (3,500 bytes), reached from the already-extracted ITEM.TBL loader when mask bit 8 is set.
2. Then only its relevant direct callers/callees and data references for section-size/pointer arithmetic and equipped-item IDs.
3. Then the five table-loader wrappers needed to establish request, readiness, buffer, and cleanup semantics: `0x7100FC5190`, `0x7100FC5330`, `0x7100FC5340`, `0x7100FC5090`, and `0x7100FC5360`.
4. Equipment getter/setter and save/load functions are to be identified from proven field flow, not guessed by function names.
5. CRI asset wrappers are deferred to a separate phase; they are not needed to inspect ITEM.TBL parsing.

The complete function-by-function scope and extraction rules are recorded on the `analysis` branch at `analysis/ghidra/run-10/extracted/TARGETED-DECOMPILATION-SCOPE.md`.

### Execution blocker

The current `analysis` and `development` branches contain no source NSO/`main` executable or Ghidra project. The current GitHub connection can inspect and commit source files but cannot run Ghidra. The previously recorded executable is outside the two allowed branches, so it has not been used for this pass.

Actual decompilation is therefore not yet performed. To proceed without using another branch, the approximately 18.5 MB NSO/`main` executable or a Ghidra project containing it must be added to `analysis` or attached in the conversation. The 15 GB `all_useu.cpk` is not required. No source hook or ITEM.TBL mutation has been added without the parser body.

No build, test, workflow, or Ghidra run was performed.

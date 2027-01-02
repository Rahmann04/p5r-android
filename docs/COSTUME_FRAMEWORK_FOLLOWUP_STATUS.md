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

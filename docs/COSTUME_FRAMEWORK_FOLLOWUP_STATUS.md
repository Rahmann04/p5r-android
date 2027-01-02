# Costume Framework Android port — follow-up status

Date: 2027-01-02

Repository roles:
- Reverse engineering and Ghidra artifacts: `Rahmann04/mewmew`, branch `analysis`.
- Android implementation: `Rahmann04/p5r-android`, branch `development`.

Do not use `p5r-android/main` as an analysis workspace. Do not modify either repository's `main` branch.

## Existing Android implementation retained

The following implementation remains in `development`:

- native costume registry and mod-root scanner;
- global and costume-local bind path resolution APIs;
- callback registration from `game::after_init()`;
- read-only HLE `nn::fs::OpenFile` redirection for global bind replacements;
- resolver fallback handling and publication of existing mod roots.

The HLE bridge only intercepts requests that actually pass through `nn::fs::OpenFile`. It is not proven to replace CRI AddBind or the generic resource-open wrappers. Costume-local bind selection is not live because the equipped outfit ID has no verified ARM64 source.

## Run 11 findings from mewmew/analysis

Run 11 successfully exported a bounded decompilation, but its Ghidra log also reports that whole-program analysis timed out at 600 seconds. The exporter could not resolve `0x710089BF90`, the expected ITEM.TBL loader, and nevertheless emitted eight functions. The workflow's green conclusion therefore did not mean the analysis was complete.

The decompiled `FUN_710089FF30` at `0x710089FF30` establishes that the ITEM.TBL consumer:
- reads ten sequential length-prefixed sections;
- interprets each section length as big-endian;
- allocates/copies each payload;
- aligns the next section to 16 bytes;
- byte-swaps fields in records with strides 0x40, 0x30, 0x30, 0x0C, 0x2C, 0x30, 0x20, 0x18, 0x84, and 0x14 bytes.

The section semantic names and the location of the equipped costume ID are not yet known. No section can safely be treated as the costume/equipment table without tracing its readers and fields.

Run 11 also decompiled five nearby path/async state helpers. Their bodies do not establish that they are ITEM.TBL buffer wrappers; they must remain classified as generic helpers until the loader call graph proves otherwise.

Run 10's existing model path pipeline remains useful:
- `FUN_7100E22B30` formats character model paths, including `model/character/%04d/c%04d_%03d_%02d.GMD` for its type 1/2 cases.
- `FUN_7100E0F160` and `FUN_7100E0FA80` consume packed resource keys and use the path/resource-open pipeline.
- `FUN_7100E23100`, `FUN_7100E23180`, and `FUN_7100E05890` use generic open wrappers whose ABI and lifecycle are not yet proven.

These facts do not identify the live equipped outfit ID or prove that the generic CRI resource opens reach the Android HLE file-open path.

Detailed findings:
`Rahmann04/mewmew/analysis/results/run-11/ITEM-TBL-AND-COSTUME-TRACE.md` on branch `analysis`.

## Current implementation decision

No new runtime hook or ITEM.TBL mutation is added from Run 11. Doing so now would require guessing:
- which ITEM.TBL section contains costume records;
- which field is the active equipped outfit ID;
- where the game reads/writes/persists that ID;
- whether the generic resource-open wrapper is compatible with the HLE resolver.

The existing global HLE bridge remains unchanged. Do not activate costume-local bind resolution until the equipped ID source and the model-path flow are proven.

## Required remaining analysis

Continue only in `Rahmann04/mewmew`, branch `analysis`:

1. Resolve and decompile the ITEM.TBL loader at `0x710089BF90`; export its actual call edge into `FUN_710089FF30`.
2. Export xrefs to the ten section-pointer globals and identify only their real readers.
3. Trace relevant ITEM record fields to equipment getter/setter and save/load code.
4. Trace the active outfit/model ID into the character model path construction.
5. Complete generic resource open/read/close/seek/async semantics only if needed for the proven bind path.

The updated analysis workflow now uses the `analysis` branch, raises the Ghidra analysis timeout to 1,800 seconds, and fails if the required ITEM.TBL loader cannot be resolved. It has been committed but not executed in this session.

## Verification

- Run 11 artifacts and logs inspected.
- Run 11 decompilation is partial; Ghidra logged a 600-second analysis timeout.
- Updated selective Ghidra script and manual workflow committed to `mewmew/analysis`.
- No Android runtime code changed in this update.
- No build, test, or workflow was run from this session.

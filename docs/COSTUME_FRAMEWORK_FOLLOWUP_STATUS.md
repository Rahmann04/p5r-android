# Costume Framework Android port — follow-up status

Date: 2027-01-02

Repository roles:
- Reverse engineering and Ghidra artifacts: `Rahmann04/mewmew`, branch `analysis`.
- Android implementation: `Rahmann04/p5r-android`, branch `development`.

Do not use or modify either repository's `main` branch. Do not create another
analysis branch in the Android repository.

## Existing Android implementation retained

The following code remains in `development`:

- `costume_framework_core.*`: costume registry, built-in/mod ID allocation,
  metadata, model mapping, global/per-costume bind lookup and character asset
  profiles.
- `costume_framework_mods.*`: PC-style costume folder discovery, GMD model
  discovery, config/description parsing, named optional payloads, global bind,
  per-costume bind and character profile asset discovery.
- `costume_framework_runtime.*`: immutable registry snapshots and resolver
  facade.
- `game::after_init()`: mod-root scanner registration and a global bind
  resolver callback.
- `runtime/src/hle_fs.cpp`: read-only `nn::fs::OpenFile` redirection for
  requests that actually pass through this HLE implementation.

This is not yet a complete in-game Costume Framework port. The live callback
currently resolves global bind assets only. Costume-local bind selection has
no verified equipped-item ID source, and the generic CRI open wrappers have not
been proven to reach the HLE `nn::fs::OpenFile` path.

## Verified Run 14 findings

Run 14 on `mewmew/analysis` established:

- `0x710089BF90` is the multi-table asynchronous loading state machine.
- Its bit-8 resource path uses `battle/table/ITEM.TBL` at
  `0x71015AB27E`; the loaded buffer is passed to
  `FUN_710089FF30` at `0x710089FF30`.
- `FUN_710089FF30` is therefore confirmed as the ITEM.TBL parser. It reads
  ten length-prefixed sections, copies their payloads, aligns the next section
  to 16 bytes and byte-swaps records. The ten record strides are
  `0x40, 0x30, 0x30, 0x0C, 0x2C, 0x30, 0x20, 0x18, 0x84, 0x14`.
- The loader dispatches ten sibling table processors at
  `0x710089CAE0`, `0x710089CE40`, `0x710089D690`, `0x710089DBC0`,
  `0x710089ECA0`, `0x710089F310`, `0x710089FBF0`, `0x71008A0CE0`,
  `0x71008A28D0`, and `0x71008A2A60`.
- `FUN_7100E22B30` formats character model paths, including
  `model/character/%04d/c%04d_%03d_%02d.GMD` for its type 1/2 cases.
- `FUN_7100E0F160` and `FUN_7100E0FA80` are part of the model resource
  state-machine path.
- `FUN_7100E23100`, `FUN_7100E23180`, and `FUN_7100E05890` use generic
  resource-open wrappers `0x71008A7990` and `0x71008A79C0`. Their ABI,
  backend, handle lifetime and read/seek/close/async contract remain unproven.

Run 14 did not identify the ITEM record schema, equipped costume ID getter or
setter, save/load flow, or a proven CRI-to-HLE filesystem route. The success
status of Run 14 is not completion of the feature.

## Consolidated analysis prepared

The next manual workflow run is being consolidated in
`Rahmann04/mewmew`, branch `analysis`. It now targets:

1. ITEM.TBL loader, parser, ten sibling processors and table async helpers.
2. Model path formatter, resource state machines and descriptor builders.
3. Both generic open wrappers and up to three levels of direct callees.
4. Local references to all ten table globals and the known `Equip` string,
   collected after the target functions have been decoded.
5. A complete target inventory, call-edge report and unresolved-root report.

The bounded export is capped at 192 functions with an 8-second per-function
decompilation timeout. Whole-program Ghidra auto-analysis remains disabled;
global reverse-call and data-reference coverage is therefore not guaranteed.
The workflow timeout is 45 minutes. It is manual-only and has not been run
after these latest changes.

Detailed scope and completion gates:
`Rahmann04/mewmew/analysis/COSTUME_FRAMEWORK_IMPLEMENTATION_GATES.md`
on branch `analysis`.

## Implementation gate

Do not add an equipment hook, ITEM.TBL mutation, or CRI wrapper hook until the
analysis proves:

1. Which ITEM.TBL section and fields map a costume record to its item ID and
   character.
2. Where the currently equipped item ID is read, written and persisted.
3. How that ID reaches the model-path/resource selection.
4. Which filesystem/binder backend the generic wrappers use and the full
   resource handle lifecycle.
5. A compatible interception point and the priority semantics for costume
   local binds versus global binds.

After those facts are proven, implement only on
`Rahmann04/p5r-android`, branch `development`, and connect the existing
registry and Mod Manager flow to the verified runtime mechanism.

## Verification

- Run 14 artifact and decompilation inspected.
- Consolidated analysis script, workflow and scope documentation committed to
  `mewmew/analysis`.
- No workflow was dispatched.
- No Android runtime source code was changed in this update.
- No build or test was run.

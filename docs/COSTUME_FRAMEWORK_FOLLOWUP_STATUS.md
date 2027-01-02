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

## Implementation gate (adapter-based port supersedes the original gate)

The original gate correctly prohibited guessing native ABIs and unrelated memory
addresses, but it was too restrictive as a porting strategy. The implementation
now adapts PC framework behavior through known Android boundaries instead of
waiting for exact PC hook parity:

1. ITEM.TBL virtual rows are expanded after the known native parser.
2. Model path requests are adapted through the existing formatter hook.
3. Costume/global/profile file replacement uses the existing HLE file-handle
   lifecycle when requests reach `nn::fs::OpenFile`.
4. PC item-name/count, equipped-state, GAP ID, EMT/GAP and AddBind semantics are
   represented by native runtime adapters and registry rules.

The remaining native consumers must still be connected where their Android
callsites are known. Do not invent ARM64 offsets or function signatures merely
to make an adapter appear integrated. Keep all implementation on
`Rahmann04/p5r-android`, branch `development`, and preserve the Mod Manager
and user-visible mod-root flow.

## Verification

- Run 14 artifact and decompilation inspected.
- Consolidated analysis script, workflow and scope documentation committed to
  `mewmew/analysis`.
- No workflow was dispatched.
- No Android runtime source code was changed in this update.
- No build or test was run.


## Run 15 analysis result

Run 15 (workflow run 53297625605) completed successfully. Its artifact was inspected, not merely its green workflow status. It decompiled exactly 192 functions and reached the configured function cap. The log reports call depth 3, but exported call edges only demonstrate depth-1 and depth-2 additions; local xref candidates=0 and table-data-xrefs.tsv is empty. Therefore the run did not complete all intended depth-three coverage or identify global table readers/writers. One p-code warning occurred at 0x7101028D70 due to an unresolved constructor.

Confirmed from the artifact:
- The ITEM.TBL loader/parser relationship and ten raw section strides are confirmed as documented above. The semantic identity of the costume section and its record fields are still unknown.
- 0x7100E22B30 formats paths from a packed resource key. Resource state machines 0x7100DF2910 and 0x7100DF3B10 pass decoded key fields to it. This is not yet proof that the key is the equipped costume ID.
- 0x71008A7990 and 0x71008A79C0 normalize paths, derive a key, search or create linked resource entries, and delegate to further resource-manager helpers. They are not proven direct filesystem open functions, and no route to HLE nn::fs::OpenFile is established.
- Descriptor builders 0x7100E23100/0x7100E23180 use those wrappers after 0x7100E20150 and 0x7100E21260 fallback checks.

Updated gate status:
1. ITEM.TBL costume record schema and ID mapping — unresolved.
2. Live equipped-costume ID getter/setter and save/load flow — unresolved.
3. CRI backend, read/seek/release/async lifecycle, and safe interception point — partially traced, not proven.

The correct next step is manual, evidence-led tracing from the existing Run 15 artifact: inspect sibling table processors/consumers, trace the packed model key backward into equipment selection, and follow the manager helpers reached from both wrappers. Do not dispatch the same broad workflow unchanged and do not add speculative equipment or CRI hooks. Existing Android runtime code remains unchanged by this analysis.

Verification: Run 15 artifact and logs inspected; no Android build or test run; no runtime implementation change.


## Manual native interception candidate assessment (Run 15 artifact)

The existing Run 15 decompilation was re-read at the callsite level; no new Ghidra workflow was run.

### Candidate A — model path formatter: main+0xE22B30

0x7100E22B30 receives an output buffer and decoded resource-key fields, selects a format-string global by resource type, then writes the generated path through the game's sprintf function. Type 1 and type 2 share the character-model path format. It is called by 0x7100DF2910, 0x7100DF3B10, 0x7100E0F160, 0x7100E0FA80 and 0x7100AE0B50.

Assessment: this is the best narrow candidate to replace the *path-selection role* of a PC Costume Framework hook. A post-original hook could inspect the generated model path and rewrite only supported costume model assets. This does not yet replace CRI bind semantics: the 16-bit key is not proven to be the equipped costume ID, the output buffer contract must be validated, and the resource manager must accept the rewritten path.

### Candidate B — shared resource-entry lookup: main+0x8A7990 / main+0x8A79C0

Both wrappers normalize/copy the requested path, compute a byte-sum/hash-like key, search a global linked list by key plus normalized-path equality, increment the entry reference count on a hit, or allocate/link a new entry on a miss. The miss path calls manager helpers including 0x71008B71B0, 0x71008B7150 and 0x71008B7300.

Assessment: these are the strongest shared path-based interception candidates for broad resource replacement, but they are not proven OS/HLE opens. Their return value is an internal resource entry, not a known FILE*, Android fd, or HLE File. Do not replace that return value or bypass the manager until the helper chain and release/read/seek/async lifecycle are known.

### Candidate C — resource object path-to-entry transition: main+0xE05890

0x7100E05890 chooses a resource slot from the packed resource type, may generate a path through 0x7100E05FD0, calls 0x71008A7990 or 0x71008A79C0, and stores the returned entry at object offset 0x290. This is a narrower caller-side observation point than the broad model state machines, but its resource-object lifecycle is not fully recovered.

### Candidate ranking

1. 0x7100E22B30 — preferred first candidate for path rewriting.
2. 0x71008A7990 / 0x71008A79C0 — preferred shared resource-path interception layer once its manager contract is recovered.
3. 0x7100E05890 — useful targeted caller-side observation point.
4. 0x7100DF2910 / 0x7100DF3B10 — broad fallback points, not preferred for the first hook.

None is yet a safe drop-in replacement for the complete PC hook set. ITEM.TBL's costume section/record mapping, the live equipped-item ID and save/load flow, and the custom manager's backend/read/seek/release/async lifecycle remain unresolved. The Android ModFileResolver only intercepts read-only paths that actually reach HLE nn::fs::OpenFile; Run 15 does not prove these wrappers reach that path. No runtime hook or ABI adapter was added.


## Follow-up helper audit — Run 15 existing decompilation

Direct inspection of the helper bodies adds these confirmed roles:

- `0x71008B71B0`: computes a rolling hash from the path (multiplier `0x89`), scans entries with a `0x140` stride, checks state/hash and then full path equality with `strcmp`. A matching entry is passed to an indirect helper and returned. This is a path-keyed cache lookup; the indirect helper's exact acquire/reference contract remains unproven.
- `0x71008B7150`: moves an entry between doubly-linked manager lists and updates its state/count. This is lifecycle bookkeeping, not an open/read operation.
- `0x71008B7300`: invokes an indirect callback stored at object offset `0x88`. Its target is unknown, so it cannot yet be classified as release/close.
- `0x71008A7920`: increments an object field, posts a semaphore, and atomically increments a manager counter. This is async completion synchronization, not equipment state.

The ten ITEM.TBL processors remain semantically unnamed. They copy distinct sections to distinct global buffers and byte-swap fixed-stride records. No section is assigned as the costume table based only on stride or function size.

### Updated completion gates

1. **ITEM.TBL schema:** parser and ten section strides are known; costume section, record ID field, and character mapping remain unproven.
2. **Equipped costume:** packed resource-key decoding is known at the consumer side; its producer/writer, live equipped-item state, and save/load flow remain unproven.
3. **CRI/resource backend:** cache lookup and list ownership are clearer; actual backing open/read/seek/release and async callback contracts remain unproven.
4. **Android bridge:** no proof yet that this engine manager reaches HLE `nn::fs::OpenFile`; current ModFileResolver is not established as the CRI backend replacement.
5. **Safe hook:** formatter remains the narrowest model-path candidate, but key meaning, buffer contract, ABI, downstream path acceptance, and resource lifetime still need proof.

No speculative hook was added. No Android runtime source was changed, and no workflow/build/test was run.


## PC source correlation update

Compared Android's existing outfit table builder and registry against PC framework commit `b15e9df1a49bc1ca835c5612e8bf1069f97519c7`. The 2,846-entry, 0x20-byte virtual table, reserved IDs, 27 built-in sets, 256 mod sets, character flag order, and special Akechi entry match the PC source. The native ITEM.TBL parser `0x710089FF30` has a seventh 0x20-stride section at globals `0x71022AB5B0` / `0x71022AB4F8`; PC's base outfit section is 9,152 bytes (286 records). This is a strong structural candidate, not proof until the Switch section count and consumers are confirmed. See [COSTUME_FRAMEWORK_PC_TO_SWITCH_MAP.md](COSTUME_FRAMEWORK_PC_TO_SWITCH_MAP.md).

The PC runtime hook replaces the outfit section during ITEM.TBL parsing. The native parser is therefore the relevant table-injection candidate. The native model formatter `0x7100E22B30` is not a direct semantic match for PC LoadAsset. Equipped item GET/SET/save-load, item-name/count consumers, and the CRI backend remain open. No speculative hook or runtime source change was made.


## Implementation continuation — selected profile asset routing

The earlier global-only HLE callback has been extended on `development`:

- `c2b1bfc58010a3164d5b95721df68c416fe5ca20`: declares the combined runtime resolver.
- `24873b1a4e270a790487dd0caec3eba812904c3f`: resolves global binds first, then the currently selected character asset profiles.
- `b60b3ba25a9a44e9180b91e77690fcf4b7bd9831`: connects the combined resolver to the read-only RomFS HLE callback.
- `f5371df37b0268abfcd26cf1c02c2818809733dc`: adds runtime test coverage for profile routing, global-bind precedence, and ambiguous profile-path collisions.

Profile routing is conservative: if two selected character profiles claim the same virtual path but point to different host files, it returns no replacement and preserves the game's original asset. The existing Mod Manager profile selectors and `P5R_COSTUME_ASSETS_<CHARACTER>` config keys already provide the persistent selection UI.

This still does not implement PC CRI `AddBind`: the callback is consulted only for read-only paths that reach HLE `nn::fs::OpenFile`. The native CRI resource wrappers have not been proven to reach that function. Per-costume bind selection also still lacks a verified live equipped-item ID.

No build, test execution, workflow dispatch, or in-game validation was performed. The new test source is committed but unexecuted.


## Source-only implementation continuation — explicit equipped-costume resolver

A further Android adapter was added without introducing a guessed native hook or
requesting another decompilation:

- `resolve_costume_runtime_asset(character, equipped_item_id, virtual_path)`
  now provides a single-snapshot path resolver for a caller that already has the
  equipped item ID.
- It first normalizes invalid/disabled costume IDs with the existing
  PC-compatible `Registry::resolve_equipped` fallback.
- It then applies PC-style costume-local bind precedence over global bind files.
- If neither bind map contains the path, it checks the selected character asset
  profile, matching the responsibility of PC `CharacterAssetsHook`.
- Invalid character values are rejected.

Regression assertions were added for local-over-global priority, global fallback,
character-profile routing, invalid-ID fallback and invalid-character rejection.
These assertions are source changes only; they have not been executed.

This adapter closes a reusable runtime-resolution gap, but it does not itself
discover the live equipped item ID or install a native model/CRI hook. The live
hook and backend lifecycle remain unverified. No build, test, workflow or
decompilation was run.


## Equipped model and optional payload adapters

The runtime facade now also exposes two PC-semantics adapters:

- `resolve_equipped_model(character, equipped_item_id)` validates the character,
  normalizes an invalid/disabled item ID using the registry's PC-compatible
  fallback, verifies that the resolved record belongs to that character, and
  returns the model's virtual/host path pair.
- `resolve_equipped_asset(character, equipped_item_id, asset_name)` applies the
  same ID and character validation before resolving optional costume payloads
  such as weapon GMDs, cut-ins, GUI assets and BCD files.

Regression assertions cover a mod outfit model, invalid character rejection and
fallback behavior. These are not native hooks: the game must still supply its
live equipped item ID and redirect the engine's model/resource request to these
adapters. No such ABI was inferred or patched here.


Test expectation correction: invalid equipped IDs fall back to the first active costume when no explicit default is configured. In this fixture that is the registered Joker mod outfit, so both model and local-bind resolution correctly target that mod outfit rather than the built-in default/global bind.


## Native model path redirection integration — superseded

The initial hook implementation treated one formatter field as a costume ID and
was replaced after correlating the native packed resource key with the PC
`LoadAsset` argument contract. The current implementation is documented in
"Native costume and weapon GMD path adaptation" below.



## Equipped-context bind routing

The native model-path hook now publishes a validated outfit ID into a per-character
runtime slot. The filesystem resolver consults these observed IDs when resolving
costume-local bind paths, then falls back to global binds and selected character
profiles. This connects the existing costume-local bind registry to the HLE loose-file
open path without reading guessed save-data addresses from an unrelated thread.

This is an observed runtime context, not a verified game save/equipment getter:
the model formatter's 16-bit field is still assumed to be the item ID. The ID is
published only after the registry confirms the exact character and active record.
The model-path hook also writes through the emulator guest-memory accessor rather
than treating a guest address as a host pointer.


## Costume-local versus global bind precedence

The runtime now distinguishes costume-local bind lookup from global bind fallback.
This prevents another character's global bind from making a valid costume-local
mapping appear ambiguous. The loose-file resolver also supports exact basename
matching for the framework's named optional payloads (cut-ins, portraits, BCDs,
weapons and music files), while rejecting conflicting matches across simultaneously
observed equipped costumes.

This is a best-effort filesystem bridge. Assets that the game loads through in-memory
CRI bind APIs or non-file callbacks still require native consumers; this change does
not claim those APIs have been intercepted.


## Equipped-context concurrency correction

Observed equipped IDs are stored as atomics and read with acquire/release ordering.
The native model formatter and HLE filesystem may execute on different emulation
threads; a plain shared integer array would have introduced a C++ data race.


## PC item/equipment behavior adapters

Ported the PC ItemNameHook and ItemCountHook semantics into the native registry facade:
- Mod costume names prefer the explicit config name, then the registered display name.
- Built-in costumes without an override preserve the game's original NAME.TBL result.
- Invalid outfit IDs return the PC framework's fallback label.
- Active costumes report count 1, inactive/invalid outfit IDs report 0, and non-outfit inventory counts pass through.
- Costume item count writes are suppressed while ordinary items remain writable.

Added a save-load normalization adapter that applies the registry's valid/default costume fallback
and publishes the normalized ID for subsequent model and asset requests. The native model-path
bridge now considers built-in outfit IDs and registered mod IDs, including the reserved Akechi
Dark Suit entry, instead of only the mod-ID range.

These are source-level compatibility adapters. The game does not yet call the item-name/count
adapters through independently identified native entry points, and the model formatter's
16-bit field is still used as the equipped-item context. In-game validation is required.


## EMT/GAP compatibility adapter

Added the PC EmtGapHook rule as a native runtime adapter: Morgana's active mod
costume resolves to EMT/GAP model slot 51; all other characters, built-in outfits,
and inactive/invalid mod outfits preserve the original model ID. The adapter reads
the same validated equipped-costume state used by the asset resolver.


## CRI file-handle adaptation

Costume Framework's PC AddBind redirection is adapted at the Android RomFS open boundary.
A matching replacement is opened as a normal runtime File handle; the existing HLE
GetFileSize, positional ReadFile/ReadFileOut, and CloseFile implementations then service
the consumer without a second CRI-specific handle implementation. Model bind matching
now canonicalizes case and path separators, matching the PC framework's Windows-path
behavior. This covers CRI consumers that ultimately use the game's nn::fs RomFS API;
it does not claim to intercept a separate CRI backend that bypasses nn::fs.


## PC AddBind resolution completion

The character-scoped runtime resolver now follows the full PC registration order:
costume-local bind files, named optional costume payloads, global bind files, then
the selected character asset profile. This closes the earlier gap where the explicit
character adapter skipped global binds and named files. The runtime fixture now places
config.yaml and named assets in the PC-compatible per-costume directory and verifies
profile-dependent costume activation.


## Equipped-state adapter and rescan safety

Added a single PC-style equipped-item setter adapter that validates requested IDs,
publishes the resulting equipped context, and is reused by save-load normalization.
When the mod registry is rebuilt, previously observed IDs are revalidated against the
new snapshot so a removed/reassigned mod slot cannot accidentally resolve to another
costume. This keeps the filesystem and EMT/GAP adapters consistent across mod rescans.


## GAP outfit-ID adaptation

Ported the PC EquippedItemHook's GAP-safe synthetic outfit-ID mapping into the Android
runtime. Active mod outfits are mapped into the four reserved scratch sets (28-31),
the mapping is stable while the same outfit remains selected, and a new outfit rotates
to another scratch set when the next computed ID would collide. Invalid, inactive,
built-in, or wrong-character IDs return the original-hook sentinel (zero). This is a
reusable native adapter; the current Android model formatter does not expose a proven
GAP getter callsite, so this change does not claim the engine now invokes it.


## PC outfit-range parity correction

Separated the PC framework's broad outfit-ID predicate (0x7000..0x7FFF) from the
actual expanded ITEM.TBL row range (0x7000..0x7B1D). This matters for reserved or
invalid IDs above the table: PC treats them as outfits, returns the fallback label,
forces their count to zero, and suppresses inventory writes. The native table
registration and model-path hook remain restricted to IDs with actual virtual rows,
so the wider compatibility range cannot cause an out-of-bounds table/model lookup.


## Current implementation snapshot

Latest adapter additions:
- PC GAP-safe synthetic outfit IDs use four rotating scratch sets.
- PC's full outfit predicate (0x7000..0x7FFF) is distinct from the actual
  virtual ITEM.TBL row range (0x7000..0x7B1D).
- All observed equipped-state reads use acquire semantics.
- Model path matching is case-insensitive and normalizes slash direction.

Still not complete as in-game integrations:
- Item-name and item-count adapters are not yet called by the game's native
  inventory consumers.
- The runtime equipped-state setter is not wired to a verified game SET_EQUIP
  or save-load consumer.
- GAP synthetic-ID and Morgana EMT model-ID rules are now wired into the
  three audited native GAP/EMT path formatters. Direct save/equipment mutation
  remains separate from this path-level fallback.
- PC BGME/BattleThemes and description-BMD integrations have no equivalent
  Android consumer connected here.
- The CRI bridge is effective only for requests that reach the HLE RomFS
  OpenFile path; a bypassing CRI manager remains outside this bridge.

These are explicit integration gaps, not reasons to request another decompilation
or to describe source adapters as completed in-game features.


## Registry-backed ITEM.TBL availability

The expanded 2,846-row outfit table now derives each row's equippable character bit from the immutable runtime registry at parse time. Built-in costumes disabled for a character and unregistered/unused mod slots receive a zero mask; registered enabled mod costumes receive only their owning character's mask. This follows the PC framework's active costume registry rather than exposing all 2,560 reserved mod rows as apparently equippable. The 32-byte row layout, 286-row base guard, native heap allocation and original-buffer retention are unchanged.

This is a targeted correctness improvement to the ITEM.TBL adapter. It does not claim that native item-name/count, equipment setter/save-load, GAP/EMT or CRI backend consumers have been integrated.


## ITEM.TBL refresh on mod-root rescan

The HLE filesystem's MountRom path rescans mod roots, releases its filesystem lock,
and then invokes the registered ModRootsCallback on the guest thread. The initial
costume callback registration also immediately publishes roots already scanned.
This establishes an existing runtime boundary for rebuilding the expanded
outfit table without inventing a new native entry point.

The ITEM.TBL integration now rebuilds the 2,846-row table from the newly published
immutable registry after a later mod-root scan. It allocates and fills a replacement
with the game's allocator, then swaps the table pointer/count globals only after
the replacement is complete. The previous expanded allocation is retained because
its native release site remains unmapped. The parser hook also tolerates a genuine
subsequent parser invocation rather than treating the first successful expansion
as a permanent one-shot.

This addresses stale inventory availability after mod rescans. It does not solve
native item-name/count consumers, equipment setter/save-load, GAP/EMT consumers,
or the CRI backend path.


Repeated mod-root scans now compare the rebuilt virtual outfit records against
the currently installed expanded table before allocating. If all 2,846 records
are identical, the existing game-heap table is retained. This avoids accumulating
another 90 KiB allocation for scans that did not change costume availability.
Changed tables still use copy-then-swap because the native table reader lifetime
and release site are not established.


## Canonical equipped-state publication

The runtime publication boundary now normalizes every equipped costume ID against
the current immutable registry before storing it. Invalid, disabled, removed, or
cross-character IDs therefore cannot enter the observed equipped-state cache through
a future adapter that calls the publisher directly. The runtime test source covers
invalid and cross-character publication. This strengthens the shared adapter
invariant; it does not claim that the native SET_EQUIP/save-load consumers are hooked.


## Native model-path equipment context — superseded

The earlier path-identity approach was insufficient because the generated native
model path does not equal the PC costume-relative GMD bind path. It has been
superseded by the native argument adaptation documented below. Do not treat the
earlier path-identity observation as the current implementation.



## Native costume and weapon GMD path adaptation

The previous path-identity observation was insufficient: the game's generated
character-model path is not the PC framework's relative costume GMD bind path.
The native formatter's arguments are now adapted using the PC source's actual
mapping. PC `GetCostumeModelId` returns `outfitSet + 150`; the Switch resource
key passes the character ID and this model ID separately to
`main+0xE22B30`. For resource types 1/2, the Android hook derives the item ID
from that pair, normalizes unavailable IDs through the registry fallback,
publishes the resulting equipped context, and replaces the generated path with
the registered costume-relative GMD path when a custom model exists.

The same formatter hook now ports PC weapon GMD selection for resource type 14.
It decodes the character using the PC `modelId / 100 % 10 + 1` rule and maps
weapon types 0..5 to the six PC named weapon payloads. The registry now retains
each named payload's CRI-relative path as well as its host path, allowing the
hook to return the same relative path that PC `AddBind` registers. Exact
virtual-path lookup in the runtime resolver then maps that path to its host file.

This is a real source-level integration at the known Switch model-path boundary,
not a claim that every CRI backend uses HLE `nn::fs::OpenFile`. The resource
manager's downstream open/read/async lifetime is still not proven to route
through HLE. Native item-name/count, direct SET_EQUIP/save-load mutation,
GAP/EMT consumers, character BCD/cutin hooks, music, and BMD descriptions remain
separate integration tasks.


## Native GAP/EMT model-ID adaptation

The PC source has two related rules: mod outfits are converted to a rotating
scratch outfit set (28–31) before GAP model selection, and Morgana's mod outfit
uses EMT/GAP model slot 51. The Android runtime now combines these rules in
`resolve_gap_model_id`. The three audited Switch GAP/EMT path builders at
`main+0xE05FD0`, `main+0xE05ED0`, and `main+0xE060D0` are hooked at their
known four-argument path-formatting boundary. Their packed resource key supplies
the character ID; when that character has a published active mod outfit, the
hook substitutes the equivalent PC-safe model ID before the original formatter
builds the path. All non-mod outfits and unrecognized characters preserve the
original argument.

This connects the existing GAP synthetic-ID and Morgana EMT adapters to native
path construction. It does not write a new equipped item into save data; the
equipped context is derived from the costume model request. The hooks also do
not establish the separate CRI backend's open/read/release/async route.


## CRI AddBind backend — native CPK overlay

Loose Costume Framework assets are now collected during the same mod-root scan
that builds the immutable registry. The runtime writes one uncompressed,
CRI-compatible CPK overlay under the selected user data root at
`costume_framework/CostumeFramework.cpk`. Its TOC contains the same
costume-relative GMD, named payload, per-costume bind, global bind and selected
character-profile paths used by the PC framework. Path conflicts follow the
runtime precedence: selected profiles, global binds, costume-local binds,
named payloads, then model GMDs; higher-priority entries replace lower-priority
entries in the generated TOC.

The existing multi-CPK hook binds this overlay before regular mod PATCH1.CPK
archives, so CRI resolves the returned PC-style paths through its native CPK
binder and retains the game's own file-handle, read, close and async lifecycle.
The source mod folders and CPKs are not modified. The generated archive is
rebuilt as one file via a temporary sibling file and atomic rename; the temporary
file is removed on failure. If the game has no PATCH1.CPK, the binder seed is
selected from the highest-priority mod archive, or from the generated overlay if
no mod CPK exists. The binder now skips that exact seed path instead of
incorrectly skipping the first (highest-priority) entry.

This replaces the earlier assumption that every CRI request must pass through
HLE `nn::fs::OpenFile`. The HLE loose-file resolver remains as a fallback, but
the primary CRI bind route is now the native multi-CPK binder. In-game
verification is still required for P5R's CPK parser acceptance and exact path
normalization; no build or workflow was run for this change.


## Run 9 native consumer findings — item names and cut-in

The Run 9 artifacts on `Rahmann04/mewmew/analysis` contain useful
string-reference and decompilation evidence that was not included in the Run 15
summary:

- `main+0x88BFA0` (`FUN_710088bfa0`, 884 bytes) is called with an item ID by
  `FUN_7100687430` and `FUN_710067BAF0`. Both callers consume its return as
  a C string (one copies it with `strlen/memcpy`, the other passes it to the
  text renderer). This is the native item-name lookup used by inventory UI.
- `main+0x88BFC0` is a separate boolean predicate used by
  `FUN_7100771110`; it is not proven to be the numeric item-count getter.
- `FUN_7100771110` enumerates inventory records. It obtains an item record
  through `FUN_7100869920`, reads the item ID from record word 1 and the
  stored quantity from word 3, and uses `FUN_710088BFC0` as a filter.
- `FUN_7100558260` is the cut-in resource state machine. It loads
  `battle/cutin/bct_p_summon*.GMD` and constructs
  `battle/cutin/bct_p_bc%04d.dds` paths. The decompilation does not establish
  a character ID in its arguments, so it is not yet safe to apply a
  character-specific costume redirect at this function alone.
- `FUN_71007C1FB4` and `FUN_71007D3700` initialize the Equip and ItemList
  UI components; they are UI constructors, not equipped-item setters.
- `FUN_7100688FE0` and `FUN_710064EE30` are additional dynamic BCD/event
  resource paths. Their state data does not yet establish the PC framework's
  Futaba/Goodbye character selection contract.

### Item-name integration

The Android hook is now installed at `main+0x88BFA0`. It calls the existing
registry adapter and returns a stable, process-lifetime C string for custom
names and the framework's unused-outfit fallback label. Built-in outfits
without an override and all ordinary items still call the original native
NAME.TBL lookup. The string cache is mutex-protected because inventory UI
resource requests may execute on different emulation threads.

This is a source-level integration based on the Run 9 caller ABI and existing
registry behavior. It has not been compiled or verified in-game.

### Remaining evidence gaps

The numeric item-count read/write path, the live equipped-item getter/setter
and save/load consumers, character-aware cut-in/GUI/BCD redirection, music
activation, and description BMD consumer remain separate tasks. Do not treat
the Equip/ItemList UI constructors or the boolean item predicate as proof of
those missing APIs.


## Native cut-in asset redirection

Run 9 identifies `FUN_7100558260` (`main+0x558260`) as the player cut-in
state machine. Its state pointer is at `manager+0x48`; the player/enemy
discriminator is at `state+0x30`, and the battle-character ID is at
`state+0x32`. For the player branch it builds
`battle/cutin/bct_p_bc%04d.dds` and passes that path to
`FUN_7100FB4710` (`main+0xFB4710`), whose first argument is the path buffer.

The Android port now scopes that character ID in thread-local state while the
original cut-in state machine executes. The path-loader hook only redirects
player cut-in DDS requests made inside that scope. It resolves the equipped
character's PC-compatible `battle_cutin.dds` named payload and replaces the
path with the costume-relative virtual path already present in the generated
CRI overlay CPK. Enemy cut-ins and all unrelated file requests retain their
original paths. The path buffer is read/written through guest-memory accessors,
and replacement is rejected if it would exceed the original 1 KiB buffer.

This adapts the PC `CharacterAssetsHook` Cutin behavior at a concrete ARM64
path-loader boundary. Run 9 also identifies `FUN_71005BE16C` as the native
battle-skill portrait loader: it builds
`battle/gui/bksk_p_bc%04d.dds` (and the `_01` variant) from each party
character ID, then calls the same `FUN_7100FB4710` path loader. The Android
hook parses that ID from the path and redirects the request to the equipped
character's PC `aoa_portrait.dds` payload. This covers the character GUI
portrait path without guessing a separate native getter.

The cut-in and GUI redirects have not been compiled or validated in-game.
Futaba Skill/Goodbye BCD, music, and description BMD integrations remain
separate.

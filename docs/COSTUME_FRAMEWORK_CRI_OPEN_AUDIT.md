# P5R Costume Framework — CRI resource-open audit (Run 10)

Date: 2027-01-02  
Target: Persona 5 Royal Switch 1.0.0, Build ID `708BCACA873EA32B`  
Evidence source: committed `analysis/ghidra/run-10/costume-target-functions.txt`, `costume-target-xrefs.tsv`, and `candidate-functions.part-01..08.txt`. No new Ghidra analysis was run for this audit.

## Confirmed call paths

### Generic resource descriptor path

The exported decompilation of `FUN_7100e23100` (`main+0xE23100`) shows:

1. Allocate a `0x28`-byte object using `thunk_FUN_7100fc6060(1, 0x28)`.
2. Call `FUN_7100e20150(path, object+0x10, object+0x18, object+0x20)`.
3. If that reports failure, call `FUN_7100e21260(path, object+0x18, object+0x20)` and store its integer result at object+0x08.
4. If the second call also reports zero, call `FUN_71008a7990(path, 0)` and store the returned value at object+0x00.

`FUN_7100e23180` (`main+0xE23180`) has the same allocation and helper sequence, but its fallback is `FUN_71008a79c0(path, 0)`.

These functions are called from resource state machines including `FUN_7100df2910` and `FUN_7100df3b10`, with direct callsites listed in `costume-target-xrefs.tsv`. The state machines build GMD/GAP paths and use the descriptor builders during asset loading.

### Direct open path

The exported `FUN_7100e05890` calls `thunk_FUN_71008a7990(path, 0)` or `thunk_FUN_71008a79c0(path, 0)` depending on flags in its resource object, then stores the returned value in element `param_1[0x52]` (byte offset `0x290`) of that object.

This is direct evidence that both wrappers are used as generic path-open operations by the resource subsystem. It is not evidence that they route through `nn::fs::OpenFile`, nor that the returned value is a POSIX/CRI handle with any particular lifetime contract.

### Broader usage

The candidate-function exports also show `FUN_71008a7990(path, 0)` used for unrelated resource types, including battle message BMD files, field BF files, map FTD files, and minigame assets. This supports classifying it as a shared resource-open wrapper rather than a costume-specific function.

## What remains unknown

The current artifacts do not establish:

- the implementation or exact ABI of `FUN_71008a7990` and `FUN_71008a79c0`;
- whether either wrapper reaches `nn::fs::OpenFile`, a CRI binder, or a separate file backend;
- the meaning of the second argument (`0`) or the difference between the two wrappers;
- the contract and output ownership of `FUN_7100e20150` and `FUN_7100e21260`;
- the resource descriptor's full field layout and ownership;
- the matching close/release path, asynchronous completion behavior, and error semantics;
- whether a host-file replacement can preserve the game's expected handle, seek, read, async, and lifetime semantics.

The target-function export contains the caller bodies above, but does not contain a decompilation of the two open-wrapper bodies or a complete xref/close-path trace. Searching the existing eight candidate export parts confirms references to `0x71008A7990`, but does not supply the missing implementation contract for `0x71008A79C0`.

## Consequence for the Android port

Do not hook `main+0x8A7990` or `main+0x8A79C0` based on the current evidence. In particular, do not replace their return values with `FILE*`, Android file descriptors, or HLE file handles: none of those types is proven compatible.

The existing Android `ModFileResolver` bridge remains valid only for read-only requests that actually pass through the HLE `nn::fs::OpenFile` implementation. It is not a substitute for CRI loose-file binding and does not prove that the resource-open wrappers above are intercepted.

The safe next implementation gate is to obtain, from already available source or existing analysis artifacts, all of the following before writing an adapter:

1. wrapper bodies and their direct callees;
2. the matching close/release and read/seek operations;
3. caller-side ownership and async completion rules;
4. proof of the filesystem backend reached by each wrapper;
5. a compatible interception point whose path namespace and priority semantics match the PC framework's CRI bind behavior.

Until those facts are available, continue improving isolated registry, metadata, and validation code, but leave live CRI redirection and costume-local selection inactive.

## Status

- [x] Confirmed the descriptor-builder fallback chain for `0xE23100` and `0xE23180`.
- [x] Confirmed a direct caller of both open wrappers in `0xE05890`.
- [x] Confirmed broader non-costume usage of `0x8A7990`.
- [ ] Open-wrapper implementation and ABI.
- [ ] Close/read/seek/async ownership contract.
- [ ] Proof of HLE/CRI backend relationship.
- [ ] Safe ARM64 loose-file adapter.
- [ ] In-game costume model replacement test.


## Run 15 wrapper-body follow-up

Run 15 decompiled both wrapper bodies and their bounded direct callees. The decompilation shows path normalization/copying, a helper transformation at 0x71008A80C0, a byte-sum/hash-like key calculation, and lookup in a global linked collection. Existing entries are matched using both the key and normalized path, then have a reference counter incremented. Missing entries are allocated and linked, with the original request argument, normalized path, key, and state fields stored in the new entry. The miss path invokes additional manager helpers including 0x71008B71B0, 0x71008B7150, and 0x71008B7300.

This changes the interpretation of the wrappers: 0x71008A7990 and 0x71008A79C0 are not proven direct OS/HLE file-open functions. Their visible bodies are path-keyed resource-entry lookup/registration layers that delegate acquisition to a further manager. Descriptor builders 0x7100E23100 and 0x7100E23180 call 0x7100E20150 and 0x7100E21260 before falling back to these wrappers. Resource state machines supply generated asset paths.

The remaining backend boundary is still unresolved: follow the manager helpers and their deeper callees to identify the actual CRI binder/filesystem operation, returned resource object contract, matching release path, read/seek operations, and async completion/ownership. Run 15 reached its 192-function cap; although its log states call depth 3, the exported call graph contains only depth-1 and depth-2 discoveries, so it cannot be treated as a complete trace. Its table-data-xrefs.tsv is empty. Do not hook these wrappers or substitute FILE*, Android descriptors, or HLE File handles based on the current evidence.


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

The direct helper bodies clarify the manager's responsibilities:

- `0x71008B71B0` computes a rolling path hash (multiplier `0x89`), walks resource entries at a `0x140` stride, checks stored state and hash, then confirms the full path with `strcmp`. On a match it calls an indirect entry helper and returns the internal entry pointer. This is path-keyed cache lookup with collision checking, not an OS file open.
- `0x71008B7150` marks an entry's state, unlinks it from its current doubly-linked list, inserts it into the manager-owned list, and updates the list count. This is resource lifecycle bookkeeping.
- `0x71008B7300` calls an object callback at offset `0x88`; the target and semantics are unknown. It cannot safely be called a close/release function yet.
- `0x71008A7920` increments a 16-bit object field at offset `0x8e`, posts a semaphore, and atomically increments a manager counter. This is asynchronous completion/synchronization, not an equipped-costume accessor.

This makes the earlier warning stronger: `0x71008A7990` / `0x71008A79C0` return manager-owned resource entries. Replacing those pointers with Android descriptors, HLE File objects, or host paths would break the engine's observed cache/reference/list ownership. A safe adapter must preserve the engine entry and redirect the actual backing-resource operation at a proven backend boundary.

The ITEM.TBL sibling processors were reviewed as a group. They copy different sections into different global buffers and byte-swap fixed-stride records. The available export still does not name those sections or show a consumer that maps one to costume IDs. Record stride or processor size alone is insufficient to identify the costume table.

### Current status

- **Confirmed:** path hash + full-string cache lookup; manager list transfer; asynchronous completion signal; model path formatter candidate.
- **Not confirmed:** backend open/read/seek/release implementation; callback target at object offset `0x88`; costume table identity/schema; equipped item ID source/writer; save/load propagation; route from this manager to `nn::fs::OpenFile`.
- **Implementation decision:** no native hook was added. Existing `ModFileResolver` remains useful only for requests proven to pass through HLE `nn::fs::OpenFile`; it is not yet a verified replacement for the PC CRI bind hook.

No runtime code, build, test, or workflow was changed/run during this audit.


## PC framework source correlation

Compared the PC source implementation at `T-PoseRatkechi/P5R.CostumeFramework` commit `b15e9df1a49bc1ca835c5612e8bf1069f97519c7` against the Switch Run 15 artifact. The PC virtual outfit data is 2,846 x 0x20-byte entries. Switch `0x710089FF30` parses a seventh 0x20-stride ITEM.TBL section at `0x71022AB5B0` / `0x71022AB4F8`; PC source says the original outfit section is 9,152 bytes (286 records). This is a high-confidence structural candidate, not a confirmed semantic mapping because the Switch count and consumers were not exported. Full comparison: [COSTUME_FRAMEWORK_PC_TO_SWITCH_MAP.md](COSTUME_FRAMEWORK_PC_TO_SWITCH_MAP.md).

The PC VirtualOutfitsHook changes the section pointer and size during table parsing. The native parser is the relevant table-injection candidate; `0x7100E22B30` is only a lower-level path formatter and is not established as a semantic/ABI match for PC LoadAsset. Native equipment GET/SET/save-load and CRI backend lifecycle remain unresolved. No runtime hook was added.


## Updated result: Costume Framework CRI route

The earlier audit concluded that the loose-file callback only covered HLE
`nn::fs::OpenFile` and did not establish a CRI backend route. The fork's native
CRI CPK binder was then used as the missing integration point: mod scanning
now builds a CRI-compatible overlay CPK from Costume Framework AddBind assets,
and the multi-CPK hook binds it ahead of ordinary mod CPKs. The game's native
binder therefore owns the file lookup and handle lifecycle; the implementation
does not fabricate CRI file handles.

Remaining validation is limited to confirming the generated CPK is accepted by
the P5R runtime and that the native path normalizer resolves the emitted
costume-relative names exactly as expected.

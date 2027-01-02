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

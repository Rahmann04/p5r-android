# Selective MAIN executable decompilation extraction

Source repository: https://github.com/Rahmann04/mewmew  
Source branch: `costume-framework-analysis`  
Source commit: `c80df0c4e31830767752b80a0dea0fe0ecaadd87`  
Executable: Persona 5 Royal Switch `main`, Build ID `708BCACA873EA32B`  
Extraction date: 2027-01-02

## Scope

This extraction copies the curated Run 10 decompilation export `costume-target-functions.txt` and its xref table from the source repository. The export contains forced decompilations of costume-relevant seed functions and their direct callers, rather than the entire 4.8 MB broad candidate export or an indiscriminate dump of unrelated executable code.

The extraction is intended to support these implementation areas:

1. GMD/GAP path construction and character asset loading.
2. Resource descriptor creation and resource-open wrapper callsites.
3. CRI/CPK archive mounting and file-system path handling.
4. Costume-related model, named asset, and animation resource consumers.
5. Further tracing of ITEM.TBL and equipment/save-load consumers where the current xref coverage permits.

## Important limitation

The source repository does **not** contain the raw executable `main` NSO in this branch tree. It contains Ghidra-generated decompilation and metadata. Therefore this is a selective extraction of existing decompiled code and cross-reference evidence, not extraction of the original executable binary, and not a new Ghidra run.

The selected decompilation is not automatically portable C/C++ source. Ghidra pseudocode contains unresolved types, guessed names, and target-specific addresses/ABI. Treat it as reverse-engineering evidence only. Do not directly compile it or infer hook signatures without corroborating callsite and data-layout evidence.

## Provenance

The extracted files are copied without intentional edits from the source branch commit above. Their upstream blob SHAs:
- `costume-target-functions.txt`: `e0d500f1e561fae4ca812308bbac708b9c363114`
- `costume-target-xrefs.tsv`: `ba6758ac05bce1b7b2873eb38539b1f5bce265c1`

The broader `candidate-functions.txt` (4,819,604 bytes; 330 decompiled functions) is intentionally not copied wholesale. The curated target export is the narrower starting point. Additional functions should be added by evidence-driven dependency expansion: callers, callees, data references, close/read/seek paths, and equipment/table consumers directly required by the port.

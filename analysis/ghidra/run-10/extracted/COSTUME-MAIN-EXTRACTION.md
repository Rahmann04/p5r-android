# Selective MAIN executable decompilation extraction

Source repository: https://github.com/Rahmann04/mewmew  
Source branch: `costume-framework-analysis`  
Source commit: `c80df0c4e31830767752b80a0dea0fe0ecaadd87`  
Extraction date: 2027-01-02

## Scope

This extraction copies the curated Run 10 decompilation export `costume-target-functions.txt` and its xref table from the source repository. It also preserves the Run 10 function index and referenced-string map so that additional dependencies can be selected by address and evidence.

The selection is for:
1. GMD/GAP path construction and character asset loading.
2. Resource descriptor creation and resource-open wrapper callsites.
3. CRI/CPK archive mounting and file-system path handling.
4. Costume-related model, named asset, and animation resource consumers.
5. ITEM.TBL and equipment/save-load consumers where the current function/xref data permits.

## Binary provenance

The source branch contains the original executable at repository root as `main` (NSO, 18,485,522 bytes). Its SHA-256 and source revision are recorded in `MAIN-BINARY-PROVENANCE.md`. The raw binary is not duplicated into this Android repository; only the selectively relevant decompilation and metadata are copied.

## Limits

This is an extraction of existing Ghidra decompilation, not a new Ghidra run. The pseudocode is evidence, not directly portable C/C++. Types, ABI, object layouts, ownership, and call contracts must be corroborated before implementing hooks. The broad `candidate-functions.txt` (4,819,604 bytes; 330 functions) is intentionally not copied wholesale. The curated target export is the narrower base for dependency expansion.

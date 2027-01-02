# Resource-open lifecycle dependency expansion (Run 10)

Source: `Rahmann04/mewmew`, branch `costume-framework-analysis`, commit `c80df0c4e31830767752b80a0dea0fe0ecaadd87`.

This part expands the original 18-function curated seed using functions already present in the source repository's existing 330-function Run 10 candidate export. No Ghidra run was performed.

## Newly extracted functions

| Address | Function | Why selected |
|---|---|---|
| `0x7100B3B3C0` | `FUN_7100b3b3c0` | Large field/resource state machine; relevant string `model/character/%04d/field/af%04d_%03d.GAP`; callsites use the file-open/readiness/release family. |
| `0x7100BA9970` | `FUN_7100ba9970` | Resource state machine that polls `FUN_71008a7db0` for several stored handles and invokes `FUN_71008a7ef0` for named field resources. |
| `0x7100D3B630` | `FUN_7100d3b630` | Concrete lifecycle example: obtains data via `FUN_71008a7e50(handle, 0, &size)`, copies/consumes it, then calls `FUN_71008a7920(handle)` and clears the stored handle. |
| `0x7100D9798C` | `FUN_7100d9798c` | Concrete open/poll/read sequence: calls `FUN_71008a7990(path, 0)`, stores the result, polls `FUN_71008a7db0`, then calls `FUN_71008a7e50(handle, 0, &out)` when ready. |

## Stronger lifecycle evidence

The existing decompilation now demonstrates a repeated pattern across callers:

1. A path is passed to `FUN_71008a7990(path, 0)` and its return value is retained in a resource object.
2. Callers poll `FUN_71008a7db0(handle)`; some return early while it reports zero.
3. Ready callers pass the retained value to `FUN_71008a7e50(handle, 0, &size_or_metadata)`.
4. Several consumers then call `FUN_71008a7920(handle)` and clear the stored pointer.

This is materially better evidence than the prior descriptor-builder fallback chain: it identifies a handle-like object and a caller-observed readiness/read/release lifecycle. However, the wrapper bodies are still absent. The precise return type, ownership rules, error values, whether `7e50` returns a borrowed pointer or allocated buffer, and whether release is synchronous remain unproven. Do not map these values to `FILE*`, file descriptors, or HLE handles without inspecting the wrapper implementations.

## Costume Framework relevance

The `0xB3B3C0` function's relevant path string establishes that the resource state machine participates in loading field character GAP assets. This is a useful bridge toward costume model redirection. It does not yet prove that every GMD/GAP consumer uses this exact open path, nor that a global loose-file replacement can preserve the same ownership and async semantics.

## Next dependency targets

- Obtain existing decompilation for `0x71008A7990`, `0x71008A7DB0`, `0x71008A7E50`, and `0x71008A7920`, if present in any already-generated export.
- Trace the callees used by those wrappers and all release/error branches.
- Expand callers of the GAP state machine to identify character ID and asset category context.
- Continue ITEM.TBL/equipment work only when a caller/data-reference edge ties a function to those tables or outfit identifiers.

No Android source hook is added at this stage because the handle contract is still incomplete.

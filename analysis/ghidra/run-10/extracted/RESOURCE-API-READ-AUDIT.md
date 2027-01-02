# Resource API consumer expansion — indexed reads and readiness

This selection adds two existing Run 10 candidate decompilations:

- `0x7100676960` (`FUN_7100676960`, 1,184 bytes): checks readiness using `FUN_71008a7db0`, then calls `FUN_71008a7e50(handle, selector, &size)` repeatedly with selectors from `0` through `0x11`. Returned data is passed to `FUN_7100fa4b60`. This proves the second argument is not always zero and callers use it as a selector/index. It does not establish what the selected units represent.
- `0x71004E5DC4` (`FUN_71004e5dc4`, 5,816 bytes): polls a stored handle with `FUN_71008a7db0`; after its surrounding resource work completes, it calls `FUN_71008a7920` and clears the stored handle. It also uses `FUN_71008a7ef0` for named battle effect resources.

These callsites strengthen the API picture:
- readiness polling is separate from data retrieval;
- `7E50` accepts a selector argument and an output pointer;
- handle release is explicit and followed by clearing the caller's stored handle.

The precise return ownership, buffer lifetime, selector semantics, error codes, and thread-safety remain unknown because the wrapper bodies are not in the candidate export. In particular, do not retain the pointer returned by `7E50` beyond the proven caller's immediate use unless its ownership contract is recovered.

No source hook is implemented from these observations.

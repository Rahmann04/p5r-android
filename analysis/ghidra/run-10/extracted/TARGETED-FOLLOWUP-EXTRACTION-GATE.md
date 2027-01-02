# Targeted Costume Framework follow-up — extraction gate

Date: 2027-01-02

Scope: only the minimum native evidence needed to connect outfit identity to costume asset loading. Source artifacts are existing Run 9/Run 10 exports from `Rahmann04/mewmew` at `costume-framework-analysis`, source commit `c80df0c4e31830767752b80a0dea0fe0ecaadd87`. No Ghidra run was performed.

## Findings that are now concrete

### 1. Resource API: lifecycle understood from callers, implementation still absent

The existing Run 10 candidate export contains consumers of:

- `0x71008A7990`: path + second argument, retained return value.
- `0x71008A7DB0`: readiness polling.
- `0x71008A7E50`: data retrieval with selector and output pointer.
- `0x71008A7920`: release after use.

Selected callers `0x7100B3B3C0`, `0x7100D3B630`, `0x7100D9798C`, and `0x7100676960` establish an asynchronous open/poll/read/release pattern. The selector to `7E50` is not always zero. The wrapper bodies themselves are not present as decompilations in the existing Run 10 candidate export; the function index only gives addresses and sizes.

**Decision:** do not hook these wrappers or substitute their handles with `FILE*`, Android file descriptors, or HLE file handles. Their ownership, lifetime, error, and threading contracts remain unknown.

### 2. ITEM.TBL: loader confirmed, item consumer body absent

Run 9 provides `FUN_710089bf90` (1,612 bytes), which requests twelve battle tables. The ITEM.TBL request is selected by mask bit 8 and its data is passed to `FUN_710089ff30`. The Run 9 function index records `FUN_710089ff30` at 3,500 bytes, but the existing Run 9 candidate pseudocode export does not contain a standalone body for that function; its only occurrence in the candidate export is the call from the table loader.

The PLAYER.TBL data is passed to `FUN_710089f310`, but its body is likewise not included in the candidate export. The table loader therefore proves the request and dispatch path, not the ITEM.TBL record layout, outfit entry bounds, or equipment ID semantics.

**Decision:** do not transplant the PC fixed-offset ITEM.TBL rewrite or activate a Switch table hook from the loader alone.

### 3. PC hook requirements cannot be mapped directly to Switch

The PC source `EquippedItemHook.cs` uses three x64 signature-scanned sites: outfit-ID substitution, equipped-item handling, and save-load repair. It obtains the actual equipped costume through `IP5RLib.GET_EQUIP(character, EquipSlot.Costume)`. `CharacterAssetsHook.cs` and `CostumeGmdHook.cs` also depend on that equipped-item query.

The existing Switch artifacts selected here do not yet identify an equivalent getter/setter or save-load callsite with a verified ARM64 register/stack contract. PC byte signatures, x64 registers, and Reloaded hook prototypes are not portable.

## Existing Android integration boundary

The `development` branch already has:

- a native costume registry and mod-root scanner;
- global and costume-local bind path resolution in the registry;
- a global-bind callback registered from `game::after_init()`;
- HLE `nn::fs::OpenFile` read-path interception for global bind replacements.

That callback only redirects matching opens which actually pass through the HLE `nn::fs` path. It is not proven to intercept CRI's internal resource-open/bind path. Costume-local binds remain unavailable to live game loading until the current equipped outfit can be identified. The native `Registry::resolve_equipped` fallback helper is not itself a live game hook.

## Integration decision

No additional game hook or ITEM.TBL mutation is safe to add from the currently available artifacts. This is a deliberate stop condition, not a completed Costume Framework port. Adding speculative hooks would risk corrupting async resource ownership or the game's table/equipment state.

Keep the existing global HLE bridge unchanged. Do not broaden extraction into unrelated GUI, BCD, battle, or generic resource consumers.

## Next exact targets

1. Obtain the body and direct callers of `FUN_710089ff30` (ITEM.TBL consumer) from an already-existing non-Ghidra source artifact, if one exists.
2. Trace only the equipment-ID read/write functions reached from that consumer and its callers.
3. Obtain the existing bodies for the resource wrappers `0x71008A7990`, `0x71008A7DB0`, `0x71008A7E50`, and `0x71008A7920`, if already exported elsewhere.
4. Only after those contracts are established, implement the matching native ARM64 hook and connect it to the current registry/resolver.

No Android source change, build, test, or workflow dispatch was made by this follow-up.

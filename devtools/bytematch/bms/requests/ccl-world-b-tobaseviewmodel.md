# Request for `bms-server-r2` (also benefits `bms-client-r2` and `bms-ccl-world-b`): early-return form in `ToBaseViewModel`

Patch: `devtools/bytematch/bms/requests/ccl-world-b-tobaseviewmodel.patch` (`game/shared/baseviewmodel_shared.h`).

## Evidence

Both `CTraceFilterSkipPlayerAndViewModel::ShouldHitEntity` (`game/client/flashlighteffect.cpp`, retail `0x5c19a0`, 136 B) and `CTraceFilterSkipPlayerAndViewModelNew::ShouldHitEntity` (`game/client/newrenderer.cpp`, retail `0x68e5e0`, 136 B) compiled to 137 bytes with identical block-order misses: GCC 4.8 predicted `ToBaseViewModel( pEntity ) != NULL` as taken (falling through to `return false` before `pEntity == m_pPlayer`), whereas retail jumps to `return false` at the end of the function.

Changing `ToBaseViewModel( CBaseAnimating *pAnim )` in `game/shared/baseviewmodel_shared.h` from:

```cpp
	if ( pAnim && pAnim->IsViewModel() )
		return assert_cast<CBaseViewModel *>(pAnim);
	return NULL;
```

to the early-return form:

```cpp
	if ( !pAnim || !pAnim->IsViewModel() )
		return NULL;
	return assert_cast<CBaseViewModel *>(pAnim);
```

flips GCC's branch prediction on the inlined `IsViewModel()` test and makes both `ShouldHitEntity` copies strict byte-exact.

## Measurement (strict `.r3c`, `FASTAS=1`, all 4 callers in tree; 0 server callers)

- `game/client/newrenderer.cpp` (slot 546): 56/85 (40,819 B) -> **57/85 (40,955 B)** (+136 B, `CTraceFilterSkipPlayerAndViewModelNew::ShouldHitEntity` exact, 0 lost)
- `game/client/flashlighteffect.cpp`: 5,400 -> **5,536 B** (+136 B, `CTraceFilterSkipPlayerAndViewModel::ShouldHitEntity` exact, 0 lost)
- `game/client/c_baseentity.cpp`: 60,925 -> 60,925 B (unchanged)
- `game/client/prediction.cpp`: 31,133 -> 31,133 B (unchanged)

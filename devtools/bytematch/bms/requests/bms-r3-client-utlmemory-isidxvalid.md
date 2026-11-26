# Client measurement of the 2018 `CUtlMemory::IsIdxValid` unsigned test

`public/tier1/utlmemory.h` is owned by `bms-r3-libs`. The server lane found that

```
return (uint32)i < (uint32)m_nAllocationCount;
```

in place of the current `long x = i; return (x >= 0) && (x < m_nAllocationCount);` shifts GCC 4.8 IPA on shared TUs.

Isolated client objects, default flags, this session (vs the lane HEAD objects):

| TU | exact | what moved |
|---|---|---|
| c_baseflex | 344 → 338 | **gained** `SetViewTarget` 1,258; `AddFlexAnimation` 1,464 → 1,272 (retail 1,344); **lost** `C_BaseFlex` C1/C2 6,855 → 6,926 and three `CUtlRBTree` helpers |
| c_baseentity | 638 → 627 | **gained** `InitializeAsClientEntity` 226 and `OnSimulationTimeChanging` 532; **lost** constructor 6,567 → 7,597, `SpewInterpolatedVar<Vector>`, `Interpolate`, `ProcessTeleportList`, dtors, linked-list helpers |
| viewrender | 350 → 340 | **gained** `DoesViewPlaneIntersectWater` 799; **lost** `RenderView`, `DrawViewModels`, `BuildWorldRenderLists`, cache dtor, rbtree helpers |
| newrenderer, newpostprocess, c_env_cascade_light, hud_deathnotice | unchanged | |

Net-negative on every TU that moved. Do not land this header change for client. The `InitializeAsClientEntity` 226 and `SetViewTarget` 1,258 recoveries are IPA side-effects of the smaller start size, not a source match we can keep without the losses.

JSON: `/tmp/bms-r3-client-idx/` vs `/tmp/bms-r3-client-base/`.

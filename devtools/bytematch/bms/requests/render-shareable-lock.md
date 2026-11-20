# Request from bms-render-r2: CompareExchangeShareableTextureLock returns the previous lock value (uint32)

Patches: `render-shareable-lock-headers.patch` (bms-headers-r2: `IShaderAPI` and `ITexture`) and
`render-shareable-lock-shaderapiempty.patch` (bms-tier-r3: the empty shader API's override). All three must
land together with bms-render-r2's own changes (CShaderAPIDx8, CTexture, mat_stub), otherwise the overrides'
return types conflict.

Evidence: retail shaderapidx9 `CShaderAPIDx8::CompareExchangeShareableTextureLock` (0x2e840) is
`lock cmpxchg` returning the old value; `SetTextureState` (0x45300) compares its result with 0x4c7 and 0, which
a bool can't hold. Retail materialsystem_srv `CTexture::CompareExchangeShareableTextureLock` (0x73990) passes
EAX through unchanged. vguimatsurface's `CTextureDictionary` (bms-ui-r2) still returns bool and compiles as is.

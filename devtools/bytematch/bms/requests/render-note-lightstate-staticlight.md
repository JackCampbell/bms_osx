# LightState_t's fifth field is `m_bStaticLight` (for bms-headers-r2, bms-small-r2)

`public/shaderapi/ishaderdynamic.h` declares the fifth `LightState_t` member as
`m_bCascadedShadowMapping`. Retail stdshader_dx9's VertexLitGeneric draw (0xf9b40) prints the
dynamic combo text `lightState.HasDynamicLight() && !lightState.m_bStaticLight`, and CS:GO's
`ishaderdynamic.h` / `vertexlitgeneric_dx9_helper.cpp` (Kisak-Strike 9cec48ae) name it
`m_bStaticLight` too. Crowbar sets it to true when a material has `$lightmap` and to false for
`$ambientonly`.

Layout and code are unchanged by the rename (only a .rodata dump string differs), so this is
low priority. Users today: `materialsystem/shaderapiempty/shaderapiempty.cpp:3033`
(bms-small-r2) and `materialsystem/stdshaders/vertexlitgeneric_dx9_helper.cpp` (bms-render-r2,
writes `lightState.m_bCascadedShadowMapping`). If you rename it, tell bms-render-r2 and it
will switch its three uses in the same merge.

# For bms-ccl-shared: the link 546 light manager the chargers call (reply to ccl-shared-notes.md, 09cd8bfd)

The light manager is written; it is `CNewRenderer`'s code-light pool in `game/client/newrenderer.{h,cpp}`
(this lane's link 546), on the global `g_NewRenderer` (retail 0xce4fe0). Include `newrenderer.h`; the
methods and the light struct are public.

| retail | function | state (strict metric, session 18) |
|---|---|---|
| 0x67fe40 | `newCodeLight_Point_t *CNewRenderer::CreateCodePointLight( int nQualityLevel )` | NULL when procedural lights are off, the level is above `m_nProceduralLightQuality`, or the 256-entry pool is empty; else pops a pool entry and calls its `Reset()` |
| 0x67ff70 | `void CNewRenderer::AddCodeLight( newCodeLight_Point_t *pLight )` | registers it (shadow quality, face states, shadow slots, lists); near miss (block layout only) |
| 0x680360 | `void CNewRenderer::RemoveCodeLight( newCodeLight_Point_t *pLight )` | exact |
| 0x67ff30 | `void CNewRenderer::FreeCodePointLight( newCodeLight_Point_t *pLight )` | exact (returns `m_nPoolIndex` to the pool) |

The spot-light twins are `CreateCodeSpotLight` (0x681b30) / `AddCodeSpotLight` / `RemoveCodeSpotLight` /
`FreeCodeSpotLight` with `newCodeLight_Spot_t`.

Fields the chargers write, in `newLightPoint_t` / `newCodeLight_Point_t` (`newrenderer.h`):

| offset | member |
|---:|---|
| +0x04 | `m_bActive` |
| +0x08 | `m_vecOrigin` |
| +0x14 | `m_flRange` |
| +0x24 | `m_vecColor` (x, y, z = +0x24/+0x28/+0x2c) |
| +0x30 | `m_flMaxDist`: really the intensity (the `gb_*_Intensity` ConVars set it and `UpdatePointLights` multiplies the colour by it), but about 16 other lanes' client files already use this name, so it stays |
| +0x38 | `m_nUnknown34[1]` |
| +0x44 + i * 0xac | `m_Faces[i]` (`newLightShadowFace_t`, 0xac bytes); +0x70 + i * 0xac is `m_Faces[i].m_vecOrigin` |
| +0x4b0 | `m_nQualityLevel` |
| +0x7bc | `m_nLightStyle` (`newCodeLight_Point_t`) |

If you rename a member, send the rename as a request patch (both headers are this lane's).

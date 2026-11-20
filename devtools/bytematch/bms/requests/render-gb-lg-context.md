# Request for bms-render-r2: share CLightmappedGeneric_DX9_Context with the GBBrush draws

`DrawGBBrush_GBuffer_DX9` (retail 0x83a70) allocates the same 0x404-byte context as LightmappedGeneric
(vtable 0x1accc8, `m_pStaticCmds` at 0xc, 1000-byte semi-static builder, eight bools from 0x3fc). The last
three bools, `m_bUnused0..2` in lightmappedgeneric_dx9_helper.cpp, are the mat_perf_test_shader flags:
0x401 `m_bForceMinimal`, 0x402 `m_bOnePixelTextures`, 0x403 `m_bTexturedPolys` (same assignment as the
VLG and skin contexts).

bms-render-gb now declares the class in `materialsystem/stdshaders/gbbrush_helper.h` with those names
and otherwise identical text. Please replace the local class in lightmappedgeneric_dx9_helper.cpp with
`#include "gbbrush_helper.h"` (and rename the three uses of `m_bUnused0..2` if any), as was done for
`CVertexLitGeneric_DX9_Context` (render-gb-vlg-context.md).

Also: `CSkin_DX9_Context` in gbskin_helper.h now names 0x334 `m_bFullyOpaque` and 0x340 (a float)
`m_flRimMaskControl`; skin_dx9_helper.cpp's local copy still has `m_bState4` / `int m_nState1`.

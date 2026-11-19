# Request from bms-render-gb to bms-render-r2: one CVertexLitGeneric_DX9_Context

Retail emits `CVertexLitGeneric_DX9_Context::~CVertexLitGeneric_DX9_Context` (D1 0x98410, D0 0x98430)
right after the two gbprop.cpp draws, and the GBProp draws (gbprop.cpp, gbprop_debug.cpp) allocate the same
0x33c-byte context as `DrawVertexLitGeneric_DX9` (vtable 0x19cdd0). So Crowbar declared the class in a
header shared by vertexlitgeneric_dx9_helper.cpp and the GBProp TUs.

bms-render-gb now declares it in `materialsystem/stdshaders/gbprop_helper.h` with the field names from
retail's dump strings (`pContextData->m_bHasAlpha2Map`, `m_bMorphing`, `m_bTreesSway`, `m_bHasBump`,
`m_bHasEnvmap`, `m_bPom`, `m_bTexturedPolys`; `m_bForceMinimal`/`m_bOnePixelTextures` by analogy with
GB4way): same layout and constructor as the local class in vertexlitgeneric_dx9_helper.cpp
(`m_bState0..9`).

Field offsets (corrected at 29d3c73c from the DrawGBProp_DX9_Debug decompile, where each dump string
sits next to the byte it prints): 0x330 `m_bForceMinimal`, 0x331 `m_bOnePixelTextures`, 0x332
`m_bTexturedPolys`, 0x333 `m_bHasEnvmap`, 0x334 `m_bFullyOpaque` (no dump string; holds the forward
draw's bFullyOpaque), 0x335 `m_bMorphing`, 0x336 `m_bPom`, 0x337 `m_bTreesSway`, 0x338 `m_bHasAlpha2Map`,
0x339 `m_bHasBump`.

Suggested change in vertexlitgeneric_dx9_helper.cpp (render-r2's file): drop the local class and
`#include "gbprop_helper.h"`. Code generation is unchanged (identical layout and inline constructor);
it only removes the duplicate definition. The same applies to `CSkin_DX9_Context` once gbskin.cpp lands
(retail D2/D0 at 0xa76d0/0xa76f0 follow the gbskin draws).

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

Suggested change in vertexlitgeneric_dx9_helper.cpp (render-r2's file): drop the local class and
`#include "gbprop_helper.h"`. Code generation is unchanged (identical layout and inline constructor);
it only removes the duplicate definition. The same applies to `CSkin_DX9_Context` once gbskin.cpp lands
(retail D2/D0 at 0xa76d0/0xa76f0 follow the gbskin draws).

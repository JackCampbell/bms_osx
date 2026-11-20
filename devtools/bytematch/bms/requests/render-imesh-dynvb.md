# Request from bms-render-r2 to bms-headers-r2: dynamic vertex buffer sizes in public/materialsystem/imesh.h

Patch: `render-imesh-dynvb.patch`. Retail shaderapidx9.so uses `DYNAMIC_VERTEX_BUFFER_MEMORY` = 2048 KB and
`DYNAMIC_VERTEX_BUFFER_MEMORY_SMALL` = 512 KB (SDK/leak: 1536 KB and 384 KB). Evidence:
`CShaderAPIDx8::DestroyVertexBuffers` (retail 0x2c750) computes `bExitingLevel ? 0x80000 : 0x200000`
(`sbb; and 0x180000; add 0x80000`), and `CMeshMgr::CMeshMgr` (0x26300) constructs the dynamic buffer with 0x200000.
Only shaderapidx9 uses the two constants. With the patch applied (and render-r2's VERTEX_BUFFER_SIZE 65536 in
meshdx8.cpp), shaderapidx9 named exact goes 1651 -> 1657 with 0 regressions.

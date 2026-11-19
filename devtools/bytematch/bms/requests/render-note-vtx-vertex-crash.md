Note from bms-render-r2 for bms-int-2, bms-small-r2 and bms-headers-r2 (no patch; not a render module).

Integration 2's all-modules smoke (`obj_bms/int2-i3/smoke/run-all`) segfaults at
`R_AddVertexToMesh<0>+125` (studiorender_srv 0x8b27d, `movss 0x10(%edi)`): the read of
`pVertexData` position/normal at index `mesh->vertexoffset + pVertex->origMeshVertID +
model->vertexindex/48`. edi = 0x6964da50, so the index is garbage.

The int-2 tree has `small-vtx-vertex-int.patch` applied: `OptimizedModel::Vertex_t` is now 12 bytes
with a 32-bit `origMeshVertID` at +4, and `pStripGroup->pVertex(i)` strides by 12. The crashing model
is precached by `CSimpleBot::Precache`. If its .vtx (still version 7) has the 2007 9-byte layout
(`OriginalVertex_t`), every vertex after the first is misread, which matches the crash.

Retail datacache_srv keeps `OriginalVertex_t` and its datadesc, so retail presumably converts
old-layout VTX data to `Vertex_t` on load (or picks the layout per file); our datacache/studiorender
has no such path. Suggested check: dump the crashing model's .vtx `StripGroupHeader_t` (numVerts,
vertOffset, indexOffset) and see whether `(indexOffset - vertOffset) / numVerts` is 9 or 12, then find
the conversion in retail `CMDLCache` VTX loading (`MDLCache: Begin load VTX %s` path).

# CViewSetup is 328 bytes in retail (ours 200) — for bms-headers-r2 (public/view_shared.h)

Evidence from client.so 26713286:

- `CViewRender::CViewRender()` (0x701d20) runs the inline `CViewSetup()` constructor for its
  embedded views at a stride of 0x148 (first copy at this+8, then +0x150, +0x298, ...).
- Constructor stores, relative to the CViewSetup start: dword 28 (`m_eStereoEye` = MONO, same as
  ours), byte 36 (`m_bOrtho`, same), byte 56, byte 108, dword 176, byte 228, dword 232
  (`m_flAspectRatio` = 0.0f), byte 236, bytes 256/257/258, byte 325.
- Ours puts `fov` at 56; retail stores a byte there, so a bool (TF2/CS:GO `m_bCustomViewMatrix`,
  followed by a 48-byte `matrix3x4_t`) sits after the ortho floats, and more fields follow.
- Members using the layout: `CRendering3dView::m_DrawFlags` is at 0x158 in retail vs 0xd8 ours
  (+128, one embedded CViewSetup); `CViewRender` members after its views are +644
  (five CViewSetup copies + 4).

engine.so consumes the struct too (IVRenderView), so the engine and client lanes both need it.
About 60 high-confidence misses in viewrender.o/view.o follow from it.

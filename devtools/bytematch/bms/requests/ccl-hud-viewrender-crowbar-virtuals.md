# Crowbar's CViewRender / IViewRender vtable (for bms-client-r2; IVRenderView part for bms-headers-r2)

Evidence: client.so 26713286 vtables of `CViewRender` (49 slots) and `CBlackMesaViewRender` (TU 206,
`game/client/bms/init_0206_cl_depth_max.cpp`, bms-ccl-hud).

Retail slot order (ours matches through slot 32):

| slot | retail | ours |
|---:|---|---|
| 32 | `UpdateShadowDepthTexture( rt, depth, view )` | same |
| 33 | Crowbar, 0x708640 (744 B, viewrender.cpp) | `FreezeFrame` |
| 34 | Crowbar, 0x708930 (the name map's `GetReplayScreenshotSystem` guess is wrong) | `GetReplayScreenshotSystem` |
| 35 | `FreezeFrame` | |
| 36 | `GetReplayScreenshotSystem()` (inline, returns this+4) | |
| 37/38 | `~CViewRender` (inline) | |
| 39-41 | `RenderPlayerSprites`, `Render2DEffectsPreHUD`, `Render2DEffectsPostHUD` | |
| 42 | Crowbar `void ()`, empty in view.cpp 0x6ed4c0 (CBlackMesaViewRender clears a global bool, 0xdc985c) | |
| 43 | Crowbar `void ( const CViewSetup & )`, empty 0x6ed4d0 (CBlackMesaViewRender: HUD bloom/scanline pass into `_rt_Hud`) | |
| 44 | `bool UpdateShadowDepthTexture( rt, depth, view, bool bRenderWorldAndObjects, bool bRenderViewModels )` 0x708c40 (CS:GO form; called with `true, false` for the cascaded shadow maps) | |
| 45 | `ShouldForceNoVis()` (inline, `m_bForceNoVis` at 0x540) | |
| 46 | `virtual void PerformScreenSpaceEffects( const CViewSetup &view )` 0x6feff0 (SDK: non-virtual, four ints) | |
| 47 | `ViewDrawScene_Intro` | |
| 48 | Crowbar `void ( const CViewSetup & )`, empty 0x6ed4e0 (CBlackMesaViewRender: `cl_csm_enabled` shadow-depth update via slot 44) | |

`sizeof( CViewRender )` is 0x748 in retail (CViewSetup is 328 bytes, see `bms-client-viewsetup.md`);
CBlackMesaViewRender adds bools at 0x748/0x749, an int at 0x74c, a `CTextureReference` at 0x750 and a bool at 0x754.
`CViewRender`'s four `CMaterialReference` members sit at 0x54c-0x558, `m_Frustum` at 0x6d4, `m_pActiveRenderer` at 0x734.

`ccl-hud-viewrender-crowbar-virtuals.patch` is the minimum TU 206 needs to compile and match: slot 46's signature
(virtual, protected, callers updated) and the slot 44 overload (forwarding body so client.so links). The slot
positions of 33/34/42/43/48 still need declaring; TU 206 declares 42/43/48 in `CBlackMesaViewRender` for now.

`ccl-hud-ivrenderview-push2dview-context.patch` (bms-headers-r2): `IVRenderView::Push2DView` (slot 41) and
`PopView` (slot 42) take `IMatRenderContext *pRenderContext` first, as in CS:GO; retail TU 206 passes it. The
engine implementation (engine/view.cpp, gl_rmain.cpp, render.h) and about 30 client call sites need the same
change; Push3DView probably changed too (CS:GO) but isn't verified here.

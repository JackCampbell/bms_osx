# Crowbar's CViewRender / IViewRender vtable (for bms-client-r2; IVRenderView part for bms-headers-r2)

**Landed (CViewRender part):** bms-client-r2 48ea637b declares retail's 49-slot vtable and the 0x748 layout
(see `bms-client-notes.md`, session 5; slot 32 is the 5-argument `UpdateShadowDepthTexture`, slot 44 `UpdateDepthTexture`,
slot 42 takes the view). TU 206 uses their names since bms-ccl-hud's fast-forward to 135b02ee; the `.patch` below is
superseded and kept only for history. The `IVRenderView` part (`ccl-hud-ivrenderview-push2dview-context.patch`) is still pending.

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

`ccl-hud-viewrender-crowbar-virtuals.patch` (updated 2026-11-19, session 8) now gives the full retail order, and
with it TU 206 goes from 20 to 35 of 36 functions (`CViewRender` and `CBlackMesaViewRender` destructors,
`GetFrustum`, `GetDrawFlags`, every member accessor):

- `CViewRender` was 4 bytes short: retail has a Crowbar `bool` at 0x6cc, between `m_pCurrentlyDrawingEntity`
  (0x6c8) and `m_BuildRenderableListsNumber` (0x6d0, incremented at 0x70444a). The constructor clears it
  (0x701fe2, before the cheap-water floats) and the entity draw test at 0x7020eb returns its negation. Named
  `m_bSkipEntities` here (name not recovered). With it `sizeof( CViewRender )` is retail's 0x748.
- `IViewRender` slot 33 is `UpdateCSMShadowDepthTexture` with bms-client-r2's 78ffcb35 signature, and **slot 34 is a
  second Crowbar function, not `GetReplayScreenshotSystem`**: 0x708930 takes `( ITexture *, ITexture *,
  const CViewSetup &, 8 x bool )` (it saves eleven stack arguments, sets up a `CRendering3dView`, and stores
  the eight bools on it). `FreezeFrame` is 35 and `GetReplayScreenshotSystem` 36 (0x3ac170, `return this + 4`).
  bms-client-r2's current order (33 CSM, 34 `GetReplayScreenshotSystem`, 35 `FreezeFrame`) is one slot off from
  34 on; the patch names slot 34 `UpdateCSMShadowDepthTextureEx`.
- Slots 42/43/48 are declared in `CViewRender` as `ResetCrossbowScope()`, `RenderHudPostProcessing( const
  CViewSetup & )` and `UpdateCascadedShadows( const CViewSetup & )` (TU 206's names) with empty bodies, which
  retail has in view.cpp (0x6ed4c0-0x6ed4e0); the patch puts them at the end of viewrender.cpp for now.

`ccl-hud-ivrenderview-push2dview-context.patch` (bms-headers-r2): `IVRenderView::Push2DView` (slot 41) and
`PopView` (slot 42) take `IMatRenderContext *pRenderContext` first, as in CS:GO; retail TU 206 passes it. The
engine implementation (engine/view.cpp, gl_rmain.cpp, render.h) and about 30 client call sites need the same
change; Push3DView probably changed too (CS:GO) but isn't verified here.

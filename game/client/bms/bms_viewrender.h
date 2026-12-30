//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa view renderer (HUD post-processing, screen-space post effect)
//
//=============================================================================//

#ifndef BMS_VIEWRENDER_H
#define BMS_VIEWRENDER_H
#ifdef _WIN32
#pragma once
#endif

#include "viewrender.h"
#include "materialsystem/MaterialSystemUtil.h"

class CBlackMesaViewRender : public CViewRender
{
	DECLARE_CLASS( CBlackMesaViewRender, CViewRender );

public:
	CBlackMesaViewRender();
#ifdef _MSC_VER
	virtual ~CBlackMesaViewRender();
#endif

	// Only marks the current view as not accessible; it has nothing to do with the scope.
	virtual void ResetCrossbowScope( const CViewSetup &view );
	// Draws the HUD again with glow and scanlines, after the normal HUD was painted.
	virtual void RenderHudPostProcessing( const CViewSetup &view );
	virtual void UpdateCascadedShadows( const CViewSetup &view );
	// Adds dev/bms_postprocess while a damage or geiger effect is running.
	virtual void PerformScreenSpaceEffects( const CViewSetup &view );

	// Creates the render targets of CNewRenderer and CNewPostProcess.
	void LevelInit( void *pContext );
	void ShutdownPostProcessRenderTargets();
	void InitRenderTargets();
	void ShutdownRenderTargets();
	// Nothing calls these five.
	void ClearFirstFrame();
	void Unused1();
	void Unused2();
	void Unused3();
	void DrawDownsample( CMatRenderContextPtr &pRenderContext, ITexture *pDest, IMaterial *pMaterial, int nSrcWide, int nSrcTall, int nDestWide, int nDestTall );
	bool IsScopeZoomed();
	// Not called either, so IsScopeZoomed is always false.
	void SetScopeZoomed( bool bZoomed );

private:
	bool				m_bFirstFrame;
	bool				m_bRenderTargetsInitialized;
	int					m_nUnused;
	CTextureReference	m_ScopeTexture;
	bool				m_bScopeZoomed;
};

CBlackMesaViewRender *GetBlackMesaViewRender();

#endif // BMS_VIEWRENDER_H

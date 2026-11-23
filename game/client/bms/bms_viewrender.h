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

	virtual void ResetCrossbowScope( const CViewSetup &view );
	virtual void RenderHudPostProcessing( const CViewSetup &view );
	virtual void UpdateCascadedShadows( const CViewSetup &view );
	virtual void PerformScreenSpaceEffects( const CViewSetup &view );

	void LevelInit( void *pContext );
	void ShutdownPostProcessRenderTargets();
	void InitRenderTargets();
	void ShutdownRenderTargets();
	void ClearFirstFrame();
	void Unused1();
	void Unused2();
	void Unused3();
	void DrawDownsample( CMatRenderContextPtr &pRenderContext, ITexture *pDest, IMaterial *pMaterial, int nSrcWide, int nSrcTall, int nDestWide, int nDestTall );
	bool IsScopeZoomed();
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

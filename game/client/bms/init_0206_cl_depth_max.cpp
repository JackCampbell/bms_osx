//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa view renderer (HUD post-processing, screen-space post effect)
//
//=============================================================================//

#include "cbase.h"
#include "viewrender.h"
#include "view_scene.h"
#include "rendertexture.h"
#include "clienteffectprecachesystem.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "hud.h"
#include "hudelement.h"
#include "c_world.h"
#include "ivrenderview.h"
#include <vgui/ISurface.h>
#include <vgui_controls/Panel.h>
#include <vgui_controls/Controls.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// init_0200 (ClientModeBlackMesaNormal)
class ClientModeBlackMesaNormal : public ClientModeShared
{
public:
	bool IsColorCorrectionActive();
};

// init_0545 (np_*)
class CBlackMesaNPSystem
{
public:
	void LevelInit( void *pContext );
	void LevelShutdown();
};
extern CBlackMesaNPSystem g_BlackMesaNPSystem;

// init_0546 (gb_*): the G-buffer renderer also owns the cascaded shadow map targets
class CBlackMesaGBufferSystem
{
public:
	void LevelInit( void *pContext );
	void LevelShutdown();

	byte		m_pad[0x434];
	ITexture	*m_pCSMDepthTexture;
	ITexture	*m_pCSMRenderTarget;
};
extern CBlackMesaGBufferSystem g_BlackMesaGBufferSystem;

extern bool g_bCrossbowScopeDrawn;

ConVar hud_post( "hud_post", "1", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar hud_post_bloom( "hud_post_bloom", "4.0", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar hud_post_bloom_influence( "hud_post_bloom_influence", "8", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar hud_post_scanline_influence( "hud_post_scanline_influence", "0.5", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar hud_post_scanline_bloom_influence( "hud_post_scanline_bloom_influence", "1", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar hud_scanline_size( "hud_scanline_size", "128", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar cl_depth_max( "cl_depth_max", "4096", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );

CLIENTEFFECT_REGISTER_BEGIN( PrecacheHUDPostProcessingEffects )
CLIENTEFFECT_MATERIAL( "dev/hud_scanlines" )
CLIENTEFFECT_MATERIAL( "dev/hud_downsample" )
CLIENTEFFECT_MATERIAL( "dev/hud_blur_x" )
CLIENTEFFECT_MATERIAL( "dev/hud_blur_y" )
CLIENTEFFECT_MATERIAL( "dev/hud_scanlines" )
CLIENTEFFECT_MATERIAL( "dev/bms_postprocess" )
CLIENTEFFECT_MATERIAL( "models/weapons/v_crossbow/xbow_scope_gradient" )
CLIENTEFFECT_MATERIAL( "dev/xbow_upscale" )
CLIENTEFFECT_MATERIAL( "dev/xbow_post_downsample" )
CLIENTEFFECT_MATERIAL( "dev/xbow_post_threshold" )
CLIENTEFFECT_MATERIAL( "dev/xbow_post_flare" )
CLIENTEFFECT_MATERIAL( "dev/xbow_post_flare_modulate" )
CLIENTEFFECT_MATERIAL( "dev/xbow_post_flare_draw" )
CLIENTEFFECT_REGISTER_END()

class CBlackMesaViewRender : public CViewRender
{
	DECLARE_CLASS( CBlackMesaViewRender, CViewRender );

public:
	CBlackMesaViewRender();

	virtual void ResetCrossbowScope( const CViewSetup &view );
	virtual void RenderHudPostProcessing( const CViewSetup &view );
	virtual void UpdateCascadedShadows( const CViewSetup &view );
	virtual void PerformScreenSpaceEffects( const CViewSetup &view );

	void LevelInit( void *pContext );
	void LevelShutdown();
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

static CBlackMesaViewRender g_BlackMesaViewRender;

FORCEINLINE void SetMaterialVarFloat( IMaterial *pMaterial, const char *pszVarName, float flValue )
{
	IMaterialVar *pVar = pMaterial->FindVar( pszVarName, NULL );
	if ( pVar )
		pVar->SetFloatValue( flValue );
}

#define UPDATE_HUD_ELEMENT_VISIBILITY() \
	for ( int i = 0; i < gHUD.m_HudList.Count(); i++ ) \
	{ \
		vgui::Panel *pPanel = dynamic_cast< vgui::Panel * >( gHUD.m_HudList[i] ); \
		if ( pPanel && pPanel->IsPopup() ) \
			continue; \
		bool bVisible = gHUD.m_HudList[i]->ShouldDraw(); \
		gHUD.m_HudList[i]->SetActive( bVisible ); \
		if ( pPanel ) \
			pPanel->SetVisible( bVisible ); \
	}

void CBlackMesaViewRender::ResetCrossbowScope( const CViewSetup &view )
{
	g_bCrossbowScopeDrawn = false;
}

void CBlackMesaViewRender::UpdateCascadedShadows( const CViewSetup &view )
{
	static ConVarRef cl_csm_enabled( "cl_csm_enabled" );
	if ( cl_csm_enabled.GetBool() )
		UpdateDepthTexture( g_BlackMesaGBufferSystem.m_pCSMRenderTarget, g_BlackMesaGBufferSystem.m_pCSMDepthTexture, view, true, false );
}

void CBlackMesaViewRender::RenderHudPostProcessing( const CViewSetup &view )
{
	if ( !hud_post.GetBool() )
		return;

	IMaterial *pDownsample = materials->FindMaterial( "dev/hud_downsample", TEXTURE_GROUP_OTHER );
	IMaterial *pBlurX = materials->FindMaterial( "dev/hud_blur_x", TEXTURE_GROUP_OTHER );
	IMaterial *pBlurY = materials->FindMaterial( "dev/hud_blur_y", TEXTURE_GROUP_OTHER );
	IMaterial *pScanlines = materials->FindMaterial( "dev/hud_scanlines", TEXTURE_GROUP_OTHER );
	ITexture *pHudTexture = materials->FindTexture( "_rt_Hud", TEXTURE_GROUP_RENDER_TARGET );
	ITexture *pSmallFB0 = materials->FindTexture( "_rt_SmallFB0", TEXTURE_GROUP_RENDER_TARGET );
	ITexture *pSmallFB1 = materials->FindTexture( "_rt_SmallFB1", TEXTURE_GROUP_RENDER_TARGET );
	if ( !pDownsample || !pBlurX || !pBlurY || !pScanlines || !pHudTexture || !pSmallFB0 || !pSmallFB1 )
		return;

	int iRenderGroup = gHUD.LookupRenderGroupIndexByName( "nopostprocess" );
	gHUD.LockRenderGroup( iRenderGroup );
	UPDATE_HUD_ELEMENT_VISIBILITY()

	CMatRenderContextPtr pRenderContext( materials );

	Frustum frustum;
	render->Push2DView( pRenderContext, view, 0, pHudTexture, frustum );
	pRenderContext->ClearColor4ub( 0, 0, 0, 0 );
	pRenderContext->ClearBuffers( true, true );
	pRenderContext->OverrideAlphaWriteEnable( true, true );
	pRenderContext->OverrideColorWriteEnable( true, true );
	if ( GetClientModeNormal()->GetViewport() )
	{
		*( (bool *)GetClientModeNormal() + 0x824 ) = true;
		vgui::surface()->PaintTraverseEx( GetClientModeNormal()->GetViewport()->GetVPanel() );
		*( (bool *)GetClientModeNormal() + 0x824 ) = false;
	}
	pRenderContext->OverrideAlphaWriteEnable( false, true );
	pRenderContext->OverrideColorWriteEnable( false, true );
	render->PopView( pRenderContext, frustum );

	pRenderContext->PushRenderTargetAndViewport();

	int nViewWide = view.width;
	int nViewTall = view.height;
	int nWide = nViewWide / 4;
	int nTall = nViewTall / 4;
	int nX, nY, nW, nH;
	pRenderContext->GetViewport( nX, nY, nW, nH );

	if ( nWide != pSmallFB0->GetActualWidth() || nTall != pSmallFB0->GetActualHeight() )
	{
		pRenderContext->SetRenderTarget( pSmallFB0 );
		pRenderContext->Viewport( 0, 0, pSmallFB0->GetActualWidth(), pSmallFB0->GetActualHeight() );
		pRenderContext->ClearColor4ub( 0, 0, 0, 0 );
		pRenderContext->ClearBuffers( true, false );
	}
	if ( nWide != pSmallFB1->GetActualWidth() || nTall != pSmallFB1->GetActualHeight() )
	{
		pRenderContext->SetRenderTarget( pSmallFB1 );
		pRenderContext->Viewport( 0, 0, pSmallFB1->GetActualWidth(), pSmallFB1->GetActualHeight() );
		pRenderContext->ClearColor4ub( 0, 0, 0, 0 );
		pRenderContext->ClearBuffers( true, false );
	}

	pRenderContext->SetRenderTarget( pSmallFB0 );
	pRenderContext->Viewport( 0, 0, pSmallFB0->GetActualWidth(), pSmallFB0->GetActualHeight() );
	pRenderContext->DrawScreenSpaceRectangle( pDownsample, 0, 0, nWide, nTall,
		0, 0, nViewWide - 4, nViewTall - 4,
		pHudTexture->GetActualWidth(), pHudTexture->GetActualHeight() );

	pRenderContext->SetRenderTarget( pSmallFB1 );
	pRenderContext->Viewport( 0, 0, pSmallFB1->GetActualWidth(), pSmallFB1->GetActualHeight() );
	pRenderContext->DrawScreenSpaceRectangle( pBlurX, 0, 0, nWide, nTall,
		0, 0, nWide - 1, nTall - 1,
		pSmallFB0->GetActualWidth(), pSmallFB0->GetActualHeight() );

	pRenderContext->SetRenderTarget( pSmallFB0 );
	pRenderContext->Viewport( 0, 0, pSmallFB0->GetActualWidth(), pSmallFB0->GetActualHeight() );
	SetMaterialVarFloat( pBlurY, "$bloomamount", hud_post_bloom.GetFloat() );
	pRenderContext->DrawScreenSpaceRectangle( pBlurY, 0, 0, nWide, nTall,
		0, 0, nWide - 1, nTall - 1,
		pSmallFB1->GetActualWidth(), pSmallFB1->GetActualHeight() );

	pRenderContext->PopRenderTargetAndViewport();

	UpdateScreenEffectTexture( 0, view.x, view.y, view.width, view.height, true );

	float flScanlineSize = hud_scanline_size.GetFloat();
	SetMaterialVarFloat( pScanlines, "$C0_X", nViewWide );
	SetMaterialVarFloat( pScanlines, "$C0_Y", nViewTall / flScanlineSize );
	SetMaterialVarFloat( pScanlines, "$C1_X", hud_post_bloom_influence.GetFloat() );
	SetMaterialVarFloat( pScanlines, "$C2_X", hud_post_scanline_influence.GetFloat() );
	SetMaterialVarFloat( pScanlines, "$C2_Y", hud_post_scanline_bloom_influence.GetFloat() );

	pRenderContext->DrawScreenSpaceRectangle( pScanlines, 0, 0, view.width, view.height,
		0, 0, nViewWide - 1, nViewTall - 1,
		nViewWide, nViewTall );
	pRenderContext.SafeRelease();

	gHUD.UnlockRenderGroup( iRenderGroup );
	UPDATE_HUD_ELEMENT_VISIBILITY()
}

void CBlackMesaViewRender::PerformScreenSpaceEffects( const CViewSetup &view )
{
	BaseClass::PerformScreenSpaceEffects( view );

	if ( g_pMaterialSystemHardwareConfig->GetDXSupportLevel() < 90 )
		return;

	if ( !GetClientModeNormal() || !static_cast< ClientModeBlackMesaNormal * >( GetClientModeNormal() )->IsColorCorrectionActive() )
		return;

	IMaterial *pMaterial = materials->FindMaterial( "dev/bms_postprocess", TEXTURE_GROUP_CLIENT_EFFECTS );
	if ( !pMaterial )
		return;

	Rect_t actualRect;
	UpdateScreenEffectTexture( 0, view.x, view.y, view.width, view.height, false, &actualRect );
	ITexture *pTexture = GetFullFrameFrameBufferTexture( 0 );

	CMatRenderContextPtr pRenderContext( materials );
	pRenderContext->DrawScreenSpaceRectangle( pMaterial, view.x, view.y, view.width, view.height,
		actualRect.x, actualRect.y, actualRect.x + actualRect.width - 1, actualRect.y + actualRect.height - 1,
		pTexture->GetActualWidth(), pTexture->GetActualHeight(), GetClientWorldEntity()->GetClientRenderable() );
}

CBlackMesaViewRender *GetBlackMesaViewRender()
{
	return &g_BlackMesaViewRender;
}

CBlackMesaViewRender::CBlackMesaViewRender()
{
	m_bRenderTargetsInitialized = false;
	m_nUnused = 0;
	m_bFirstFrame = true;
	view = this;
}

void CBlackMesaViewRender::LevelInit( void *pContext )
{
	InitRenderTargets();
	g_BlackMesaGBufferSystem.LevelInit( pContext );
	g_BlackMesaNPSystem.LevelInit( pContext );
}

void CBlackMesaViewRender::LevelShutdown()
{
	ShutdownRenderTargets();
	g_BlackMesaGBufferSystem.LevelShutdown();
	g_BlackMesaNPSystem.LevelShutdown();
}

void CBlackMesaViewRender::InitRenderTargets()
{
	if ( !m_bRenderTargetsInitialized )
		m_bRenderTargetsInitialized = true;
}

void CBlackMesaViewRender::ShutdownRenderTargets()
{
	if ( m_bRenderTargetsInitialized )
	{
		m_ScopeTexture.Shutdown( true );
		m_bRenderTargetsInitialized = false;
	}
}

void CBlackMesaViewRender::ClearFirstFrame()
{
	if ( m_bFirstFrame )
		m_bFirstFrame = false;
}

void CBlackMesaViewRender::Unused1()
{
}

void CBlackMesaViewRender::Unused2()
{
}

void CBlackMesaViewRender::Unused3()
{
}

void CBlackMesaViewRender::DrawDownsample( CMatRenderContextPtr &pRenderContext, ITexture *pDest, IMaterial *pMaterial, int nSrcWide, int nSrcTall, int nDestWide, int nDestTall )
{
	pRenderContext->SetRenderTarget( pDest );
	pRenderContext->Viewport( 0, 0, pDest->GetActualWidth(), pDest->GetActualHeight() );
	pRenderContext->DrawScreenSpaceRectangle( pMaterial, 0, 0, nDestWide, nDestTall,
		0, 0, nSrcWide - 2, nSrcTall - 2,
		nSrcWide, nSrcTall );
}

bool CBlackMesaViewRender::IsScopeZoomed()
{
	return m_bScopeZoomed;
}

void CBlackMesaViewRender::SetScopeZoomed( bool bZoomed )
{
	m_bScopeZoomed = bZoomed;
}

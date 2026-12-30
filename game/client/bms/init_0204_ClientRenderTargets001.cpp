//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa client render targets. _rt_Hud holds the HUD while CBlackMesaViewRender adds the glow
//			and scanlines. The client code never draws into or reads the two depth of field targets.
//			Creating them also creates the targets of CNewRenderer and CNewPostProcess (LevelInit below).
//
//=============================================================================//

#include "cbase.h"
#include "baseclientrendertargets.h"
#include "materialsystem/imaterialsystem.h"
#include "rendertexture.h"
#include "bms_viewrender.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CBlackMesaRenderTargets : public CBaseClientRenderTargets
{
	DECLARE_CLASS_GAMEROOT( CBlackMesaRenderTargets, CBaseClientRenderTargets );
public:
	virtual void InitClientRenderTargets( IMaterialSystem* pMaterialSystem, IMaterialSystemHardwareConfig* pHardwareConfig );
	virtual void ShutdownClientRenderTargets();

	ITexture *CreateHudTexture( IMaterialSystem *pMaterialSystem );
	ITexture *GetHudTexture();
	ITexture *CreateDofBlurTexture( IMaterialSystem *pMaterialSystem );
	ITexture *GetDofBlurTexture();
	ITexture *GetDofBlurDownsampledTexture();
	ITexture *CreateDofBlurDownsampledTexture( IMaterialSystem *pMaterialSystem );

private:
	CTextureReference	m_HudTexture;
	CTextureReference	m_UnusedTexture;
	CTextureReference	m_DofBlurTexture;
	CTextureReference	m_DofBlurDownsampledTexture;
};

static CBlackMesaRenderTargets g_BlackMesaRenderTargets;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CBlackMesaRenderTargets, IClientRenderTargets, CLIENTRENDERTARGETS_INTERFACE_VERSION, g_BlackMesaRenderTargets );

void CBlackMesaRenderTargets::ShutdownClientRenderTargets()
{
	m_HudTexture.Shutdown();
	GetBlackMesaViewRender()->ShutdownPostProcessRenderTargets();
	BaseClass::ShutdownClientRenderTargets();
}

void CBlackMesaRenderTargets::InitClientRenderTargets( IMaterialSystem* pMaterialSystem, IMaterialSystemHardwareConfig* pHardwareConfig )
{
	BaseClass::InitClientRenderTargets( pMaterialSystem, pHardwareConfig, 1024, 1024 );

	m_HudTexture.Init( CreateHudTexture( pMaterialSystem ) );
	m_DofBlurTexture.Init( CreateDofBlurTexture( pMaterialSystem ) );
	m_DofBlurDownsampledTexture.Init( CreateDofBlurDownsampledTexture( pMaterialSystem ) );

	GetBlackMesaViewRender()->LevelInit( pMaterialSystem );
}

CBlackMesaRenderTargets *BlackMesaRenderTargets()
{
	return &g_BlackMesaRenderTargets;
}

ITexture *CBlackMesaRenderTargets::CreateHudTexture( IMaterialSystem *pMaterialSystem )
{
	return pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_Hud", 1, 1, RT_SIZE_FULL_FRAME_BUFFER,
		pMaterialSystem->GetBackBufferFormat(), MATERIAL_RT_DEPTH_SHARED, 0, CREATERENDERTARGETFLAGS_HDR );
}

ITexture *CBlackMesaRenderTargets::GetHudTexture()
{
	return m_HudTexture;
}

ITexture *CBlackMesaRenderTargets::CreateDofBlurTexture( IMaterialSystem *pMaterialSystem )
{
	return pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_DofBlur", 1, 1, RT_SIZE_FULL_FRAME_BUFFER,
		pMaterialSystem->GetBackBufferFormat(), MATERIAL_RT_DEPTH_SHARED, 0, CREATERENDERTARGETFLAGS_HDR );
}

ITexture *CBlackMesaRenderTargets::GetDofBlurTexture()
{
	return m_DofBlurTexture;
}

ITexture *CBlackMesaRenderTargets::GetDofBlurDownsampledTexture()
{
	return m_DofBlurDownsampledTexture;
}

ITexture *CBlackMesaRenderTargets::CreateDofBlurDownsampledTexture( IMaterialSystem *pMaterialSystem )
{
	return pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_DofBlurDownsampled", 1, 1, RT_SIZE_HDR,
		pMaterialSystem->GetBackBufferFormat(), MATERIAL_RT_DEPTH_NONE, 0, CREATERENDERTARGETFLAGS_HDR );
}

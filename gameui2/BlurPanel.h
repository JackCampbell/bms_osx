//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Fades in a blurred copy of the frame buffer behind GameUI2 dialogs
//
//===========================================================================//

#ifndef BLURPANEL_H
#define BLURPANEL_H
#pragma once

#include "vgui_controls/Panel.h"
#include "vgui/ISurface.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "tier2/tier2.h"

class CBlurPanel : public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CBlurPanel, vgui::Panel );

public:
	CBlurPanel( vgui::Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName )
	{
		m_flBlurTime = 0.0f;
		m_flBlurFadeTime = 0.15f;
		m_bFadingOut = false;
		m_bFadingIn = false;

		m_pFadeBlur = materials->FindMaterial( "dev/fade_blur", TEXTURE_GROUP_OTHER, true );
		m_pFadeBlur->IncrementReferenceCount();
		m_pFadeBlur->GetMappingWidth();
		m_pDownsample = materials->FindMaterial( "dev/downsample", TEXTURE_GROUP_OTHER, true );
		m_pDownsample->IncrementReferenceCount();
		m_pDownsample->GetMappingWidth();
		m_pBlurX = materials->FindMaterial( "dev/blurfilterx_nohdr", TEXTURE_GROUP_OTHER, true );
		m_pBlurX->IncrementReferenceCount();
		m_pBlurX->GetMappingWidth();
		m_pBlurY = materials->FindMaterial( "dev/blurfiltery_nohdr", TEXTURE_GROUP_OTHER, true );
		m_pBlurY->IncrementReferenceCount();
		m_pBlurY->GetMappingWidth();

		m_pFullFrameFB = materials->FindTexture( "_rt_FullFrameFB", TEXTURE_GROUP_RENDER_TARGET );
		m_pSmallFB0 = materials->FindTexture( "_rt_SmallFB0", TEXTURE_GROUP_RENDER_TARGET );
		m_pSmallFB1 = materials->FindTexture( "_rt_SmallFB1", TEXTURE_GROUP_RENDER_TARGET );
	}

	virtual void Paint()
	{
		BaseClass::Paint();

		{
			CMatRenderContextPtr pRenderContext( materials );
			pRenderContext->CopyRenderTargetToTextureEx( m_pFullFrameFB, 0, NULL, NULL );
			pRenderContext->SetFrameBufferCopyTexture( m_pFullFrameFB );

			pRenderContext.SafeRelease();
			pRenderContext.GetFrom( g_pMaterialSystem );

			int nFullWide = m_pFullFrameFB->GetActualWidth();
			int nFullTall = m_pFullFrameFB->GetActualHeight();
			int nSmallWide = m_pSmallFB0->GetActualWidth();
			int nSmallTall = m_pSmallFB0->GetActualHeight();

			// downsample, then a separable blur ping-ponging between the small buffers
			pRenderContext->PushRenderTargetAndViewport( m_pSmallFB0, 0, 0, nSmallWide, nSmallTall );
			pRenderContext->DrawScreenSpaceRectangle( m_pDownsample, 0, 0, nSmallWide, nSmallTall, 0, 0, nSmallWide - 1, nSmallTall - 1, nSmallWide, nSmallTall );
			pRenderContext->PopRenderTargetAndViewport();

			pRenderContext->PushRenderTargetAndViewport( m_pSmallFB1, 0, 0, nSmallWide, nSmallTall );
			pRenderContext->DrawScreenSpaceRectangle( m_pBlurX, 0, 0, nSmallWide, nSmallTall, 0, 0, nSmallWide - 1, nSmallTall - 1, nSmallWide, nSmallTall );
			pRenderContext->PopRenderTargetAndViewport();

			pRenderContext->PushRenderTargetAndViewport( m_pSmallFB0, 0, 0, nSmallWide, nSmallTall );
			m_pBlurY->FindVar( "$bloomamount", NULL )->SetFloatValue( 1.0f );
			pRenderContext->DrawScreenSpaceRectangle( m_pBlurY, 0, 0, nSmallWide, nSmallTall, 0, 0, nSmallWide - 1, nSmallTall - 1, nSmallWide, nSmallTall );
			pRenderContext->PopRenderTargetAndViewport();

			float flAmount = powf( m_flBlurTime / m_flBlurFadeTime, 0.7f );
			m_pFadeBlur->FindVar( "$c0_x", NULL )->SetFloatValue( flAmount );
			m_pFadeBlur->FindVar( "$c1_x", NULL )->SetFloatValue( 0.0f );
			pRenderContext->DrawScreenSpaceRectangle( m_pFadeBlur, 0, 0, nFullWide, nFullTall, 0, 0, nFullWide - 1, nFullTall - 1, nFullWide, nFullTall );
		}

		vgui::surface()->DrawSetTexture( -1 );
	}

	void Reset()
	{
		m_flBlurTime = 0.0f;
		m_bFadingOut = false;
		m_bFadingIn = false;
		SetVisible( false );
	}

	void SetBlurred( bool bBlurred )
	{
		if ( bBlurred == IsVisible() )
			return;

		if ( IsVisible() )
		{
			m_bFadingOut = true;
			m_bFadingIn = false;
		}
		else
		{
			m_bFadingOut = false;
			m_bFadingIn = true;
			SetVisible( true );
		}
	}

	void Update( float flFrameTime )
	{
		if ( m_bFadingIn )
		{
			m_flBlurTime = MIN( m_flBlurTime + flFrameTime, m_flBlurFadeTime );
			if ( m_flBlurTime >= m_flBlurFadeTime - FLT_EPSILON )
			{
				m_flBlurTime = m_flBlurFadeTime;
				m_bFadingOut = false;
				m_bFadingIn = false;
			}
		}
		else if ( m_bFadingOut )
		{
			m_flBlurTime = MAX( m_flBlurTime - flFrameTime, 0.0f );
			if ( m_flBlurTime <= FLT_EPSILON )
			{
				m_flBlurTime = 0.0f;
				m_bFadingOut = false;
				m_bFadingIn = false;
				SetVisible( false );
			}
		}
	}

private:
	float m_flBlurTime;
	float m_flBlurFadeTime;
	bool m_bFadingOut;
	bool m_bFadingIn;

	IMaterial *m_pFadeBlur;
	IMaterial *m_pBlurX;
	IMaterial *m_pBlurY;
	IMaterial *m_pDownsample;
	ITexture *m_pFullFrameFB;
	ITexture *m_pSmallFB0;
	ITexture *m_pSmallFB1;
};

#endif // BLURPANEL_H

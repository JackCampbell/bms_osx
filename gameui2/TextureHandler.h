//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: A vgui surface texture with a delayed alpha fade
//
//===========================================================================//

#ifndef TEXTUREHANDLER_H
#define TEXTUREHANDLER_H
#pragma once

#include "vgui/ISurface.h"
#include "vgui_controls/Controls.h"
#include "mathlib/mathlib.h"
#include "Color.h"

class CTextureHandler
{
public:
	CTextureHandler()
	{
		m_flDelay = 0.0f;
		m_flTime = 0.0f;
		m_flFadeTime = 0.0f;
		m_flStartAlpha = 0.0f;
		m_flEndAlpha = 1.0f;
		m_flWideScale = 1.0f;
		m_flTallScale = 1.0f;
		m_nTextureID = -1;
	}

	virtual ~CTextureHandler() = default;

	void SetTexture( const char *pszTexture )
	{
		if ( m_nTextureID != -1 )
		{
			vgui::surface()->DestroyTextureID( m_nTextureID );
			m_nTextureID = -1;
		}

		m_nTextureID = vgui::surface()->DrawGetTextureId( pszTexture );
		if ( m_nTextureID == -1 )
		{
			m_nTextureID = vgui::surface()->CreateNewTextureID();
			vgui::surface()->DrawSetTextureFile( m_nTextureID, pszTexture, true, false );
		}
	}

	bool IsValid() const
	{
		return m_nTextureID != -1;
	}

	float GetAlpha() const
	{
		return RemapValClamped( m_flTime, m_flFadeTime, 0.0f, m_flStartAlpha, m_flEndAlpha );
	}

	void SetScale( float flWideScale, float flTallScale )
	{
		m_flWideScale = flWideScale;
		m_flTallScale = flTallScale;
	}

	void StartFade( float flDelay, float flFadeTime, float flStartAlpha, float flEndAlpha )
	{
		m_flDelay = flDelay;
		m_flTime = flFadeTime;
		m_flFadeTime = flFadeTime;
		m_flStartAlpha = flStartAlpha;
		m_flEndAlpha = flEndAlpha;
	}

	void StopFade()
	{
		m_flDelay = 0.0f;
		m_flTime = 0.0f;
	}

	bool IsFading() const
	{
		return m_flTime > FLT_EPSILON;
	}

	void Update( float flFrameTime )
	{
		if ( m_flDelay > FLT_EPSILON )
		{
			m_flDelay = max( 0.0f, m_flDelay - flFrameTime );
		}
		else if ( m_flTime > FLT_EPSILON )
		{
			m_flTime = max( 0.0f, m_flTime - flFrameTime );
		}
	}

	void Paint( int x, int y, int wide, int tall, const Color &color )
	{
		if ( IsValid() )
		{
			Paint( x, y, wide, tall, color, GetAlpha() );
		}
	}

	void Paint( int x, int y, int wide, int tall, const Color &color, float flAlpha )
	{
		if ( IsValid() && flAlpha > FLT_EPSILON )
		{
			vgui::surface()->DrawSetColor( color.r(), color.g(), color.b(), RoundFloatToInt( color.a() * flAlpha ) );
			vgui::surface()->DrawSetTexture( m_nTextureID );
			vgui::surface()->DrawTexturedRect( x, y, x + wide * m_flWideScale, y + tall * m_flTallScale );
		}
	}

	float m_flDelay;
	float m_flTime;
	float m_flFadeTime;
	float m_flStartAlpha;
	float m_flEndAlpha;
	float m_flWideScale;
	float m_flTallScale;
	int m_nTextureID;
};

#endif // TEXTUREHANDLER_H

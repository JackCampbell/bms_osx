//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Ref-counted image that draws one texture file at a position, offset and size.
//
//=============================================================================//

#include <vgui/IImage.h>
#include <vgui/ISurface.h>
#include <vgui_controls/Controls.h>
#include <vgui_controls/StaticImage.h>
#include "tier1/refcount.h"
#include "Color.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

using namespace vgui;

StaticImage::StaticImage( const char *pszFileName, bool bHardwareFiltered )
{
	m_nTextureId = surface()->DrawGetTextureId( pszFileName );
	if ( m_nTextureId == -1 )
	{
		m_nTextureId = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nTextureId, pszFileName, bHardwareFiltered, false );
	}

	int wide, tall;
	surface()->DrawGetTextureSize( m_nTextureId, wide, tall );

	m_nOffsetX = 0;
	m_nOffsetY = 0;
	m_Color = Color( 255, 255, 255, 255 );
	m_nWide = wide;
	m_nX = 0;
	m_nY = 0;
	m_bVisible = true;
	m_nTall = tall;
}

void StaticImage::GetContentSize( int &wide, int &tall )
{
	surface()->DrawGetTextureSize( m_nTextureId, wide, tall );
}

void StaticImage::GetSize( int &wide, int &tall )
{
	wide = m_nWide;
	tall = m_nTall;
}

void StaticImage::SetSize( int wide, int tall )
{
	m_nWide = wide;
	m_nTall = tall;
}

void StaticImage::GetPos( int &x, int &y )
{
	x = m_nX;
	y = m_nY;
}

void StaticImage::SetPos( int x, int y )
{
	m_nX = x;
	m_nY = y;
}

void StaticImage::SetOffset( int x, int y )
{
	m_nOffsetX = x;
	m_nOffsetY = y;
}

void StaticImage::SetColor( Color col )
{
	m_Color = col;
}

void StaticImage::SetAlpha( float flAlpha )
{
	m_Color[3] = flAlpha;
}

void StaticImage::Paint()
{
	if ( !m_bVisible )
		return;

	surface()->DrawSetColor( m_Color );
	surface()->DrawSetTexture( m_nTextureId );

	surface()->DrawTexturedRect( m_nX + m_nOffsetX, m_nY + m_nOffsetY, m_nWide + m_nX + m_nOffsetX, m_nTall + m_nY + m_nOffsetY );
}

void StaticImage::SetVisible( bool bVisible )
{
	m_bVisible = bVisible;
}

bool StaticImage::Evict()
{
	return false;
}

int StaticImage::GetNumFrames()
{
	return 0;
}

void StaticImage::SetFrame( int nFrame )
{
}

HTexture StaticImage::GetID()
{
	return 0;
}

void StaticImage::SetRotation( int iRotation )
{
}

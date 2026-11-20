//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "TGAImagePanel.h"
#include "bitmap/tgaloader.h"
#include "vgui/ISurface.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

CTGAImagePanel::CTGAImagePanel( vgui::Panel *parent, const char *name ) : BaseClass( parent, name )
{
	m_iTextureID = -1;
	m_bHasValidTexture = false;
	m_bLoadedTexture = false;
	m_bScaleToPanel = false;
	m_nScaledTall = 0;
	m_nScaledWide = 0;
	m_szTGAName[0] = 0;

	SetPaintBackgroundEnabled( false );
}

CTGAImagePanel::~CTGAImagePanel()
{
	// release the texture memory
	if ( vgui::surface() && m_iTextureID != -1 )
	{
		vgui::surface()->DestroyTextureID( m_iTextureID );
		m_iTextureID = -1;
	}
}

void CTGAImagePanel::SetTGA( const char *filename )
{
	Q_snprintf( m_szTGAName, sizeof(m_szTGAName), "//MOD/%s", filename );
}

void CTGAImagePanel::SetTGANonMod( const char *filename )
{
	V_strcpy_safe( m_szTGAName, filename );
}

void ResampleRGBA8888( const unsigned char *pSrc, int nSrcWide, int nSrcTall, int nDstWide, int nDstTall, CUtlMemory<unsigned char> &dst )
{
	dst.EnsureCapacity( nDstWide * nDstTall * 4 );

	// crop the source to the destination's aspect ratio, centered
	float flDstTall = nDstTall;
	float flDstWide = nDstWide;
	float flCropWide = nSrcWide;
	float flCropTall = nSrcTall;
	float flOffsetX, flOffsetY;
	if ( flDstTall * flCropWide > flDstWide * flCropTall )
	{
		float flWide = ( flDstWide * flCropTall ) / flDstTall;
		flOffsetX = ( flCropWide - flWide ) * 0.5f;
		flOffsetY = 0.0f;
		flCropWide = flWide;
	}
	else
	{
		float flTall = ( flDstTall * flCropWide ) / flDstWide;
		flOffsetY = ( flCropTall - flTall ) * 0.5f;
		flOffsetX = 0.0f;
		flCropTall = flTall;
	}

	for ( int y = 0; y < nDstTall; y++ )
	{
		int y0 = clamp( (int)( y * ( flCropTall / flDstTall ) + flOffsetY ), 0, nSrcTall - 1 );
		int y1 = clamp( (int)( ( y + 1 ) * ( flCropTall / flDstTall ) + flOffsetY ), y0 + 1, nSrcTall );

		for ( int x = 0; x < nDstWide; x++ )
		{
			int x0 = clamp( (int)( x * ( flCropWide / flDstWide ) + flOffsetX ), 0, nSrcWide - 1 );
			int x1 = clamp( (int)( ( x + 1 ) * ( flCropWide / flDstWide ) + flOffsetX ), x0 + 1, nSrcWide );

			int sum[4] = { 0, 0, 0, 0 };
			for ( int sy = y0; sy < y1; sy++ )
			{
				const unsigned char *pPixel = &pSrc[ ( sy * nSrcWide + x0 ) * 4 ];
				for ( int sx = x0; sx < x1; sx++ )
				{
					sum[0] += pPixel[0];
					sum[1] += pPixel[1];
					sum[2] += pPixel[2];
					sum[3] += pPixel[3];
					pPixel += 4;
				}
			}

			int nCount = ( x1 - x0 ) * ( y1 - y0 );
			unsigned char *pDst = &dst[ ( y * nDstWide + x ) * 4 ];
			for ( int c = 0; c < 4; c++ )
			{
				pDst[c] = sum[c] / nCount;
			}
		}
	}
}

void CTGAImagePanel::Paint()
{
	int wide, tall;
	GetSize( wide, tall );

	// reload when the panel was resized
	if ( m_bScaleToPanel && m_bLoadedTexture && ( m_nScaledWide != wide || m_nScaledTall != tall ) )
	{
		m_bLoadedTexture = false;
		if ( m_iTextureID != -1 )
		{
			surface()->DestroyTextureID( m_iTextureID );
			m_iTextureID = -1;
		}
	}

	if ( !m_bLoadedTexture )
	{
		m_bLoadedTexture = true;
		// get a texture id, if we haven't already
		if ( m_iTextureID == -1 )
		{
			m_iTextureID = vgui::surface()->CreateNewTextureID( true );
			if ( !m_bScaleToPanel )
			{
				SetSize( 180, 100 );
			}
		}

		// load the file
		CUtlMemory<unsigned char> tga;
		if ( TGALoader::LoadRGBA8888( m_szTGAName, tga, m_iImageWidth, m_iImageHeight ) )
		{
			if ( m_bScaleToPanel )
			{
				GetSize( wide, tall );
				m_nScaledWide = wide;
				m_nScaledTall = tall;
				if ( wide > 0 && tall > 0 )
				{
					CUtlMemory<unsigned char> scaled;
					ResampleRGBA8888( tga.Base(), m_iImageWidth, m_iImageHeight, wide, tall, scaled );
					surface()->DrawSetTextureRGBAEx( m_iTextureID, scaled.Base(), wide, tall, IMAGE_FORMAT_RGBA8888 );
				}
				m_bHasValidTexture = ( wide > 0 && tall > 0 );
			}
			else
			{
				// set the textureID
				surface()->DrawSetTextureRGBA( m_iTextureID, tga.Base(), m_iImageWidth, m_iImageHeight, false, true );
				m_bHasValidTexture = true;
				// set our size to be the size of the tga
				SetSize( m_iImageWidth, m_iImageHeight );
			}
		}
		else
		{
			m_bHasValidTexture = false;
		}
	}

	// draw the image
	if ( m_bHasValidTexture && m_bScaleToPanel )
	{
		surface()->DrawSetTexture( m_iTextureID );
		surface()->DrawSetColor( 255, 255, 255, 255 );
		surface()->DrawTexturedRect( 0, 0, m_nScaledWide, m_nScaledTall );
	}
	else if ( m_bHasValidTexture )
	{
		surface()->DrawGetTextureSize( m_iTextureID, wide, tall );
		surface()->DrawSetTexture( m_iTextureID );
		surface()->DrawSetColor( 255, 255, 255, 255 );
		surface()->DrawTexturedRect( 0, 0, wide, tall );
	}
	else
	{
		// draw a black fill instead
		wide = 180, tall = 100;
		surface()->DrawSetColor( 0, 0, 0, 255 );
		surface()->DrawFilledRect( 0, 0, wide, tall );
	}
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Ref-counted image that draws one texture file at a position, offset and size.
//
//=============================================================================//

#ifndef STATICIMAGE_H
#define STATICIMAGE_H

#ifdef _WIN32
#pragma once
#endif

#include <vgui/IImage.h>
#include "tier1/refcount.h"
#include "Color.h"

class StaticImage : public CRefCounted<>, public vgui::IImage
{
public:
	StaticImage( const char *pszFileName, bool bHardwareFiltered );

	virtual void GetContentSize( int &wide, int &tall );
	virtual void GetSize( int &wide, int &tall );
	virtual void SetSize( int wide, int tall );
	virtual void GetPos( int &x, int &y );
	virtual void SetPos( int x, int y );
	virtual void SetOffset( int x, int y );
	virtual void SetColor( Color col );
	virtual void SetAlpha( float flAlpha );
	virtual void Paint();
	virtual void SetVisible( bool bVisible );
	virtual bool Evict();
	virtual int GetNumFrames();
	virtual void SetFrame( int nFrame );
	virtual vgui::HTexture GetID();
	virtual void SetRotation( int iRotation );

private:
	Color m_Color;
	int m_nTextureId;
	int m_nX;
	int m_nY;
	int m_nOffsetX;
	int m_nOffsetY;
	int m_nWide;
	int m_nTall;
	int m_bVisible;
};

#endif // STATICIMAGE_H

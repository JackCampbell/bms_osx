//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: StaticImage, the ref-counted material image Black Mesa's HUD uses (retail client.so
//			link 731, library tail; source not available). Only what the HUD files need, with the
//			retail layout: 0x30 bytes, vgui::IImage at +8, constructor ( file, hardware filter ),
//			primary vtable slot 5 sets the size and slot 9 the color.
//
//=============================================================================//

#ifndef HUD_STATICIMAGE_H
#define HUD_STATICIMAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "tier1/refcount.h"
#include "vgui/IImage.h"

class StaticImage : public CRefCounted<>, public vgui::IImage
{
public:
	StaticImage( const char *pszFileName, bool bHardwareFiltered );

	virtual void		Paint();
	virtual void		SetPos( int x, int y );
	virtual void		SetSize( int wide, int tall );
	virtual void		GetContentSize( int &wide, int &tall );
	virtual void		GetSize( int &wide, int &tall );
	virtual bool		Evict();
	virtual void		SetColor( Color col );
	virtual int			GetNumFrames();
	virtual void		SetFrame( int nFrame );
	virtual vgui::HTexture GetID();
	virtual void		SetRotation( int iRotation );

private:
	char				m_Data[0x30 - 12];
};

#endif // HUD_STATICIMAGE_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Cache of the weapon, ammo and item icons used by the HUD (vgui/hud/*)
//
//=============================================================================//

#ifndef HUD_IMAGECACHE_H
#define HUD_IMAGECACHE_H
#ifdef _WIN32
#pragma once
#endif

enum HudImageType_t
{
	HUDIMAGE_WEAPON = 0,
	HUDIMAGE_AMMO,
	HUDIMAGE_ITEM,

	HUDIMAGE_TYPE_COUNT
};

// surface texture id of the icon, -1 if it doesn't exist
int GetHudImageTextureID( int nType, int nID );

// $horizontal_scale / $vertical_scale of the icon's material (1 if unset)
void GetHudImageScale( int nType, int nID, float *pflHorizontal, float *pflVertical );

#endif // HUD_IMAGECACHE_H

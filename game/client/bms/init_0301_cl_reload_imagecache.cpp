//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Cache of the weapon, ammo and item icons used by the HUD. The icon is the material
//			vgui/hud/<weapon or item class> or vgui/hud/ammo_<ammo name>. Its .vmt may set $horizontal_scale
//			and $vertical_scale to stretch the icon on the HUD.
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "tier1/fmtstr.h"
#include "bms_shareddefs.h"
#include "hud_imagecache.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// 1 prints the material name of each icon as it is loaded
ConVar hud_image_cache_debug( "hud_image_cache_debug", "0", 0 );

static const int s_nHudImageCount[HUDIMAGE_TYPE_COUNT] = { WEAPON_MAX, AMMO_MAX, ITEM_MAX };

class CCommonHudImageCache : public CAutoGameSystem
{
public:
	CCommonHudImageCache();
	virtual ~CCommonHudImageCache();

	static bool IsValidID( int nType, int nID )
	{
#ifdef _MSC_VER
		if ( nType == HUDIMAGE_WEAPON )
		{
			if ( nID == WEAPON_HEADCRAB )
				return false;
			return nID >= 0 && nID <= WEAPON_MAX - 1;
		}
		else if ( nType == HUDIMAGE_AMMO )
		{
			// 9mm to snark. A new ammo type needs a higher limit here and in GetImageName().
			return nID >= 1 && nID <= 12;
		}
		else if ( nType == HUDIMAGE_ITEM )
		{
			// item_syringe and prop_soda have no icon
			if ( nID == 26 || nID == 28 )
				return false;
			return nID >= 0 && nID <= ITEM_MAX - 1;
		}
		return false;
#else
		if ( nType == HUDIMAGE_WEAPON )
		{
			if ( nID == WEAPON_HEADCRAB )
				return false;
			if ( nID < 0 || nID >= WEAPON_MAX )
				return false;
		}
		else if ( nType == HUDIMAGE_AMMO )
		{
			if ( nID >= 1 && nID <= 12 )
				return true;
			return false;
		}
		else if ( nType == HUDIMAGE_ITEM )
		{
			if ( nID == 26 || nID == 28 )
				return false;
			if ( nID < 0 || nID >= ITEM_MAX )
				return false;
		}
		else
		{
			return false;
		}
		return true;
#endif
	}

	const char *GetImageName( int nType, int nID );
	void CacheImage( int nType, int nID );
	void Reload();

	int GetTextureID( int nType, int nID )
	{
		if ( !IsValidID( nType, nID ) )
			return -1;

		if ( !m_pExists[nType][nID] )
			return -1;

		if ( m_pTextureID[nType][nID] == -1 )
		{
			CacheImage( nType, nID );
		}

		return m_pTextureID[nType][nID];
	}

	void GetScale( int nType, int nID, float *pflHorizontal, float *pflVertical )
	{
		if ( IsValidID( nType, nID ) )
		{
			if ( m_pTextureID[nType][nID] == -1 )
			{
				CacheImage( nType, nID );
			}

			*pflHorizontal = m_pHorizontalScale[nType][nID];
			*pflVertical = m_pVerticalScale[nType][nID];
			return;
		}

		*pflHorizontal = 1.0f;
		*pflVertical = 1.0f;
	}

	int		*m_pTextureID[HUDIMAGE_TYPE_COUNT];
	float	*m_pVerticalScale[HUDIMAGE_TYPE_COUNT];
	float	*m_pHorizontalScale[HUDIMAGE_TYPE_COUNT];
	bool	*m_pExists[HUDIMAGE_TYPE_COUNT];
};

CCommonHudImageCache g_HudImageCache;

// Needed after adding a missing icon while the game runs: a material that was not found is not tried again
CON_COMMAND_F( cl_reload_imagecache, "", FCVAR_CHEAT )
{
	g_HudImageCache.Reload();
}

void CCommonHudImageCache::Reload()
{
	for ( int i = 0; i < HUDIMAGE_TYPE_COUNT; i++ )
	{
		int nCount = s_nHudImageCount[i];
		for ( int j = 0; j < nCount; j++ )
		{
			CacheImage( i, j );
		}
	}
}

int GetHudImageTextureID( int nType, int nID )
{
	return g_HudImageCache.GetTextureID( nType, nID );
}

void GetHudImageScale( int nType, int nID, float *pflHorizontal, float *pflVertical )
{
	g_HudImageCache.GetScale( nType, nID, pflHorizontal, pflVertical );
}

CCommonHudImageCache::~CCommonHudImageCache()
{
	for ( int i = 0; i < HUDIMAGE_TYPE_COUNT; i++ )
	{
		delete m_pTextureID[i];
		delete m_pVerticalScale[i];
		delete m_pHorizontalScale[i];
	}
}

CCommonHudImageCache::CCommonHudImageCache() : CAutoGameSystem( "HudImageCache" )
{
	for ( int i = 0; i < HUDIMAGE_TYPE_COUNT; i++ )
	{
		int nCount = s_nHudImageCount[i];

		m_pTextureID[i] = new int[nCount];
		m_pVerticalScale[i] = new float[nCount];
		m_pHorizontalScale[i] = new float[nCount];
		m_pExists[i] = new bool[nCount];

		for ( int j = 0; j < nCount; j++ )
		{
			m_pTextureID[i][j] = -1;
			m_pVerticalScale[i][j] = 1.0f;
			m_pHorizontalScale[i][j] = 1.0f;
			m_pExists[i][j] = true;
		}
	}
}

const char *CCommonHudImageCache::GetImageName( int nType, int nID )
{
	if ( nType == HUDIMAGE_WEAPON )
	{
		if ( nID == WEAPON_HEADCRAB || nID < 0 || nID > WEAPON_MAX - 1 )
			return NULL;
		return WeaponIDToClassname( nID );
	}
	else if ( nType == HUDIMAGE_AMMO )
	{
		if ( nID < 1 || nID > 12 )
			return NULL;
		return AmmoIDToAmmoName( nID );
	}
	else if ( nType == HUDIMAGE_ITEM )
	{
		if ( nID == 26 || nID == 28 || nID < 0 || nID > ITEM_MAX - 1 )
			return NULL;
		return ItemIDToClassname( nID );
	}
	return NULL;
}

void CCommonHudImageCache::CacheImage( int nType, int nID )
{
	const char *pszName = GetImageName( nType, nID );
	if ( !pszName || !pszName[0] )
		return;

	CFmtStr szPath;
	if ( nType == HUDIMAGE_AMMO )
	{
		szPath.sprintf( "%sammo_%s", "vgui/hud/", pszName );
	}
	else
	{
		szPath.sprintf( "%s%s", "vgui/hud/", pszName );
	}

	if ( hud_image_cache_debug.GetBool() )
	{
		Msg( "CacheResourceImage %s\n", szPath.Access() );
	}

	m_pTextureID[nType][nID] = vgui::surface()->DrawGetTextureId( szPath );

	IMaterial *pMaterial = materials->FindMaterial( szPath, TEXTURE_GROUP_VGUI, false );
	if ( !pMaterial || pMaterial->IsErrorMaterial() )
	{
		m_pExists[nType][nID] = false;
		return;
	}

	bool bFound = false;
	IMaterialVar *pVar = pMaterial->FindVar( "$horizontal_scale", &bFound, false );
	m_pHorizontalScale[nType][nID] = bFound ? pVar->GetFloatValue() : 1.0f;

	pVar = pMaterial->FindVar( "$vertical_scale", &bFound, false );
	m_pVerticalScale[nType][nID] = bFound ? pVar->GetFloatValue() : 1.0f;

	if ( m_pVerticalScale[nType][nID] <= 0.0f )
	{
		m_pVerticalScale[nType][nID] = 1.0f;
	}

	if ( m_pHorizontalScale[nType][nID] <= 0.0f )
	{
		m_pHorizontalScale[nType][nID] = 1.0f;
	}

	if ( m_pTextureID[nType][nID] == -1 )
	{
		m_pTextureID[nType][nID] = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_pTextureID[nType][nID], szPath, true, false );
	}

	m_pExists[nType][nID] = true;
}

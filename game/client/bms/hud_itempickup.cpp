//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Weapon, ammo and item pickup notices (icon plus localized name). CHudItemPickup in
//			scripts/hudlayout.res. Driven by the "item_pickup" event, unless it has "silent" set. The name
//			comes from the token #<classname>, or #ammo_<name> for ammo.
//
//=============================================================================//

#include "cbase.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "clientmode_bmsnormal.h"
#include "c_bms_player.h"
#include "bms_shareddefs.h"
#include "hud_imagecache.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui/ISurface.h"
#include "vgui/ILocalize.h"
#include "tier1/fmtstr.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

// The life of a notice in seconds: from bright to normal, normal, fading out. The last one is the time it takes
// to slide in from the right.
ConVar hud_item_bright_time( "hud_item_bright_time", "1", FCVAR_DEVELOPMENTONLY );
ConVar hud_item_idle_time( "hud_item_idle_time", "3", FCVAR_DEVELOPMENTONLY );
ConVar hud_item_fade_time( "hud_item_fade_time", "1", FCVAR_DEVELOPMENTONLY );
ConVar hud_item_move_finish_time( "hud_item_move_finish_time", "0.1", FCVAR_DEVELOPMENTONLY );

enum
{
	PICKUP_WEAPON = 0,
	PICKUP_AMMO,
	PICKUP_ITEM,
};

class CHudItemPickup : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHudItemPickup, vgui::EditablePanel );

public:
	CHudItemPickup( const char *pElementName ) : CHudElement( pElementName ), BaseClass( GetClientModeBlackMesaNormal()->GetViewport(), pElementName )
	{
		m_nContentTall = 0;
		SetHiddenBits( HIDEHUD_HEALTH | HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT );
		UnregisterForRenderGroup( "nopostprocess" );

		m_iBucketXGap = 0;
		m_iBucketYGap = 0;
		m_iWeaponImageHeight = 0;
#ifndef _MSC_VER
		m_iWeaponImageWidth = 0;
#endif
		m_iAmmoImageHeight = 0;
		m_iAmmoImageWidth = 0;
		m_iItemImageHeight = 0;
#ifdef _MSC_VER
		m_iWeaponImageWidth = 0;
#endif
		m_hFont = 0;
	}

	virtual void Init( void );

#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void UpdateTeamColors( void )
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clrTeam;
		if ( pPlayer )
		{
			pPlayer->GetTeamColor( clrTeam );
			m_cNormalColor.SetColor( clrTeam.r(), clrTeam.g(), clrTeam.b(), m_cNormalColor.a() );
			m_cBrightColor.SetColor( clrTeam.r(), clrTeam.g(), clrTeam.b(), m_cBrightColor.a() );
		}
	}

	virtual void Reset( void )
	{
		m_nContentTall = 0;
		m_Items.RemoveAll();

		if ( g_pGameRules && g_pGameRules->IsTeamplay() )
		{
			UpdateTeamColors();
		}
		else if ( gHUD.m_pHudLayout )
		{
			if ( gHUD.m_pHudLayout->FindKey( "CHudItemPickup" ) )
			{
				ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudItemPickup" ) );
			}
		}
	}

	virtual bool ShouldDraw( void )
	{
		return CHudElement::ShouldDraw() && m_Items.Count() != 0;
	}

	virtual void FireGameEvent( IGameEvent *event )
	{
		if ( Q_strcmp( "item_pickup", event->GetName() ) == 0 )
		{
			int iUserID = event->GetInt( "userid", -1 );
			int iItemID = event->GetInt( "itemid", -1 );
			int iAmmoID = event->GetInt( "ammoid", -1 );
			int iWeaponID = event->GetInt( "weaponid", -1 );
			int iCount = event->GetInt( "count", 0 );
			bool bSilent = event->GetBool( "silent", false );

			C_BasePlayer *pPlayer = UTIL_PlayerByUserId( iUserID );
			if ( pPlayer && pPlayer->IsLocalPlayer() )
			{
				if ( !bSilent )
				{
					// These limits have to grow with the weapon, ammo and item lists in bms_shareddefs.h
					if ( iWeaponID >= 0 && iWeaponID < 16 )
					{
						AddPickup( iWeaponID, PICKUP_WEAPON, iCount );
					}
					else if ( iAmmoID > 0 && iAmmoID <= 16 )
					{
						AddPickup( iAmmoID, PICKUP_AMMO, iCount );
					}
					else if ( iItemID >= 0 && iItemID < 30 )
					{
						AddPickup( iItemID, PICKUP_ITEM, iCount );
					}
				}
			}
		}
	}

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );
	}

	virtual void Paint( void )
	{
		for ( int i = m_Items.Count() - 1; i >= 0; i-- )
		{
			if ( gpGlobals->curtime > m_Items[i].m_flFadeTime )
			{
				// Takes off the icon only, not the text and gap that AddPickup() added. The total grows until Reset(), and
				// notices are dropped too early after a while.
				m_nContentTall -= m_Items[i].m_iTall;
				m_nContentTall = MAX( m_nContentTall, 0 );
				m_Items.Remove( i );
			}
		}

		int xRight = GetWide() - m_iBucketXGap;
		int y = 0;
		for ( int i = 0; i < m_Items.Count(); i++ )
		{
			PickupItem_t &item = m_Items[i];
			int wide = item.m_iWide;
			int tall = item.m_iTall;

			float flMove = MIN( ( gpGlobals->curtime - item.m_flStartTime ) / ( item.m_flMoveTime - item.m_flStartTime ), 1.0f );
			int x = RoundFloatToInt( Lerp( clamp( sqrt( flMove ), 0.0f, 1.0f ), (float)xRight, (float)( xRight - wide ) ) );

			Color clr = m_cNormalColor;
			if ( gpGlobals->curtime < item.m_flBrightEndTime )
			{
				for ( int c = 0; c < 4; c++ )
				{
					clr[c] = RoundFloatToInt( RemapValClamped( gpGlobals->curtime, item.m_flBrightEndTime, item.m_flStartTime, m_cNormalColor[c], m_cBrightColor[c] ) );
				}
			}
			else if ( gpGlobals->curtime > item.m_flIdleEndTime )
			{
				clr[3] = RoundFloatToInt( RemapValClamped( gpGlobals->curtime, item.m_flIdleEndTime, item.m_flFadeTime, m_cNormalColor[3], 0.0f ) );
			}

			int textTall = 0;
			if ( item.m_wszText[0] )
			{
				int textLen = UTIL_ComputeStringWidth( m_hFont, item.m_wszText );
				if ( textLen > 0 )
				{
					int w, h;
					surface()->GetTextSize( m_hFont, item.m_wszText, w, h );
					int textX = xRight - w;
					textTall = h;
					surface()->DrawSetTextFont( m_hFont );
					surface()->DrawSetTextColor( clr.r(), clr.g(), clr.b(), clr.a() * flMove );
					surface()->DrawSetTextPos( textX, y );
					surface()->DrawPrintText( item.m_wszText, textLen );
				}
			}

			surface()->DrawSetTexture( item.m_iTexture );
			surface()->DrawSetColor( clr );
			surface()->DrawTexturedRect( x, y + textTall, x + wide, y + textTall + tall );

			y += tall + m_iBucketYGap + textTall;
		}
	}

private:
	struct PickupItem_t
	{
		int		m_iID;
		int		m_iCount;
		int		m_iType;
		int		m_iTexture;
		int		m_iWide;
		int		m_iTall;
		float	m_flStartTime;
		float	m_flBrightEndTime;
		float	m_flIdleEndTime;
		float	m_flFadeTime;
		float	m_flMoveTime;
		wchar_t	m_wszText[256];
	};

	void AddPickup( int iID, int iType, int iCount )
	{
		PickupItem_t item;
		item.m_iID = iID;
		item.m_iType = iType;
		item.m_iCount = iCount;
		item.m_flStartTime = gpGlobals->curtime;
		item.m_flBrightEndTime = item.m_flStartTime + hud_item_bright_time.GetFloat();
		item.m_flIdleEndTime = item.m_flBrightEndTime + hud_item_idle_time.GetFloat();
		item.m_flFadeTime = item.m_flIdleEndTime + hud_item_fade_time.GetFloat();
		item.m_flMoveTime = item.m_flStartTime + hud_item_move_finish_time.GetFloat();

		item.m_iTexture = GetHudImageTextureID( item.m_iType, item.m_iID );
		// No icon, no notice
		if ( item.m_iTexture == -1 )
			return;

		float flScaleX = 1.0f;
		float flScaleY = 1.0f;
		GetHudImageScale( item.m_iType, item.m_iID, &flScaleX, &flScaleY );

		item.m_iWide = XRES( 16 );
		item.m_iTall = XRES( 16 );

		switch ( item.m_iType )
		{
		case PICKUP_WEAPON:
			item.m_iWide = m_iWeaponImageWidth;
			item.m_iTall = m_iWeaponImageHeight;
			break;
		case PICKUP_AMMO:
			item.m_iWide = m_iAmmoImageWidth;
			item.m_iTall = m_iAmmoImageHeight;
			break;
		default:
			item.m_iWide = m_iItemImageWidth;
			item.m_iTall = m_iItemImageHeight;
			break;
		}

		item.m_iWide = RoundFloatToInt( item.m_iWide * flScaleX );
		item.m_iTall = RoundFloatToInt( item.m_iTall * flScaleY );
		m_nContentTall = m_nContentTall + item.m_iTall + m_iBucketYGap;
		item.m_wszText[0] = 0;

		if ( item.m_iType == PICKUP_AMMO )
		{
			const wchar_t *pwszAmmo = g_pVGuiLocalize->Find( CFmtStr( "#ammo_%s", AmmoIDToAmmoName( item.m_iID ) ) );
			if ( pwszAmmo && pwszAmmo[0] )
			{
#ifdef PLATFORM_64BITS
				wchar_t wszCount[12];
#else
				wchar_t wszCount[4];
#endif
				_snwprintf( wszCount, ARRAYSIZE( wszCount ), L"%i", item.m_iCount );
				m_nContentTall += surface()->GetFontTall( m_hFont );
				g_pVGuiLocalize->ConstructString( item.m_wszText, sizeof( item.m_wszText ), g_pVGuiLocalize->Find( "#ammo_display_pickup" ), 2, wszCount, pwszAmmo );
			}
		}
		else if ( item.m_iType == PICKUP_WEAPON )
		{
			char szToken[64];
			V_snprintf( szToken, sizeof( szToken ), "#%s", WeaponIDToClassname( item.m_iID ) );
			const wchar_t *pwszName = g_pVGuiLocalize->Find( szToken );
			if ( pwszName && pwszName[0] )
			{
				m_nContentTall += surface()->GetFontTall( m_hFont );
				V_wcsncpy( item.m_wszText, pwszName, sizeof( item.m_wszText ) );
			}
		}
		else
		{
			char szToken[64];
			V_snprintf( szToken, sizeof( szToken ), "#%s", ItemIDToClassname( item.m_iID ) );
			const wchar_t *pwszName = g_pVGuiLocalize->Find( szToken );
			if ( pwszName && pwszName[0] )
			{
				m_nContentTall += surface()->GetFontTall( m_hFont );
				V_wcsncpy( item.m_wszText, pwszName, sizeof( item.m_wszText ) );
			}
		}

		m_Items.AddToTail( item );

		while ( m_nContentTall > GetTall() && m_Items.Count() > 0 )
		{
			m_nContentTall = MAX( 0, m_nContentTall - m_Items[0].m_iTall );
			m_Items.Remove( 0 );
		}
	}

	int		m_nContentTall;
	CUtlVector< PickupItem_t > m_Items;

	CPanelAnimationVar( Color, m_cNormalColor, "NormalColor", "Orange" );
	CPanelAnimationVar( Color, m_cBrightColor, "BrightColor", "Orange" );
	CPanelAnimationVarAliasType( int, m_iBucketXGap, "BucketXGap", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iBucketYGap, "BucketYGap", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iWeaponImageWidth, "WeaponImageWidth", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iWeaponImageHeight, "WeaponImageHeight", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iAmmoImageWidth, "AmmoImageWidth", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iAmmoImageHeight, "AmmoImageHeight", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iItemImageWidth, "ItemImageWidth", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iItemImageHeight, "ItemImageHeight", "0", "proportional_int" );
	CPanelAnimationVar( vgui::HFont, m_hFont, "font", "Default" );
};

DECLARE_HUDELEMENT( CHudItemPickup );

void CHudItemPickup::Init( void )
{
	ListenForGameEvent( "item_pickup" );
}

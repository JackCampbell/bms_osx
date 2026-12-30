//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer freeze panel: who killed you, with what, and their health and armor. On screen while the
//			camera is frozen on the killer (OBS_MODE_FREEZECAM). Drawn in Paint(): 760 x 100 pixels at a screen
//			height of 1080, bottom centre. CHudFreezePanel in scripts/hudlayout.res only gives the full screen
//			area.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "igameresources.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui/ISurface.h"
#include "utlstring.h"
#include "bms_shareddefs.h"
#include "bms_ui_draw.h"
#include "hud_imagecache.h"
#include "hud_bms_player.h"
#include "clientmode_bmsnormal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;


class CHudFreezePanel : public vgui::EditablePanel, public CHudElement
{
	DECLARE_CLASS_SIMPLE( CHudFreezePanel, EditablePanel );

public:
	CHudFreezePanel( const char *pElementName );

	virtual void Init();
	virtual void Reset();
	virtual void FireGameEvent( IGameEvent *event );
	virtual bool ShouldDraw();

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void Paint();

private:
	int DrawWeaponIcon( int right, int centerY, int iTeam );
	CUtlString GetWeaponClassname( const char *pszWeapon );
	int GetWeaponIconTexture( const char *pszWeapon );
	bool IsWorldDeath( const char *pszWeapon );

	BmsUIStyle_t		m_Style;
	CBmsPlayerAvatar	m_Avatar;
	int					m_iTexHealth;
	int					m_iTexHEV;
	int					m_iTexDamageFall;
	int					m_iWeaponTexture;
	float				m_flIconScaleX;
	float				m_flIconScaleY;
	int					m_iKiller;
	int					m_iHealth;
	int					m_iArmor;
	bool				m_bShow;
};

void CHudFreezePanel::Init()
{
	ListenForGameEvent( "show_freezepanel" );
	ListenForGameEvent( "hide_freezepanel" );
	ListenForGameEvent( "player_death" );
}

void CHudFreezePanel::Reset()
{
	m_bShow = false;
}

bool CHudFreezePanel::ShouldDraw()
{
	return m_bShow;
}

void CHudFreezePanel::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	m_Style.ApplySchemeSettings( pScheme );
}

void CHudFreezePanel::Paint()
{
	IGameResources *gr = GameResources();
	if ( BmsUI_IsGameUIVisible() || !gr || m_iKiller <= 0 || m_iKiller > gpGlobals->maxClients || !gr->IsConnected( m_iKiller ) )
		return;

	int wide = BmsUI_YRes( 760 );
	int tall = BmsUI_YRes( 100 );
	int x = ( GetWide() - wide ) / 2;
	int y = GetTall() - BmsUI_YRes( 40 ) - tall;
	int centerY = y + tall / 2;

	Color clrTitle = BmsUI_GetTeamColor( gr->GetTeam( m_iKiller ), g_clrBmsUIOrange );
	Color clrText = BmsUI_GetTeamColor( gr->GetTeam( m_iKiller ), g_clrBmsUIWhite );

	int gap = BmsUI_YRes( 24 );
	int armorRight = x + wide - BmsUI_YRes( 26 );
	int healthRight = armorRight - BmsUI_GetCounterWide( m_Style, m_iArmor ) - gap;
	int iconRight = healthRight - BmsUI_GetCounterWide( m_Style, m_iHealth ) - gap;

	int iTeam = gr->GetTeam( m_iKiller );
	int iconWide = DrawWeaponIcon( -1, centerY, iTeam );
	BmsUI_DrawPlayerPanel( m_Style, m_Avatar, x, y, wide, tall, clrTitle, "#BMS_Spec_KilledBy", m_iKiller, clrText, iconRight - iconWide );
	DrawWeaponIcon( iconRight, centerY, iTeam );

	BmsUI_DrawCounter( m_Style, healthRight, centerY, m_iHealth, m_iTexHealth, iTeam );
	BmsUI_DrawCounter( m_Style, armorRight, centerY, m_iArmor, m_iTexHEV, iTeam );
}

CHudFreezePanel::CHudFreezePanel( const char *pElementName ) : EditablePanel( GetClientModeBlackMesaNormal()->GetViewport(), pElementName ), CHudElement( pElementName )
{
	UnregisterForRenderGroup( "nopostprocess" );
	SetHiddenBits( 0 );
	SetScheme( "ClientScheme" );
	SetMouseInputEnabled( false );
	SetKeyBoardInputEnabled( false );

	m_iWeaponTexture = -1;
	m_flIconScaleX = m_flIconScaleY = 1.0f;
	m_iKiller = 0;
	m_iHealth = m_iArmor = 0;
	m_bShow = false;

	m_iTexHealth = surface()->CreateNewTextureID();
	surface()->DrawSetTextureFile( m_iTexHealth, "vgui/hud/hud_health_overlay", true, false );
	m_iTexHEV = surface()->CreateNewTextureID();
	surface()->DrawSetTextureFile( m_iTexHEV, "vgui/hud/hud_hev_overlay", true, false );
	m_iTexDamageFall = surface()->CreateNewTextureID();
	surface()->DrawSetTextureFile( m_iTexDamageFall, "vgui/hud/damage_fall", true, true );
}

DECLARE_HUDELEMENT_DEPTH( CHudFreezePanel, 50 );

int CHudFreezePanel::DrawWeaponIcon( int right, int centerY, int iTeam )
{
	if ( m_iWeaponTexture <= -1 )
		return 0;

	int maxTall = BmsUI_YRes( 52 );
	int tall = Min( RoundFloatToInt( maxTall * m_flIconScaleY ), maxTall );
	int wide = ( m_iWeaponTexture == m_iTexDamageFall ) ? tall : RoundFloatToInt( 2.857143f * m_flIconScaleX * tall );	// weapon icons are 20:7

	if ( right != -1 )
	{
		right -= wide;
		int y = centerY - tall / 2;
		surface()->DrawSetTexture( m_iWeaponTexture );
		surface()->DrawSetColor( BmsUI_GetTeamColorKeepAlpha( m_Style.m_clrOrange, iTeam ) );
		surface()->DrawTexturedRect( right, y, right + wide, y + tall );
	}

	return wide;
}

// From the "weapon" text of player_death to a weapon class. A new weapon whose projectile has a name of its own
// needs a line here, otherwise its kills show no icon.
CUtlString CHudFreezePanel::GetWeaponClassname( const char *pszWeapon )
{
	if ( !Q_strcmp( pszWeapon, "bolt" ) )
		return "weapon_crossbow";
	if ( !Q_strcmp( pszWeapon, "hornet" ) )
		return "weapon_hivehand";
	if ( !Q_strcmp( pszWeapon, "mp5_contact" ) )
		return "weapon_mp5";

	return CUtlString( "" ) + "weapon_" + pszWeapon;
}

int CHudFreezePanel::GetWeaponIconTexture( const char *pszWeapon )
{
	m_flIconScaleX = m_flIconScaleY = 1.0f;
	if ( IsWorldDeath( pszWeapon ) )
		return m_iTexDamageFall;

	CUtlString weapon = GetWeaponClassname( pszWeapon );
	int iWeaponID = ClassnameToWeaponID( weapon.Get() );
	if ( iWeaponID == -1 )
	{
		Msg( "Failed to find weapon ID for class \"%s\"\n", weapon.Get() );
		return -1;
	}

	GetHudImageScale( HUDIMAGE_WEAPON, iWeaponID, &m_flIconScaleX, &m_flIconScaleY );
	return GetHudImageTextureID( HUDIMAGE_WEAPON, iWeaponID );
}

void CHudFreezePanel::FireGameEvent( IGameEvent *event )
{
	const char *pszType = event->GetName();
	if ( !Q_strcmp( "player_death", pszType ) )
	{
		// Not limited to the local player's death: another kill before the panel appears replaces the icon
		m_iWeaponTexture = GetWeaponIconTexture( event->GetString( "weapon", "" ) );
		BmsUI_RequestAvatar( engine->GetPlayerForUserID( event->GetInt( "attacker" ) ) );
	}
	else if ( !Q_strcmp( "hide_freezepanel", pszType ) )
	{
		m_bShow = false;
	}
	else if ( !Q_strcmp( "show_freezepanel", pszType ) )
	{
		int iKiller = event->GetInt( "killer" );
		C_BaseEntity *pKiller = ClientEntityList().GetBaseEntity( iKiller );
		if ( pKiller && pKiller->IsPlayer() )
		{
			C_BlackMesaPlayer *pPlayer = ToBlackMesaPlayer( ToBasePlayer( pKiller ) );
			if ( pPlayer )
			{
				m_iKiller = pPlayer->entindex();
				m_iHealth = pPlayer->GetHealth();
				m_iArmor = pPlayer->GetArmorValue();
				m_bShow = true;
			}
		}
	}
}

bool CHudFreezePanel::IsWorldDeath( const char *pszWeapon )
{
	return !Q_strcmp( pszWeapon, "world" ) || !Q_strcmp( pszWeapon, "trigger_hurt" ) || !Q_strcmp( pszWeapon, "func_door" ) ||
		!Q_strcmp( pszWeapon, "func_door_rotating" ) || !Q_strcmp( pszWeapon, "func_tracktrain" ) ||
		!Q_strcmp( pszWeapon, "prop_physics" ) || !Q_strcmp( pszWeapon, "prop_physics_override" );
}

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( CHudFreezePanel ) == 0x20c, "retail operator new size" );
#endif

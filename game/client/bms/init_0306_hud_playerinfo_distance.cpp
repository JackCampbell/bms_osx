//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer: name of the player under the crosshair. CHudPlayerInformation in
//			scripts/hudlayout.res sets its place and font.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Label.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "debugoverlay_shared.h"
#include "c_playerresource.h"
#include "hud_bms_player.h"
#include "clientmode_bmsnormal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar hud_playerinfo_distance( "hud_playerinfo_distance", "4096", FCVAR_ARCHIVE );	// units

extern ConVar r_visualizetraces;
extern ConVar sv_show_enemy_hp;

using namespace vgui;

class CHudPlayerInformation : public CHudElement, public vgui::Label
{
	DECLARE_CLASS_SIMPLE( CHudPlayerInformation, Label );
public:
	CHudPlayerInformation( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeBlackMesaNormal()->GetViewport(), pElementName, "" )
	{
	}

	virtual void	Reset();
	virtual bool	ShouldDraw()
	{
		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
			return true;

		return false;
	}

protected:
	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void	OnThink();

private:
	void UpdateTeamColor()
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr;
		if ( pPlayer )
		{
			pPlayer->GetTeamColor( clr );
			SetFgColor( Color( clr.r(), clr.g(), clr.b(), GetFgColor().a() ) );
		}
	}

	CPanelAnimationVar( vgui::HFont, m_hFont, "font", "HudTextLarge" );
};

DECLARE_HUDELEMENT( CHudPlayerInformation );

void CHudPlayerInformation::Reset()
{
	SetText( "" );

	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		UpdateTeamColor();
	}
	else if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( "CHudPlayerInformation" ) )
	{
		ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudPlayerInformation" ) );

		vgui::HScheme hScheme = vgui::scheme()->GetScheme( "ClientScheme" );
		vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( hScheme );
		SetFgColor( GetSchemeColor( "Label.TextColor", pScheme ) );
	}
}

void CHudPlayerInformation::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	SetFont( m_hFont );
	SetAlpha( 0 );

	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		UpdateTeamColor();
	}
}

void CHudPlayerInformation::OnThink()
{
	if ( g_pGameRules && !g_pGameRules->IsMultiplayer() )
		return;

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer || pPlayer->GetObserverMode() != OBS_MODE_NONE )
		return;

	Vector vecForward;
	pPlayer->EyeVectors( &vecForward );

	Vector vecStart = pPlayer->EyePosition();
	Vector vecEnd = vecStart + vecForward * hud_playerinfo_distance.GetFloat();

	trace_t tr;
	UTIL_TraceHull( vecStart, vecEnd, Vector( -1, -1, -1 ), Vector( 1, 1, 1 ), MASK_SOLID, (IHandleEntity *)this, COLLISION_GROUP_NONE, &tr );

	if ( tr.DidHit() && tr.m_pEnt && tr.m_pEnt->IsPlayer() && tr.m_pEnt != pPlayer )
	{
		C_BasePlayer *pTarget = static_cast< C_BasePlayer * >( tr.m_pEnt );

		// These words are not localized
		char szRelation[32] = "ENEMY";
		char szText[256];
		szText[sizeof( szText ) - 1] = '\0';
		if ( g_pGameRules->IsTeamplay() && pTarget->GetTeamNumber() == pPlayer->GetTeamNumber() )
		{
			V_strcpy( szRelation, "FRIEND" );
		}

		// Despite its name the server's cvar also shows the health of teammates
		if ( sv_show_enemy_hp.GetBool() )
			V_snprintf( szText, sizeof( szText ) - 1, "%s: %s\nHEALTH: %d", szRelation, pTarget->GetPlayerName(), pTarget->GetHealth() );
		else
			V_snprintf( szText, sizeof( szText ) - 1, "%s: %s\n", szRelation, pTarget->GetPlayerName() );

		SetText( szText );
		SetContentAlignment( vgui::Label::a_center );
		SetAlpha( 255 );
	}
	else
	{
		SetAlpha( 0 );
	}
}

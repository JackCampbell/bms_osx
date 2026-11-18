//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer: name of the player under the crosshair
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

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar hud_playerinfo_distance( "hud_playerinfo_distance", "4096", FCVAR_ARCHIVE );

extern ConVar r_visualizetraces;

using namespace vgui;

class CHudPlayerInformation : public CHudElement, public vgui::Label
{
	DECLARE_CLASS_SIMPLE( CHudPlayerInformation, Label );
public:
	CHudPlayerInformation( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeNormal()->GetViewport(), "CHudPlayerInformation", "" )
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
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer || pPlayer->GetObserverMode() != OBS_MODE_NONE )
		return;

	Vector vecForward;
	pPlayer->EyeVectors( &vecForward );

	Vector vecStart = pPlayer->EyePosition();
	Vector vecEnd = vecStart + vecForward * hud_playerinfo_distance.GetFloat();

	trace_t tr;
	UTIL_TraceLine( vecStart, vecEnd, MASK_SOLID, (IHandleEntity *)this, COLLISION_GROUP_NONE, &tr );

	if ( r_visualizetraces.GetInt() )
	{
		DebugDrawLine( tr.startpos, tr.endpos, 255, 255, 0, true, -1.0f );
	}

	if ( ( tr.fraction < 1.0f || tr.allsolid || tr.startsolid ) && tr.m_pEnt && tr.m_pEnt->UnknownVirtual198() && tr.m_pEnt != pPlayer )
	{
		char szRelation[32] = "ENEMY";
		if ( g_pGameRules->IsTeamplay() && tr.m_pEnt->GetTeamNumber() == pPlayer->GetTeamNumber() )
		{
			V_strncpy( szRelation, "FRIEND", sizeof( szRelation ) );
		}

		char szText[256];
		V_snprintf( szText, sizeof( szText ), "%s: %s", szRelation, g_PR ? g_PR->GetPlayerName( tr.m_pEnt->entindex() ) : "" );
		SetText( szText );
		SetAlpha( 255 );
	}
	else
	{
		SetAlpha( 0 );
	}
}

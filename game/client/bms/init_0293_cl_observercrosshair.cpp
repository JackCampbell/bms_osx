//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa crosshair (tints when aiming at an enemy)
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "view.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Panel.h"
#include "vgui/ISurface.h"
#include "ivrenderview.h"
#include "materialsystem/imaterialsystem.h"
#include "VGuiMatSurface/IMatSystemSurface.h"
#include "debugoverlay_shared.h"
#include "datacache/imdlcache.h"
#include "hud_bms_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar hud_crosshair_enable( "hud_crosshair_enable", "1", FCVAR_ARCHIVE );
ConVar hud_crosshair_enemy_detect_range( "hud_crosshair_enemy_detect_range", "4096", FCVAR_ARCHIVE );
ConVar cl_observercrosshair( "cl_observercrosshair", "1", FCVAR_ARCHIVE );

extern ConVar r_visualizetraces;

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CHudCrosshair : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudCrosshair, vgui::Panel );
public:
	CHudCrosshair( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( NULL, "HudCrosshair" )
	{
		vgui::Panel *pParent = g_pClientMode->GetViewport();
		SetParent( pParent );

		SetHiddenBits( HIDEHUD_PLAYERDEAD | HIDEHUD_CROSSHAIR | HIDEHUD_NEEDSUIT );
	}

	virtual void	Reset();
	virtual bool	ShouldDraw();

protected:
	virtual void	ApplySchemeSettings( vgui::IScheme *scheme );
	virtual void	OnThink();
	virtual void	Paint();

private:
	void UpdateTeamColor()
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr;
		if ( pPlayer )
		{
			pPlayer->GetTeamColor( clr );
			m_cCrosshairColor[0] = clr[0];
			m_cCrosshairColor[1] = clr[1];
			m_cCrosshairColor[2] = clr[2];
		}
	}

	CPanelAnimationVar( Color, m_cCrosshairColor, "CrosshairColor", "Orange" );
	bool			m_bAimingAtEnemy;
};

DECLARE_HUDELEMENT( CHudCrosshair );

void CHudCrosshair::Reset()
{
	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		UpdateTeamColor();
	}
	else if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( "CHudCrosshair" ) )
	{
		ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudCrosshair" ) );
	}
}

void CHudCrosshair::ApplySchemeSettings( IScheme *scheme )
{
	BaseClass::ApplySchemeSettings( scheme );

	SetPaintBackgroundEnabled( false );

	SetSize( ScreenWidth(), ScreenHeight() );

	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		UpdateTeamColor();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Save CPU cycles by letting the HUD system early cull
// costly traversal.  Called per frame, return true if thinking and 
// painting need to occur.
//-----------------------------------------------------------------------------
bool CHudCrosshair::ShouldDraw( void )
{
	if ( !GetClientModeNormal()->ShouldDrawCrosshair() )
		return false;

	if ( engine->IsDrawingLoadingImage() )
		return false;

	if ( engine->IsPaused() )
		return false;

	if ( !hud_crosshair_enable.GetInt() )
		return false;

	C_BasePlayer* pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return false;

	if ( !pPlayer->IsAlive() )
		return false;

	C_BaseCombatWeapon *pWeapon = pPlayer->GetActiveWeapon();
	if ( pWeapon && !pWeapon->ShouldDrawCrosshair() )
		return false;

	if ( !pPlayer->IsInViewModelVGuiInputMode() && pPlayer->IsInVGuiInputMode() )
		return false;

	if ( !cl_observercrosshair.GetBool() && pPlayer->GetObserverMode() == OBS_MODE_ROAMING )
		return false;

	return CHudElement::ShouldDraw();
}

void CHudCrosshair::OnThink()
{
	if ( g_pGameRules && !g_pGameRules->IsMultiplayer() )
		return;

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	Vector vecForward;
	pPlayer->EyeVectors( &vecForward );

	m_bAimingAtEnemy = false;

	Vector vecStart = pPlayer->EyePosition();
	Vector vecEnd = vecStart + vecForward * hud_crosshair_enemy_detect_range.GetFloat();

	trace_t tr;
	UTIL_TraceLine( vecStart, vecEnd, MASK_SOLID, (IHandleEntity *)this, COLLISION_GROUP_NONE, &tr );

	if ( ( tr.fraction < 1.0f || tr.allsolid || tr.startsolid ) && tr.m_pEnt && tr.m_pEnt->IsPlayer() && tr.m_pEnt != pPlayer )
	{
		if ( g_pGameRules->IsTeamplay() && pPlayer->GetTeamNumber() == tr.m_pEnt->GetTeamNumber() )
			return;

		m_bAimingAtEnemy = true;
	}
}

void CHudCrosshair::Paint( void )
{
	MDLCACHE_CRITICAL_SECTION();

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer || !pPlayer->IsAlive() )
		return;

	C_BaseCombatWeapon *pWeapon = pPlayer->GetActiveWeapon();
	if ( pWeapon && !pWeapon->ShouldDrawCrosshair() )
		return;

	if ( m_bAimingAtEnemy )
	{
		vgui::surface()->DrawSetColor( Color( 255, 0, 0, m_cCrosshairColor.a() ) );
	}
	else
	{
		vgui::surface()->DrawSetColor( m_cCrosshairColor );
	}

	if ( pWeapon )
	{
		pWeapon->Redraw();
	}
}

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer hit marker, drawn around the crosshair after hitting an enemy player.
//			Never appears as shipped: no server code sets m_flLastTimeHitEnemyPlayer. Set it to
//			gpGlobals->curtime when a player damages an enemy to make it work.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Panel.h"
#include "vgui/ISurface.h"
#include "datacache/imdlcache.h"
#include "hud_bms_player.h"
#include "clientmode_bmsnormal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar hud_hitmarker_enable( "hud_hitmarker_enable", "1", FCVAR_ARCHIVE );
ConVar hud_hitmarker_fadetime( "hud_hitmarker_fadetime", "0.2", FCVAR_ARCHIVE );	// seconds

using namespace vgui;

class CHudHitMarker : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudHitMarker, vgui::Panel );
public:
	CHudHitMarker( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeBlackMesaNormal()->GetViewport(), pElementName )
	{
		m_flAlpha = 0.0f;
		m_flStartTime = 0.0f;
		m_flLastHitTime = 0.0f;

		SetPaintBackgroundEnabled( false );
	}

	virtual void	Reset()
	{
		m_flLastHitTime = 0.0f;
		m_flStartTime = 0.0f;
		m_flAlpha = 0.0f;
	}

	virtual bool	ShouldDraw();
	virtual bool	WantsHudLayoutEntry( void ) const { return false; }

protected:
	virtual void	Paint();

private:
	float			m_flAlpha;
	float			m_flStartTime;
	float			m_flLastHitTime;
};

DECLARE_HUDELEMENT( CHudHitMarker );

void CHudHitMarker::Paint()
{
	MDLCACHE_CRITICAL_SECTION();

	int x = ScreenWidth() / 2;
	int y = ScreenHeight() / 2;

	SetSize( 32, 32 );
	SetPos( x - 16, y - 16 );

	vgui::surface()->DrawSetColor( Color( 200, 200, 200, (int)m_flAlpha ) );

	int nLength = (int)MIN( XRES( 3 ), YRES( 3 ) ) + 8;
#ifndef _MSC_VER
	float flLength = nLength;
#endif

	for ( int i = 45; i < 360; i += 90 )
	{
		float flRadians = DEG2RAD( i );
		float c = cos( flRadians );
		float s = sin( flRadians );

#ifdef _MSC_VER
		vgui::surface()->DrawLine(
			(int)floor( 8.0f * c + 16.0f + 0.5f ),
			(int)floor( 8.0f * s + 16.0f + 0.5f ),
			(int)floor( nLength * c + 16.0f + 0.5f ),
			(int)floor( nLength * s + 16.0f + 0.5f ) );
#else
		float x0 = floor( c * 8.0f + 16.5f );
		float y0 = floor( s * 8.0f + 16.5f );
		float x1 = floor( c * flLength + 16.5f );
		float y1 = floor( s * flLength + 16.5f );

		vgui::surface()->DrawLine( x0, y0, x1, y1 );
#endif
	}
}

bool CHudHitMarker::ShouldDraw()
{
	if ( !CHudElement::ShouldDraw() )
		return false;

	if ( !hud_hitmarker_enable.GetBool() )
		return false;

	if ( !g_pGameRules )
		return false;

	if ( !g_pGameRules->IsMultiplayer() )
		return false;

	C_BasePlayer *pBase = C_BasePlayer::GetLocalPlayer();
	if ( !pBase )
		return false;

	C_BlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pBase );
	if ( !pPlayer )
		return false;

	if ( pPlayer->m_flLastTimeHitEnemyPlayer > m_flLastHitTime )
	{
		m_flLastHitTime = pPlayer->m_flLastTimeHitEnemyPlayer;
		m_flStartTime = gpGlobals->curtime;
	}

	if ( gpGlobals->curtime > m_flStartTime + hud_hitmarker_fadetime.GetFloat() )
		return false;

	m_flAlpha = RemapVal( gpGlobals->curtime, m_flStartTime, m_flStartTime + hud_hitmarker_fadetime.GetFloat(), 255, 0 );
	return true;
}

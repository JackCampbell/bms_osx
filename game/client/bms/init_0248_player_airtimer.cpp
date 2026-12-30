//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Remaining air in percent, shown while the eyes are under water. CHudAir in scripts/hudlayout.res.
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
#include "hud_bms_player.h"
#include "hud_staticimage.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Seconds of air. The server uses it as the drowning time (AIRTIME in server/player.cpp).
ConVar player_airtimer( "player_airtimer", "15", FCVAR_REPLICATED );

using namespace vgui;

class CHudAir : public CHudElement, public vgui::Label
{
	DECLARE_CLASS_SIMPLE( CHudAir, Label );
public:
	CHudAir( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( g_pClientMode->GetViewport(), pElementName, "" )
	{
		m_pImage = new StaticImage( "vgui/hud/damage_drown", true );
		SetHiddenBits( HIDEHUD_HEALTH | HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT );
		UnregisterForRenderGroup( "nopostprocess" );
		m_iAirPercent = 100;
	}

	virtual void	Reset();

protected:
	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void	OnThink();

private:
	void			UpdateTeamColors();
	float			GetAirPercent( C_BlackMesaPlayer *pPlayer );

	CPanelAnimationVar( Color, m_ColorLowAir, "ColorLowAir", "Red" );
	CPanelAnimationVar( Color, m_ColorFullAir, "ColorFullAir", "FgColor" );

	StaticImage		*m_pImage;
	int				m_iAirPercent;
};

DECLARE_HUDELEMENT( CHudAir );

void CHudAir::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	SetTextImageIndex( 0 );
	SetImageAtIndex( 1, m_pImage, 0 );

	m_pImage->SetSize( GetTall() * 0.5, GetWide() * 0.5 );
	m_pImage->SetColor( GetFgColor() );

	SetAlpha( 0 );
}

void CHudAir::UpdateTeamColors()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !pPlayer )
		return;

	Color clr;
	// clr is never set to the team's colour, so in team games the display is black at full air
	m_ColorFullAir.SetColor( clr.r(), clr.g(), clr.b(), m_ColorFullAir.a() );

	if ( m_pImage )
	{
		m_pImage->SetColor( Color( clr.r(), clr.g(), clr.b(), GetFgColor().a() ) );
	}
}

void CHudAir::Reset()
{
	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		UpdateTeamColors();
	}
	else if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( "CHudAir" ) )
	{
		ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudAir" ) );
	}
}

float CHudAir::GetAirPercent( C_BlackMesaPlayer *pPlayer )
{
	float flAirLeft = pPlayer->m_AirFinished - gpGlobals->curtime;
	float flPercent = 0.0f;
	if ( flAirLeft > 0.0f )
		flPercent = ( flAirLeft / player_airtimer.GetFloat() ) * 100.0f;
	return flPercent;
}

void CHudAir::OnThink()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( pPlayer )
	{
		if ( pPlayer->GetWaterLevel() == WL_Eyes )
		{
			if ( GetAlpha() == 0 )
			{
				SetAlpha( 255 );
			}

			int nPercent = (int)GetAirPercent( pPlayer );

			if ( m_iAirPercent == nPercent )
				return;

			m_iAirPercent = nPercent;
			SetText( VarArgs( "%3d", nPercent ) );

			Color clr;
			clr.SetColor(
				RemapVal( m_iAirPercent, 0, 100, m_ColorLowAir.r(), m_ColorFullAir.r() ),
				RemapVal( m_iAirPercent, 0, 100, m_ColorLowAir.g(), m_ColorFullAir.g() ),
				RemapVal( m_iAirPercent, 0, 100, m_ColorLowAir.b(), m_ColorFullAir.b() ),
				GetAlpha() );
			m_pImage->SetColor( clr );
			SetFgColor( clr );
		}
		else
		{
			if ( GetAlpha() != 0 )
			{
				SetAlpha( 0 );
			}
			m_iAirPercent = 100;
		}
	}
}

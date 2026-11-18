//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Remaining air while under water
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

ConVar player_airtimer( "player_airtimer", "15", FCVAR_REPLICATED );

using namespace vgui;

class CHudAir : public CHudElement, public vgui::Label
{
	DECLARE_CLASS_SIMPLE( CHudAir, Label );
public:
	CHudAir( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeNormal()->GetViewport(), "CHudAir", "" )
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

	m_pImage->SetSize( GetTall() * 0.5f, GetWide() * 0.5f );
	m_pImage->SetColor( GetFgColor() );

	SetAlpha( 0 );
}

void CHudAir::Reset()
{
	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		if ( !pPlayer )
			return;

		Color clr;
		m_ColorFullAir[0] = clr[0];
		m_ColorFullAir[1] = clr[1];
		m_ColorFullAir[2] = clr[2];

		if ( m_pImage )
		{
			m_pImage->SetColor( Color( clr.r(), clr.g(), clr.b(), GetFgColor().a() ) );
		}
	}
	else if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( "CHudAir" ) )
	{
		ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudAir" ) );
	}
}

void CHudAir::OnThink()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !pPlayer )
		return;

	if ( pPlayer->GetWaterLevel() != WL_Eyes )
	{
		if ( GetAlpha() != 0 )
		{
			SetAlpha( 0 );
		}

		m_iAirPercent = 100;
		return;
	}

	if ( GetAlpha() == 0 )
	{
		SetAlpha( 255 );
	}

	int nPercent = 0;
	float flAirLeft = pPlayer->m_AirFinished - gpGlobals->curtime;
	if ( flAirLeft > 0.0f )
	{
		nPercent = ( flAirLeft / player_airtimer.GetFloat() ) * 100.0f;
	}

	if ( m_iAirPercent == nPercent )
		return;

	m_iAirPercent = nPercent;
	SetText( VarArgs( "%3d", nPercent ) );

	int nAlpha = GetAlpha();
	float flFraction = m_iAirPercent * 0.01f;
	Color clr( ( m_ColorFullAir.r() - m_ColorLowAir.r() ) * flFraction + m_ColorLowAir.r(),
		( m_ColorFullAir.g() - m_ColorLowAir.g() ) * flFraction + m_ColorLowAir.g(),
		( m_ColorFullAir.b() - m_ColorLowAir.b() ) * flFraction + m_ColorLowAir.b(),
		nAlpha );

	m_pImage->SetColor( clr );
	SetFgColor( clr );
}

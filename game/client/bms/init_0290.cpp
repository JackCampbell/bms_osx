//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: HEV suit armor display
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/AnimationController.h"
#include "vgui/ISurface.h"
#include "hud_bms_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Black Mesa: HUD elements hidden until the HEV boot-up sequence has shown them
#define HIDEHUD_BOOTUP				( 1<<13 )

extern ConVar hidehud;

using namespace vgui;

// ClientModeBlackMesaNormal (init_0200) flag: the HUD draws unlit '0' digits behind the numbers
static inline bool HudDrawsDigitBackground()
{
	return *( (bool *)GetClientModeNormal() + 0x824 );
}

// C_BasePlayer::m_ArmorValue (DT_LocalPlayerExclusive, +0x1330) is private in this tree's c_baseplayer.h;
// request ccl-hud-baseplayer-armorvalue asks for Crowbar's public accessor
FORCEINLINE int GetPlayerArmorValue( C_BasePlayer *pPlayer )
{
	return *(int *)( (char *)pPlayer + 0x1330 );
}

class CHudArmor : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHudArmor, vgui::EditablePanel );
public:
	CHudArmor( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeNormal()->GetViewport(), "CHudArmor" )
	{
		SetHiddenBits( HIDEHUD_HEALTH | HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT | HIDEHUD_BOOTUP );
		m_iArmor = 0;
		UnregisterForRenderGroup( "nopostprocess" );
	}

	virtual void	Reset();

protected:
	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void	OnThink();
	virtual void	Paint();

private:
	friend void HudArmorBootUp();

	void UpdateTeamColors()
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr;
		if ( pPlayer )
		{
			pPlayer->GetTeamColor( clr );
			m_cTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cTextFGColor.a() );
			m_cTextBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cTextBGColor.a() );
			m_cNormalTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalTextFGColor.a() );
			m_cNormalBrightTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalBrightTextFGColor.a() );
			m_cNormalTextBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalTextBGColor.a() );
		}
	}

	void UpdateArmor( int nArmor )
	{
		nArmor = MAX( nArmor, 0 );

		vgui::AnimationController *pController = vgui::GetAnimationController();
		pController->StopAnimationSequence( this, "TextFGColor" );
		pController->StopAnimationSequence( this, "TextBGColor" );

		if ( nArmor < m_nWarnIfLessThan )
		{
			if ( nArmor < 1 )
			{
				Color clrNone( 0, 0, 0, 0 );
				pController->RunAnimationCommand( this, "TextFGColor", clrNone, 0.0f, 1.0f, AnimationController::INTERPOLATOR_BOUNCE );
				pController->RunAnimationCommand( this, "TextBGColor", clrNone, 0.0f, 1.0f, AnimationController::INTERPOLATOR_BOUNCE );
			}
			else
			{
				pController->RunAnimationCommand( this, "TextFGColor", m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
				pController->RunAnimationCommand( this, "TextFGColor", m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
				pController->RunAnimationCommand( this, "TextBGColor", m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			}
		}
		else
		{
			pController->RunAnimationCommand( this, "TextFGColor", m_cNormalBrightTextFGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( this, "TextFGColor", m_cNormalTextFGColor, 0.3f, 0.75f, AnimationController::INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( this, "TextBGColor", m_cNormalTextBGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
		}

		m_iArmor = nArmor;
	}

	int		m_iArmor;

	CPanelAnimationVar( int, m_nDigits, "digits", "3" );
	CPanelAnimationVar( int, m_nWarnIfLessThan, "warnIfLessThan", "25" );
	CPanelAnimationVar( vgui::HFont, m_hFont, "font", "Default" );
	CPanelAnimationVar( Color, m_cTextFGColor, "TextFGColor", "Orange" );
	CPanelAnimationVar( Color, m_cTextBGColor, "TextBGColor", "OrangeDark" );
	CPanelAnimationVar( Color, m_cNormalTextFGColor, "NormalTextFGColor", "Orange" );
	CPanelAnimationVar( Color, m_cNormalBrightTextFGColor, "NormalBrightTextFGColor", "OrangeBright" );
	CPanelAnimationVar( Color, m_cNormalTextBGColor, "NormalTextBGColor", "OrangeDark" );
	CPanelAnimationVar( Color, m_cWarnTextFGColor, "WarnTextFGColor", "Red" );
	CPanelAnimationVar( Color, m_cWarnBrightTextFGColor, "WarnBrightTextFGColor", "RedBright" );
	CPanelAnimationVar( Color, m_cWarnTextBGColor, "WarnTextBGColor", "RedDark" );
	CPanelAnimationVarAliasType( int, m_iSuitSize, "SuitSize", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_nSuitTextureID, "SuitTexture", "vgui/hud/hud_hev", "textureid" );
	CPanelAnimationVarAliasType( int, m_iXGap, "gapSize", "0", "proportional_int" );
};

DECLARE_HUDELEMENT( CHudArmor );

void HudArmorBootUp()
{
	CHudArmor *pArmor = GET_HUDELEMENT( CHudArmor );
	if ( !pArmor )
		return;

	hidehud.SetValue( hidehud.GetInt() & ~HIDEHUD_BOOTUP );

	vgui::AnimationController *pController = vgui::GetAnimationController();

	int nDigits = pArmor->m_nDigits;
	pArmor->m_nDigits = 0;

	pController->RunAnimationCommand( pArmor, "TextFGColor", pArmor->m_cWarnBrightTextFGColor, 0.0f, 0.5f, AnimationController::INTERPOLATOR_LINEAR );
	pController->RunAnimationCommand( pArmor, "TextFGColor", pArmor->m_cWarnTextFGColor, 0.6f, 1.0f, AnimationController::INTERPOLATOR_LINEAR );
	pController->RunAnimationCommand( pArmor, "TextBGColor", pArmor->m_cWarnTextBGColor, 0.0f, 0.5f, AnimationController::INTERPOLATOR_LINEAR );
	pController->RunAnimationCommand( pArmor, "digits", nDigits, 1.0f, 1.0f, AnimationController::INTERPOLATOR_LINEAR );
}

void CHudArmor::Reset()
{
	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
		UpdateTeamColors();
	else if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( "CHudArmor" ) )
		ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudArmor" ) );

	if ( !g_pGameRules || !g_pGameRules->IsMultiplayer() )
	{
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		UpdateArmor( pPlayer ? GetPlayerArmorValue( pPlayer ) : m_iArmor );
	}
}

void CHudArmor::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	UpdateArmor( m_iArmor );

	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
		UpdateTeamColors();
}

void CHudArmor::OnThink()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();

	int nArmor = 0;
	if ( pPlayer )
	{
		int nValue = pPlayer->GetArmorValue();
		if ( nValue >= 0 )
		{
			nArmor = nValue;
		}
	}

	if ( m_iArmor == nArmor )
		return;

	vgui::AnimationController *pController = vgui::GetAnimationController();
	pController->StopAnimationSequence( this, "TextFGColor" );
	pController->StopAnimationSequence( this, "TextBGColor" );

	if ( m_nWarnIfLessThan > nArmor )
	{
		if ( nArmor < 1 )
		{
			Color clrNone( 0, 0, 0, 0 );
			pController->RunAnimationCommand( this, "TextFGColor", clrNone, 0.0f, 1.0f, AnimationController::INTERPOLATOR_BOUNCE );
			pController->RunAnimationCommand( this, "TextBGColor", clrNone, 0.0f, 1.0f, AnimationController::INTERPOLATOR_BOUNCE );
		}
		else
		{
			pController->RunAnimationCommand( this, "TextFGColor", m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( this, "TextFGColor", m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( this, "TextBGColor", m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		}
	}
	else
	{
		pController->RunAnimationCommand( this, "TextFGColor", m_cNormalBrightTextFGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
		pController->RunAnimationCommand( this, "TextFGColor", m_cNormalTextFGColor, 0.3f, 0.75f, AnimationController::INTERPOLATOR_LINEAR );
		pController->RunAnimationCommand( this, "TextBGColor", m_cNormalTextBGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
	}

	m_iArmor = nArmor;
}

void CHudArmor::Paint()
{
	int nMinDigits = m_nDigits > 0 ? m_nDigits : 1;
	int nDigits = MAX( (int)( log10( (double)m_iArmor ) + 1 ), nMinDigits );
	int nCharWide = surface()->GetCharacterWidth( m_hFont, '0' );
	int nTotalWide = nDigits * nCharWide;
	surface()->DrawSetTextFont( m_hFont );

	if ( HudDrawsDigitBackground() )
	{
		surface()->DrawSetTextColor( m_cTextBGColor );
		int nFontTall = surface()->GetFontTall( m_hFont );
		int y = ( GetTall() - nFontTall ) / 2;
		int xDigit = 0;
		for ( int i = 0; i < nDigits; i++ )
		{
			surface()->DrawSetTextPos( xDigit, y );
			surface()->DrawUnicodeChar( '0' );
			xDigit += nCharWide;
		}
	}

	surface()->DrawSetTextColor( GetFgColor() );
	wchar_t wszValue[16];
	_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%d", m_iArmor );
	int nWide, nTall;
	surface()->GetTextSize( m_hFont, wszValue, nWide, nTall );
	int xText = nTotalWide - nWide;
	int yText = ( GetTall() - nTall ) / 2;
	surface()->DrawSetTextColor( m_cTextFGColor );
	surface()->DrawSetTextPos( xText, yText );
	surface()->DrawUnicodeString( wszValue );

	int xSuit = m_iXGap + nTotalWide;
	if ( m_nSuitTextureID >= 0 )
	{
		int x = xSuit;
		int y = ( GetTall() - m_iSuitSize ) / 2;
		surface()->DrawSetTexture( m_nSuitTextureID );
		surface()->DrawSetColor( m_cTextBGColor );
		surface()->DrawTexturedRect( x, y, x + m_iSuitSize, y + m_iSuitSize );
		surface()->DrawSetColor( m_cTextFGColor );
		surface()->DrawTexturedRect( x, y, x + m_iSuitSize, y + m_iSuitSize );
	}
}

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: HEV suit health display (Black Mesa)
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

// Black Mesa: hidden until the HEV boot-up sequence brings the health display up
#define HIDEHUD_BOOTUP_HEALTH		( 1<<12 )

extern ConVar hidehud;

using namespace vgui;

// ClientModeBlackMesaNormal (init_0200) flag: the HUD draws unlit '0' digits behind the numbers
static inline bool HudDrawsDigitBackground()
{
	return *( (bool *)GetClientModeNormal() + 0x824 );
}

static inline int CheckHealthNeg( bool b );

class CHudHealth : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHudHealth, vgui::EditablePanel );
public:
	CHudHealth( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeNormal()->GetViewport(), "CHudHealth" )
	{
		SetHiddenBits( HIDEHUD_HEALTH | HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT | HIDEHUD_BOOTUP_HEALTH );
		m_iHealth = 0;
		UnregisterForRenderGroup( "nopostprocess" );
		usermessages->HookMessage( "StartTouchPool", MsgFunc_StartTouchPool );
		usermessages->HookMessage( "EndTouchPool", MsgFunc_EndTouchPool );
	}

	virtual void Reset();

	static void MsgFunc_StartTouchPool( bf_read &msg )
	{
		CHudHealth *pHealth = (CHudHealth *)gHUD.FindElement( "CHudHealth" );
		pHealth->ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudHealthHealPool" ) );
	}

	static void MsgFunc_EndTouchPool( bf_read &msg )
	{
		CHudHealth *pHealth = (CHudHealth *)gHUD.FindElement( "CHudHealth" );
		pHealth->Reset();
		vgui::Panel *pPanel = &static_cast<vgui::Panel &>( *pHealth );
		int nHealth = MAX( pHealth->m_iHealth, 0 );
		vgui::AnimationController *pController = vgui::GetAnimationController();
		pController->CancelAnimation( pPanel, "TextFGColor" );
		pController->CancelAnimation( pPanel, "TextBGColor" );
		if ( nHealth < pHealth->m_nWarnIfLessThan )
		{
			pController->QueueAnimationCommand( pPanel, "TextFGColor", pHealth->m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPanel, "TextFGColor", pHealth->m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPanel, "TextBGColor", pHealth->m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		}
		else
		{
			pController->QueueAnimationCommand( pPanel, "TextFGColor", pHealth->m_cNormalBrightTextFGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPanel, "TextFGColor", pHealth->m_cNormalTextFGColor, 0.3f, 0.75f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPanel, "TextBGColor", pHealth->m_cNormalTextBGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
		}
		pHealth->m_iHealth = nHealth;
		if ( !pHealth ) __builtin_unreachable();
	}

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );

		int nHealth = MAX( m_iHealth, 0 );
		vgui::AnimationController *pController = vgui::GetAnimationController();
		pController->CancelAnimation( this, "TextFGColor" );
		pController->CancelAnimation( this, "TextBGColor" );
		if ( nHealth < m_nWarnIfLessThan )
		{
			pController->QueueAnimationCommand( this, "TextFGColor", m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, "TextFGColor", m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, "TextBGColor", m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		}
		else
		{
			pController->QueueAnimationCommand( this, "TextFGColor", m_cNormalBrightTextFGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, "TextFGColor", m_cNormalTextFGColor, 0.3f, 0.75f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, "TextBGColor", m_cNormalTextBGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
		}
		m_iHealth = nHealth;

		if ( g_pGameRules && g_pGameRules->IsTeamplay() )
			UpdateTeamColors();
	}

	virtual void OnThink()
	{
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		int nHealth;
		if ( !pPlayer || m_bBootupSequence != 0.0f )
			nHealth = m_nBootHealth;
		else
			nHealth = pPlayer->GetHealth();

		if ( MAX( nHealth, 0 ) != m_iHealth )
			UpdateHealth( nHealth );
	}

	virtual void Paint()
	{
		int x = 0;
		if ( m_nDotTextureID >= 0 )
		{
			surface()->DrawSetTexture( m_nDotTextureID );
			surface()->DrawSetColor( m_cTextBGColor );
			surface()->DrawTexturedRect( 0, 0, m_iDotSize, m_iDotSize );
			surface()->DrawSetColor( m_cTextFGColor );
			surface()->DrawTexturedRect( 0, 0, m_iDotSize, m_iDotSize );
			x = m_iDotSize + m_iXGap;
		}

		int nMinDigits = m_nDigits > 0 ? m_nDigits : 1;
		int nDigits = MAX( (int)( log10( (double)m_iHealth ) + 1 ), nMinDigits );
		int nCharWide = surface()->GetCharacterWidth( m_hFont, '0' );
		int nTotalWide = nDigits * nCharWide;
		surface()->DrawSetTextFont( m_hFont );

		if ( HudDrawsDigitBackground() )
		{
			surface()->DrawSetTextColor( m_cTextBGColor );
			int nFontTall = surface()->GetFontTall( m_hFont );
			int y = ( GetTall() - nFontTall ) / 2;
			int xDigit = x;
			for ( int i = 0; i < nDigits; i++ )
			{
				surface()->DrawSetTextPos( xDigit, y );
				surface()->DrawUnicodeChar( '0' );
				xDigit += nCharWide;
			}
		}

		wchar_t wszValue[16];
		_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%d", m_iHealth );
		int nWide, nTall;
		surface()->GetTextSize( m_hFont, wszValue, nWide, nTall );
		int xText = nTotalWide - nWide + x;
		int yText = ( GetTall() - nTall ) / 2;
		surface()->DrawSetTextColor( m_cTextFGColor );
		surface()->DrawSetTextPos( xText, yText );
		surface()->DrawUnicodeString( wszValue );

		int xCross = m_iXGap + nTotalWide + x;
		if ( m_nCrossTextureID >= 0 )
		{
			int y = ( GetTall() - m_iCrossSize ) / 2;
			surface()->DrawSetTexture( m_nCrossTextureID );
			surface()->DrawSetColor( m_cTextBGColor );
			surface()->DrawTexturedRect( xCross, y, xCross + m_iCrossSize, y + m_iCrossSize );
			surface()->DrawSetColor( m_cTextFGColor );
			surface()->DrawTexturedRect( xCross, y, xCross + m_iCrossSize, y + m_iCrossSize );
		}
	}

private:
	friend void HudHealthBootUp();

	void UpdateTeamColors()
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr;
		if ( !pPlayer )
			return;

		pPlayer->GetTeamColor( clr );
		m_cTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cTextFGColor.a() );
		m_cTextBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cTextBGColor.a() );
		m_cNormalTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalTextFGColor.a() );
		m_cNormalBrightTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalBrightTextFGColor.a() );
		m_cNormalTextBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalTextBGColor.a() );
	}

	void UpdateHealth( int nHealth )
	{
		nHealth = MAX( nHealth, 0 );

		vgui::AnimationController *pController = vgui::GetAnimationController();
		pController->CancelAnimation( this, "TextFGColor" );
		pController->CancelAnimation( this, "TextBGColor" );

		if ( nHealth < m_nWarnIfLessThan )
		{
			pController->QueueAnimationCommand( this, "TextFGColor", m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, "TextFGColor", m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, "TextBGColor", m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		}
		else
		{
			pController->QueueAnimationCommand( this, "TextFGColor", m_cNormalBrightTextFGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, "TextFGColor", m_cNormalTextFGColor, 0.3f, 0.75f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, "TextBGColor", m_cNormalTextBGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
		}

		m_iHealth = nHealth;
	}

	int		m_iHealth;

	CPanelAnimationVar( float, m_bBootupSequence, "bootupsequence", "0" );
	CPanelAnimationVar( int, m_nBootHealth, "bootuphealth", "0" );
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
	CPanelAnimationVarAliasType( int, m_iDotSize, "DotSize", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_nDotTextureID, "DotTexture", "vgui/hud/hud_dot", "textureid" );
	CPanelAnimationVarAliasType( int, m_iCrossSize, "CrossSize", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_nCrossTextureID, "CrossTexture", "vgui/hud/hud_health", "textureid" );
	CPanelAnimationVarAliasType( int, m_iXGap, "gapSize", "0", "proportional_int" );
};

DECLARE_HUDELEMENT_DEPTH( CHudHealth, 50 );

void CHudHealth::Reset()
{
	if ( CheckHealthNeg( g_pGameRules != NULL ) >= 0 && CheckHealthNeg( g_pGameRules->IsTeamplay() ) >= 0 )
		UpdateTeamColors();
	else if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( "CHudHealth" ) )
		ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudHealth" ) );

	if ( g_pGameRules && CheckHealthNeg( !g_pGameRules->IsMultiplayer() ) < 0 )
		return;

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	int nHealth = CheckHealthNeg( pPlayer != NULL ) >= 0 ? pPlayer->GetHealth() : m_iHealth;
	nHealth = MAX( nHealth, 0 );
	vgui::AnimationController *pController = vgui::GetAnimationController();
	pController->CancelAnimation( this, "TextFGColor" );
	pController->CancelAnimation( this, "TextBGColor" );
	if ( nHealth < m_nWarnIfLessThan )
	{
		pController->QueueAnimationCommand( this, "TextFGColor", m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "TextFGColor", m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "TextBGColor", m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
	}
	else
	{
		pController->QueueAnimationCommand( this, "TextFGColor", m_cNormalBrightTextFGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "TextFGColor", m_cNormalTextFGColor, 0.3f, 0.75f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "TextBGColor", m_cNormalTextBGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
	}
	m_iHealth = nHealth;
}

void HudHealthBootUp()
{
	CHudHealth *pHealth = GET_HUDELEMENT( CHudHealth );
	if ( CheckHealthNeg( pHealth != NULL ) < 0 )
		return;

	hidehud.SetValue( hidehud.GetInt() & ~HIDEHUD_BOOTUP_HEALTH );

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	vgui::AnimationController *pController = vgui::GetAnimationController();

	pHealth->m_bBootupSequence = 1.0f;
	pHealth->m_nBootHealth = 0;
	int nDigits = pHealth->m_nDigits;
	pHealth->m_nDigits = 0;
	pHealth->UpdateHealth( 0 );

	pController->QueueAnimationCommand( pHealth, "bootupsequence", 0.0f, 0.0f, 5.0f, AnimationController::INTERPOLATOR_LINEAR );
	pController->QueueAnimationCommand( pHealth, "TextFGColor", pHealth->m_cWarnBrightTextFGColor, 0.0f, 0.5f, AnimationController::INTERPOLATOR_LINEAR );
	pController->QueueAnimationCommand( pHealth, "TextFGColor", pHealth->m_cWarnTextFGColor, 0.6f, 1.0f, AnimationController::INTERPOLATOR_LINEAR );
	pController->QueueAnimationCommand( pHealth, "TextBGColor", pHealth->m_cWarnTextBGColor, 0.0f, 0.5f, AnimationController::INTERPOLATOR_LINEAR );
	pController->RunAnimationCommand( pHealth, "digits", nDigits, 1.0f, 1.0f, AnimationController::INTERPOLATOR_LINEAR );
	pController->RunAnimationCommand( pHealth, "bootuphealth", pPlayer->GetHealth(), 2.0f, 1.0f, AnimationController::INTERPOLATOR_LINEAR );
	pController->QueueAnimationCommand( pHealth, "TextFGColor", Color( 0, 0, 0, 0 ), 3.5f, 1.0f, AnimationController::INTERPOLATOR_BOUNCE );
	pController->QueueAnimationCommand( pHealth, "TextBGColor", Color( 0, 0, 0, 0 ), 3.5f, 1.0f, AnimationController::INTERPOLATOR_BOUNCE );
}

void __MsgFunc_CHudHealth_StartTouchPool( bf_read &msg )
{
	CHudHealth::MsgFunc_StartTouchPool( msg );
}

void __MsgFunc_CHudHealth_EndTouchPool( bf_read &msg )
{
	CHudHealth::MsgFunc_EndTouchPool( msg );
}

static inline int CheckHealthNeg( bool b ) { return b ? 0 : -1; }

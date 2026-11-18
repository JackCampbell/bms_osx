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
	m_iArmor = 0;
}

void CHudArmor::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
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
			pController->RunAnimationCommand( this, "TextFGColor", Color( 0, 0, 0, 0 ), 0.0f, 1.0f, AnimationController::INTERPOLATOR_SIMPLESPLINE );
			pController->RunAnimationCommand( this, "TextBGColor", Color( 0, 0, 0, 0 ), 0.0f, 1.0f, AnimationController::INTERPOLATOR_SIMPLESPLINE );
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
}

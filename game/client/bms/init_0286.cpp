//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa deathmatch spawn menu
//
//=============================================================================//

#include "cbase.h"
#include "bms_teammenu.h"
#include "igameuifuncs.h"
#include "hud_bms_player.h"
#include "mathlib/vector4d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

extern IGameUIFuncs *gameuifuncs;

void CBlackMesaDeathmatchMenu::OnCommand( const char *command )
{
	bool bCancel = !V_stricmp( command, "vguicancel" );
	if ( !bCancel )
		engine->ClientCmd( const_cast< char * >( command ) );

	if ( !V_stricmp( command, "jointeam 1" ) || ( bCancel && GetSpectatorMode() != OBS_MODE_NONE && GetSpectatorMode() != OBS_MODE_DEATHCAM ) )
		gViewPortInterface->ShowPanel( PANEL_SPECGUI, true );

	BaseClass::OnCommand( command );
	gViewPortInterface->ShowBackGround( false );
	SetVisible( false );
}

void CBlackMesaDeathmatchMenu::ShowPanel( bool bShow )
{
	if ( bShow && m_iScoreBoardKey == BUTTON_CODE_INVALID )
		m_iScoreBoardKey = gameuifuncs->GetButtonCodeForBind( "showscores" );

	BaseClass::ShowPanel( bShow );
}

void CBlackMesaDeathmatchMenu::OnKeyCodePressed( KeyCode code )
{
	if ( m_iScoreBoardKey != BUTTON_CODE_INVALID && m_iScoreBoardKey == code )
	{
		gViewPortInterface->ShowPanel( PANEL_SCOREBOARD, true );
		gViewPortInterface->PostMessageToPanel( PANEL_SCOREBOARD, new KeyValues( "PollHideCode", "code", code ) );
		m_bFadeStarted = false;
	}
	else
	{
		BaseClass::OnKeyCodePressed( code );
	}
}

CBlackMesaDeathmatchMenu::CBlackMesaDeathmatchMenu( Panel *pParent ) : BaseClass( pParent, "CBlackMesaDeathmatchMenu", "Resource/ui/deathmatch.res" )
{
	m_pSpawnButton = dynamic_cast< Button * >( FindChildByName( "SpawnButton" ) );
	m_pSpectateButton = dynamic_cast< Button * >( FindChildByName( "SpectateButton" ) );
	m_pCancelTeamButton = dynamic_cast< Button * >( FindChildByName( "CancelTeamButton" ) );

	SetKeyBoardInputEnabled( true );
	m_iScoreBoardKey = BUTTON_CODE_INVALID;
	m_bFadeStarted = true;
}

CBlackMesaDeathmatchMenu::~CBlackMesaDeathmatchMenu()
{
}

void CBlackMesaDeathmatchMenu::UpdateButtons()
{
	ConVar *pAllowSpectators = g_pCVar->FindVar( "mp_allowspectators" );
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();

	if ( !m_bFadeStarted )
	{
		m_flStartTime = -gpGlobals->curtime - 1.0f - GetLoadFadeTime();
		m_bFadeStarted = true;
	}

	if ( !pPlayer || !g_pGameRules )
		return;

	if ( pAllowSpectators && pAllowSpectators->GetInt() )
		m_pSpectateButton->SetVisible( true );
	else
		m_pSpectateButton->SetVisible( false );
}

void CBlackMesaDeathmatchMenu::OnThink()
{
	BaseClass::OnThink();

	UpdateButtons();
	m_pGametypeLabel->SetText( "DEATHMATCH" );

	if ( gpGlobals->curtime - m_flStartTime < GetLoadFadeTime() )
	{
		float flElapsed = gpGlobals->curtime - m_flStartTime;
		int alpha = ( 1.0f - flElapsed / GetLoadFadeTime() ) * 255.0f;
		m_pMapImage->SetAlpha( alpha );
		m_pProgress->SetAlpha( alpha );
		m_pInfoLabel->SetVisible( false );
		m_pCancelButton->SetVisible( false );
		m_pTipHeaderLabel->SetAlpha( alpha );
		m_pTipDescriptionLabel->SetAlpha( alpha );
		m_pMapNameLabel->SetAlpha( alpha );
		m_pPlayerCountLabel->SetAlpha( alpha );
		m_pMapDescriptionLabel->SetAlpha( alpha );
		m_pGametypeLabel->SetVisible( true );

		alpha = 255 - alpha;
		m_pGametypeLabel->SetAlpha( alpha );
		m_pSpawnButton->SetAlpha( alpha );
		m_pSpectateButton->SetAlpha( alpha );
		m_pCancelTeamButton->SetAlpha( alpha );
	}
	else
	{
		m_pMapImage->SetVisible( false );
		m_pProgress->SetVisible( false );
		m_pInfoLabel->SetVisible( false );
		m_pCancelButton->SetVisible( false );
		m_pTipHeaderLabel->SetVisible( false );
		m_pTipDescriptionLabel->SetVisible( false );
		m_pMapNameLabel->SetVisible( false );
		m_pPlayerCountLabel->SetVisible( false );
		m_pMapDescriptionLabel->SetVisible( false );
		m_pGametypeLabel->SetVisible( true );
		m_pSpawnButton->SetVisible( true );
		m_pSpectateButton->SetVisible( true );
		m_pCancelTeamButton->SetVisible( true );
		m_pGametypeLabel->SetAlpha( 255 );
		m_pSpawnButton->SetAlpha( 255 );
		m_pSpectateButton->SetAlpha( 255 );
		m_pCancelTeamButton->SetAlpha( 255 );
	}
}

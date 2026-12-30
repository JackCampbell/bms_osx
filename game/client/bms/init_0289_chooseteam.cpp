//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The chooseteam and spawnchooseteam commands, and the team selection menu that -oldgameui brings back
//			(resource/ui/teammenu.res). The normal game shows the team selection of its new interface.
//
//=============================================================================//

#include "cbase.h"
#include "bms_teammenu.h"
#include "c_team.h"
#include "bms_proxyui.h"
#include "IGameUIFuncs.h"
#include "hud_bms_player.h"
#include "utlstring.h"
#include "mathlib/vector4d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

enum
{
	TEAM_HECU = 2,
	TEAM_HEV,
};

extern IGameUIFuncs *gameuifuncs;

void CBlackMesaTeamMenu::OnCommand( const char *command )
{
	bool bCancel = false;
	if ( V_stricmp( command, "vguicancel" ) )
		engine->ClientCmd( const_cast< char * >( command ) );
	else
		bCancel = true;

	if ( !V_stricmp( command, "jointeam 1" ) || ( bCancel && GetSpectatorMode() != OBS_MODE_NONE && GetSpectatorMode() != OBS_MODE_DEATHCAM ) )
		gViewPortInterface->ShowPanel( PANEL_SPECGUI, true );

	BaseClass::OnCommand( command );
	gViewPortInterface->ShowBackGround( false );
	SetVisible( false );
}

void CBlackMesaTeamMenu::ShowPanel( bool bShow )
{
	if ( bShow && m_iScoreBoardKey == BUTTON_CODE_INVALID )
		m_iScoreBoardKey = gameuifuncs->GetButtonCodeForBind( "showscores" );

	BaseClass::ShowPanel( bShow );
}

void CBlackMesaTeamMenu::OnKeyCodePressed( KeyCode code )
{
	if ( m_iScoreBoardKey != BUTTON_CODE_INVALID && m_iScoreBoardKey == code )
	{
		gViewPortInterface->ShowPanel( PANEL_SCOREBOARD, true );
		gViewPortInterface->PostMessageToPanel( PANEL_SCOREBOARD, new KeyValues( "PollHideCode", "code", code ) );
		m_bFadeStarted = false;							// skips what is left of the fade, see UpdateButtons()
	}
	else
	{
		BaseClass::OnKeyCodePressed( code );
	}
}

#ifdef _MSC_VER
static FORCEINLINE void ShowTeamPanel( const char *pszPanel, bool bShowLoading )
#else
static inline void ShowTeamPanel( const char *pszPanel, bool bShowLoading )
#endif
{
	CBlackMesaLoadFadePanel *pPanel = static_cast< CBlackMesaLoadFadePanel * >( gViewPortInterface->FindPanelByName( pszPanel ) );
	if ( !pPanel )
		return;

	pPanel->SetFirstUpdate( bShowLoading );
	gViewPortInterface->ShowPanel( PANEL_SPECGUI, false );
	gViewPortInterface->ShowPanel( pszPanel, true );
}

#ifdef _MSC_VER
static FORCEINLINE void ShowTeamMenu( bool bShowLoading )
#else
static void ShowTeamMenu( bool bShowLoading )
#endif
{
	if ( !ProxyUI_IsOldGameUI() )
	{
		ProxyUI_RequestTeamSelection();
		return;
	}

	if ( g_pGameRules && g_pGameRules->IsMultiplayer() && g_pGameRules->IsTeamplay() )
		ShowTeamPanel( PANEL_TEAM, bShowLoading );
	else if ( g_pGameRules && g_pGameRules->IsMultiplayer() && !g_pGameRules->IsTeamplay() )
		ShowTeamPanel( "deathmatch", bShowLoading );
}

CON_COMMAND( chooseteam, "Choose a new team" )
{
	ShowTeamMenu( false );
}

// Sent by the server to a player who joins without a team. Starts with the map picture, which fades out.
CON_COMMAND( spawnchooseteam, "Choose a new team" )
{
	ShowTeamMenu( true );
}

CBlackMesaTeamMenu::CBlackMesaTeamMenu( Panel *pParent ) : BaseClass( pParent, "CBlackMesaTeamMenu", "resource/ui/teammenu.res" )
{
	m_pSciPlayerCount = dynamic_cast< Label * >( FindChildByName( "SciPlayerCount" ) );
	m_pMarinePlayerCount = dynamic_cast< Label * >( FindChildByName( "MarinePlayerCount" ) );
	m_pAutoJoinButton = dynamic_cast< Button * >( FindChildByName( "AutoJoinButton" ) );
	m_pSpectateButton = dynamic_cast< Button * >( FindChildByName( "SpectateButton" ) );
	m_pCancelTeamButton = dynamic_cast< Button * >( FindChildByName( "CancelTeamButton" ) );

	SetKeyBoardInputEnabled( true );
	m_iScoreBoardKey = BUTTON_CODE_INVALID;
	m_bFadeStarted = true;
}

CBlackMesaTeamMenu::~CBlackMesaTeamMenu()
{
}

void CBlackMesaTeamMenu::UpdateButtons()
{
	ConVar *pAllowSpectators = cvar->FindVar( "mp_allowspectators" );
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();

	if ( !m_bFadeStarted )
	{
		// Puts the start far enough back for the fade to be over
		m_flStartTime = -gpGlobals->curtime - GetLoadFadeTime() - 1.0f;
		m_bFadeStarted = true;
	}

	if ( !pPlayer || !g_pGameRules )
		return;

	if ( pAllowSpectators && pAllowSpectators->GetInt() )
		m_pSpectateButton->SetVisible( true );
	else
		m_pSpectateButton->SetVisible( false );

	// This and the spectate button above only stay hidden during the fade: OnThink() shows both again afterwards
	if ( pPlayer->GetTeamNumber() == TEAM_UNASSIGNED )
		m_pCancelTeamButton->SetVisible( false );
	else
		m_pCancelTeamButton->SetVisible( true );
}

void CBlackMesaTeamMenu::UpdatePlayerCount( Label *pLabel, int iTeam )
{
	if ( !pLabel )
		return;

	C_Team *pTeam = GetGlobalTeam( iTeam );
	if ( !pTeam )
		return;

	int nPlayers = pTeam->GetNumPlayers();
	const char *pszSuffix = ( nPlayers != 1 ) ? " players" : " player";
	CUtlString strCount = CUtlString( "" ) + nPlayers + pszSuffix;
	pLabel->SetText( strCount.Get() );
	pLabel->SetContentAlignment( Label::a_center );
}

void CBlackMesaTeamMenu::OnThink()
{
	BaseClass::OnThink();

	UpdateButtons();
	UpdatePlayerCount( m_pSciPlayerCount, TEAM_HEV );
	UpdatePlayerCount( m_pMarinePlayerCount, TEAM_HECU );
	m_pGametypeLabel->SetText( "TEAM DEATHMATCH" );		// not localized

	const float flTime = gpGlobals->curtime;
	if ( flTime - m_flStartTime < GetLoadFadeTime() )
	{
		const float flNow = gpGlobals->curtime;
#ifdef _MSC_VER
		int alpha = 255.0f - ( ( flNow - m_flStartTime ) / GetLoadFadeTime() ) * 255.0f;
#else
		float flElapsed = flNow - m_flStartTime;
		int alpha = ( 1.0f - flElapsed / GetLoadFadeTime() ) * 255.0f;
#endif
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
		m_pAutoJoinButton->SetAlpha( alpha );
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
		m_pAutoJoinButton->SetVisible( true );
		m_pSpectateButton->SetVisible( true );
		m_pCancelTeamButton->SetVisible( true );
		m_pGametypeLabel->SetAlpha( 255 );
		m_pAutoJoinButton->SetAlpha( 255 );
		m_pSpectateButton->SetAlpha( 255 );
		m_pCancelTeamButton->SetAlpha( 255 );
	}
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa deathmatch spawn menu, laid out by resource/ui/deathmatch.res. Only exists when the game
//			is started with -oldgameui. The normal game asks the main menu's own interface instead, see
//			ShowTeamMenu() in init_0289_chooseteam.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "bms_teammenu.h"
#include "IGameUIFuncs.h"
#include "hud_bms_player.h"
#include "mathlib/vector4d.h"
#include "vgui/ISurface.h"
#include <algorithm>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// The corner shape of the two rounded box functions, in pixels: the corners are 10 pixels at any resolution
const int NumSegments = 7;
static int coord[NumSegments+1] = {
	0,
	1,
	2,
	3,
	4,
	6,
	9,
	10
};

//-----------------------------------------------------------------------------
void DrawRoundedBackground( Color bgColor, int wide, int tall )
{
	int x1, x2, y1, y2;
	surface()->DrawSetColor(bgColor);
	surface()->DrawSetTextColor(bgColor);

	int i;

	// top-left corner --------------------------------------------------------
	int xDir = 1;
	int yDir = -1;
	int xIndex = 0;
	int yIndex = NumSegments - 1;
	int xMult = 1;
	int yMult = 1;
	int x = 0;
	int y = 0;
	for ( i=0; i<NumSegments; ++i )
	{
		x1 = std::min( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		x2 = std::max( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		y1 = std::max( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		y2 = y + coord[NumSegments];
		surface()->DrawFilledRect( x1, y1, x2, y2 );

		xIndex += xDir;
		yIndex += yDir;
	}

	// top-right corner -------------------------------------------------------
	xDir = 1;
	yDir = -1;
	xIndex = 0;
	yIndex = NumSegments - 1;
	x = wide;
	y = 0;
	xMult = -1;
	yMult = 1;
	for ( i=0; i<NumSegments; ++i )
	{
		x1 = std::min( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		x2 = std::max( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		y1 = std::max( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		y2 = y + coord[NumSegments];
		surface()->DrawFilledRect( x1, y1, x2, y2 );
		xIndex += xDir;
		yIndex += yDir;
	}

	// bottom-right corner ----------------------------------------------------
	xDir = 1;
	yDir = -1;
	xIndex = 0;
	yIndex = NumSegments - 1;
	x = wide;
	y = tall;
	xMult = -1;
	yMult = -1;
	for ( i=0; i<NumSegments; ++i )
	{
		x1 = std::min( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		x2 = std::max( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		y1 = y - coord[NumSegments];
		y2 = std::min( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		surface()->DrawFilledRect( x1, y1, x2, y2 );
		xIndex += xDir;
		yIndex += yDir;
	}

	// bottom-left corner -----------------------------------------------------
	xDir = 1;
	yDir = -1;
	xIndex = 0;
	yIndex = NumSegments - 1;
	x = 0;
	y = tall;
	xMult = 1;
	yMult = -1;
	for ( i=0; i<NumSegments; ++i )
	{
		x1 = std::min( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		x2 = std::max( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		y1 = y - coord[NumSegments];
		y2 = std::min( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		surface()->DrawFilledRect( x1, y1, x2, y2 );
		xIndex += xDir;
		yIndex += yDir;
	}

	// paint between top left and bottom left ---------------------------------
	x1 = 0;
	x2 = coord[NumSegments];
	y1 = coord[NumSegments];
	y2 = tall - coord[NumSegments];
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	// paint between left and right -------------------------------------------
	x1 = coord[NumSegments];
	x2 = wide - coord[NumSegments];
	y1 = 0;
	y2 = tall;
	surface()->DrawFilledRect( x1, y1, x2, y2 );
	
	// paint between top right and bottom right -------------------------------
	x1 = wide - coord[NumSegments];
	x2 = wide;
	y1 = coord[NumSegments];
	y2 = tall - coord[NumSegments];
	surface()->DrawFilledRect( x1, y1, x2, y2 );
}

//-----------------------------------------------------------------------------
void DrawRoundedBorder( Color borderColor, int wide, int tall )
{
	int x1, x2, y1, y2;
	surface()->DrawSetColor(borderColor);
	surface()->DrawSetTextColor(borderColor);

	int i;

	// top-left corner --------------------------------------------------------
	int xDir = 1;
	int yDir = -1;
	int xIndex = 0;
	int yIndex = NumSegments - 1;
	int xMult = 1;
	int yMult = 1;
	int x = 0;
	int y = 0;
	for ( i=0; i<NumSegments; ++i )
	{
		x1 = std::min( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		x2 = std::max( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		y1 = std::min( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		y2 = std::max( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		surface()->DrawFilledRect( x1, y1, x2, y2 );

		xIndex += xDir;
		yIndex += yDir;
	}

	// top-right corner -------------------------------------------------------
	xDir = 1;
	yDir = -1;
	xIndex = 0;
	yIndex = NumSegments - 1;
	x = wide;
	y = 0;
	xMult = -1;
	yMult = 1;
	for ( i=0; i<NumSegments; ++i )
	{
		x1 = std::min( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		x2 = std::max( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		y1 = std::min( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		y2 = std::max( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		surface()->DrawFilledRect( x1, y1, x2, y2 );
		xIndex += xDir;
		yIndex += yDir;
	}

	// bottom-right corner ----------------------------------------------------
	xDir = 1;
	yDir = -1;
	xIndex = 0;
	yIndex = NumSegments - 1;
	x = wide;
	y = tall;
	xMult = -1;
	yMult = -1;
	for ( i=0; i<NumSegments; ++i )
	{
		x1 = std::min( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		x2 = std::max( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		y1 = std::min( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		y2 = std::max( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		surface()->DrawFilledRect( x1, y1, x2, y2 );
		xIndex += xDir;
		yIndex += yDir;
	}

	// bottom-left corner -----------------------------------------------------
	xDir = 1;
	yDir = -1;
	xIndex = 0;
	yIndex = NumSegments - 1;
	x = 0;
	y = tall;
	xMult = 1;
	yMult = -1;
	for ( i=0; i<NumSegments; ++i )
	{
		x1 = std::min( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		x2 = std::max( x + coord[xIndex]*xMult, x + coord[xIndex+1]*xMult );
		y1 = std::min( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		y2 = std::max( y + coord[yIndex]*yMult, y + coord[yIndex+1]*yMult );
		surface()->DrawFilledRect( x1, y1, x2, y2 );
		xIndex += xDir;
		yIndex += yDir;
	}

	// top --------------------------------------------------------------------
	x1 = coord[NumSegments];
	x2 = wide - coord[NumSegments];
	y1 = 0;
	y2 = 1;
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	// bottom -----------------------------------------------------------------
	x1 = coord[NumSegments];
	x2 = wide - coord[NumSegments];
	y1 = tall - 1;
	y2 = tall;
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	// left -------------------------------------------------------------------
	x1 = 0;
	x2 = 1;
	y1 = coord[NumSegments];
	y2 = tall - coord[NumSegments];
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	// right ------------------------------------------------------------------
	x1 = wide - 1;
	x2 = wide;
	y1 = coord[NumSegments];
	y2 = tall - coord[NumSegments];
	surface()->DrawFilledRect( x1, y1, x2, y2 );
}

extern IGameUIFuncs *gameuifuncs;

void CBlackMesaDeathmatchMenu::OnCommand( const char *command )
{
	bool bCancel = false;
	if ( V_stricmp( command, "vguicancel" ) )
		engine->ClientCmd( const_cast< char * >( command ) );
	else
		bCancel = true;

	// Every other command of a button goes to the console as it is. Team 1 = spectators.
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
		m_bFadeStarted = false;							// skips what is left of the fade, see UpdateButtons()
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

	const int nAllowSpectators = pAllowSpectators ? pAllowSpectators->GetInt() : 0;
	// mp_allowspectators 0 only hides the button during the fade: OnThink() shows it again afterwards
	if ( nAllowSpectators )
		m_pSpectateButton->SetVisible( true );
	else
		m_pSpectateButton->SetVisible( false );
}

void CBlackMesaDeathmatchMenu::OnThink()
{
	BaseClass::OnThink();

	UpdateButtons();
	m_pGametypeLabel->SetText( "DEATHMATCH" );			// not localized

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

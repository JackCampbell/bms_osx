//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa spectator panel: spectated player, health and button hints.
//
//=============================================================================//

#include "cbase.h"
#include "bms_spectatorgui.h"
#include "inputsystem/iinputsystem.h"
#include "vgui/ISurface.h"
#include "vgui/ILocalize.h"
#include "mathlib/vector4d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

static Color s_clrKeyBox( 255, 255, 255, 140 );

CBlackMesaSpectatorGUI::CBlackMesaSpectatorGUI( IViewPort *pViewPort ) : BaseClass( pViewPort ),
	m_iHealthTexture( -1 ), m_hHintFont( 0 ), m_hGlyphFont( 0 ), m_flNextHintUpdate( 0 ), m_flNextAvatarRequest( 0 )
{
	SetPaintEnabled( true );
}

void CBlackMesaSpectatorGUI::DrawHints( int x, int y )
{
	if ( !m_Hints.Count() )
		return;

	int spacing = BmsUI_YRes( 30 );
	int inset = BmsUI_YRes( 22 );
	int tall = BmsUI_YRes( 52 );

	int wide = ( m_Hints.Count() - 1 ) * spacing;
	for ( int i = 0; i < m_Hints.Count(); i++ )
	{
		const SpectatorHint_t &hint = m_Hints[i];
		int keyWide;
		if ( !hint.m_wszGlyph[0] )
			keyWide = BmsUI_GetTextWide( m_hHintFont, hint.m_wszKey ) + BmsUI_YRes( 16 );
		else
			keyWide = BmsUI_GetTextWide( m_hGlyphFont, hint.m_wszGlyph );

		wide += keyWide + BmsUI_YRes( 10 ) + BmsUI_GetTextWide( m_hHintFont, hint.m_pwszLabel );
	}
	wide += inset * 2;

	int left = x - wide / 2;
	surface()->DrawSetColor( g_clrBmsUIBackground );
	surface()->DrawFilledRect( left, y, left + wide, y + tall );

	int hintX = left + inset;
	int textY = y + ( tall - surface()->GetFontTall( m_hHintFont ) ) / 2;
	int glyphY = y + ( tall - surface()->GetFontTall( m_hGlyphFont ) ) / 2;
	for ( int i = 0; i < m_Hints.Count(); i++ )
	{
		const SpectatorHint_t &hint = m_Hints[i];
		int keyWide;
		if ( hint.m_wszGlyph[0] )
		{
			keyWide = BmsUI_GetTextWide( m_hGlyphFont, hint.m_wszGlyph );
			BmsUI_DrawText( m_hGlyphFont, hintX, glyphY, BmsUI_FadeColor( g_clrBmsUIWhite ), hint.m_wszGlyph );
		}
		else
		{
			keyWide = BmsUI_GetTextWide( m_hHintFont, hint.m_wszKey ) + BmsUI_YRes( 16 );
			surface()->DrawSetColor( BmsUI_FadeColor( s_clrKeyBox ) );
			surface()->DrawOutlinedRect( hintX, y + BmsUI_YRes( 10 ), hintX + keyWide, y + tall - BmsUI_YRes( 10 ) );
			BmsUI_DrawText( m_hHintFont, hintX + BmsUI_YRes( 8 ), textY, BmsUI_FadeColor( g_clrBmsUIWhite ), hint.m_wszKey );
		}

		int labelX = hintX + keyWide + BmsUI_YRes( 10 );
		BmsUI_DrawText( m_hHintFont, labelX, textY, BmsUI_FadeColor( g_clrBmsUIWhite ), hint.m_pwszLabel );
		hintX = labelX + BmsUI_GetTextWide( m_hHintFont, hint.m_pwszLabel ) + spacing;
	}
}

void CBlackMesaSpectatorGUI::Paint()
{
	int iMode = GetSpectatorMode();
	bool bShow = ( iMode >= OBS_MODE_FIXED && iMode <= OBS_MODE_CHASE ) || iMode == OBS_MODE_ROAMING;
	if ( !bShow || BmsUI_IsGameUIVisible() )
		return;

	int hintsTall = BmsUI_YRes( 52 );
	int hintsY = GetTall() - BmsUI_YRes( 40 ) - hintsTall;
	int panelWide = BmsUI_YRes( 640 );
	int panelTall = BmsUI_YRes( 100 );
	int panelX = ( GetWide() - panelWide ) / 2;
	int panelY = hintsY - BmsUI_YRes( 8 ) - panelTall;
	DrawSpectatedPlayer( panelX, panelY, panelWide, panelTall );
	DrawHints( GetWide() / 2, hintsY );
}

static inline bool GetKeyboardHint( const SpectatorHintDef_t &def, SpectatorHint_t &hint )
{
	const char *pszKey = engine->Key_LookupBinding( def.m_pszBinding );
	if ( !pszKey || !*pszKey )
		return false;

	hint.m_wszGlyph[0] = BmsUI_GetKeyGlyph( pszKey );
	if ( !hint.m_wszGlyph[0] )
	{
		char szKey[32];
		V_strncpy( szKey, pszKey, sizeof( szKey ) );
		V_strupr( szKey );
		g_pVGuiLocalize->ConvertANSIToUnicode( szKey, hint.m_wszKey, sizeof( hint.m_wszKey ) );
	}
	return true;
}

static inline bool GetControllerHint( const SpectatorHintDef_t &def, SpectatorHint_t &hint )
{
	EInputActionOrigin origin = g_pInputSystem->GetSteamControllerActionOrigin( def.m_pszAction, GAME_ACTION_SET_SPECTATOR );
	if ( !origin )
		return false;

	hint.m_wszGlyph[0] = BmsUI_GetControllerGlyph( origin );
	if ( hint.m_wszGlyph[0] )
		return true;

	const wchar_t *pwszOrigin = g_pInputSystem->GetSteamControllerDescriptionForActionOrigin( (EControllerActionOrigin)origin );
	if ( !pwszOrigin || !*pwszOrigin )
		return false;

	V_wcsncpy( hint.m_wszKey, pwszOrigin, sizeof( hint.m_wszKey ) );
	return true;
}

void CBlackMesaSpectatorGUI::UpdateHints()
{
	m_Hints.RemoveAll();

	int iTeam = 0;
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer )
		iTeam = pPlayer->GetTeamNumber();

	const char *pszTeamLabel;
	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
		pszTeamLabel = ( iTeam == TEAM_SPECTATOR ) ? "#BMS_Spec_JoinGame" : "#BMS_Spec_ChangeTeam";
	else
		pszTeamLabel = ( iTeam == TEAM_SPECTATOR ) ? "#BMS_Spec_JoinGame" : NULL;

	SpectatorHintDef_t hints[] =
	{
		{ "+attack", "spec_next", "#BMS_Spec_NextPlayer" },
		{ "+attack2", "spec_prev", "#BMS_Spec_PrevPlayer" },
		{ "+jump", "spec_mode", "#BMS_Spec_ChangeView" },
		{ "chooseteam", "chooseteam", pszTeamLabel },
	};

	bool bController = g_pInputSystem->GetLastInputSource() == 2;
	for ( int i = 0; i < ARRAYSIZE( hints ); i++ )
	{
		if ( !hints[i].m_pszLabel )
			continue;

		SpectatorHint_t hint = {};
		hint.m_pwszLabel = BmsUI_Localize( hints[i].m_pszLabel );

		bool bFound = bController ? ::GetControllerHint( hints[i], hint ) : ::GetKeyboardHint( hints[i], hint );
		if ( bFound )
			m_Hints.AddToTail( hint );
	}
}

void CBlackMesaSpectatorGUI::OnThink()
{
	BaseClass::OnThink();

	if ( !IsVisible() )
		return;

	if ( m_flNextHintUpdate <= gpGlobals->realtime )
	{
		UpdateHints();
		m_flNextHintUpdate = gpGlobals->realtime + 0.25f;
	}

	if ( gpGlobals->realtime < m_flNextAvatarRequest )
		return;

	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		BmsUI_RequestAvatar( i );

	m_flNextAvatarRequest = gpGlobals->realtime + 2.0f;
}

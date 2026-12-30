//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa spectator panel: spectated player, health and button hints, at the bottom centre of the
//			screen. Drawn in Paint(), not laid out by a .res file. Sizes are pixels at a screen height of 1080.
//			Labels are the #BMS_Spec_* lines of resource/bms_<language>.txt, fonts BmsSpectator* in
//			clientscheme.res.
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
#ifdef _MSC_VER
		if ( hint.m_wszGlyph[0] )
			keyWide = BmsUI_GetTextWide( m_hGlyphFont, hint.m_wszGlyph );
		else
			keyWide = BmsUI_GetTextWide( m_hHintFont, hint.m_wszKey ) + BmsUI_YRes( 16 );
#else
		if ( !hint.m_wszGlyph[0] )
			keyWide = BmsUI_GetTextWide( m_hHintFont, hint.m_wszKey ) + BmsUI_YRes( 16 );
		else
			keyWide = BmsUI_GetTextWide( m_hGlyphFont, hint.m_wszGlyph );
#endif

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

		hintX += keyWide + BmsUI_YRes( 10 );
		BmsUI_DrawText( m_hHintFont, hintX, textY, BmsUI_FadeColor( g_clrBmsUIWhite ), hint.m_pwszLabel );
		hintX += BmsUI_GetTextWide( m_hHintFont, hint.m_pwszLabel ) + spacing;
	}
}

void CBlackMesaSpectatorGUI::Paint()
{
	// Only fixed, first person, chase and free cameras have a panel. Death and freeze cameras have none.
	if ( !GetSpectatorModeToken( GetSpectatorMode() ) )
		return;

	if ( BmsUI_IsGameUIVisible() )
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

#ifndef _MSC_VER
static inline bool GetControllerHint( const SpectatorHintDef_t &def, SpectatorHint_t &hint )
{
	EInputActionOrigin origin = g_pInputSystem->GetSteamControllerActionOrigin( def.m_pszAction, GAME_ACTION_SET_SPECTATOR );
	if ( !origin )
		return false;

	hint.m_wszGlyph[0] = BmsUI_GetControllerGlyph( origin );
	if ( !hint.m_wszGlyph[0] )
	{
		const wchar_t *pwszOrigin = g_pInputSystem->GetSteamControllerDescriptionForActionOrigin( (EControllerActionOrigin)origin );
		if ( !pwszOrigin || !*pwszOrigin )
			return false;

		V_wcsncpy( hint.m_wszKey, pwszOrigin, sizeof( hint.m_wszKey ) );
	}
	return true;
}
#endif

void CBlackMesaSpectatorGUI::UpdateHints()
{
	m_Hints.RemoveAll();

#ifdef _MSC_VER
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	int iTeam = pPlayer ? pPlayer->GetTeamNumber() : 0;
#else
	int iTeam = 0;
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer )
		iTeam = pPlayer->GetTeamNumber();
#endif

	bool bTeamplay = g_pGameRules && g_pGameRules->IsTeamplay();
	const char *pszTeamLabel = NULL;
	if ( iTeam == TEAM_SPECTATOR )
		pszTeamLabel = "#BMS_Spec_JoinGame";
	else if ( bTeamplay )
		pszTeamLabel = "#BMS_Spec_ChangeTeam";

	// Console command for the keyboard, Steam Input action for a controller, label. No key bound = no hint.
	SpectatorHintDef_t hints[] =
	{
		{ "+attack", "spec_next", "#BMS_Spec_NextPlayer" },
		{ "+attack2", "spec_prev", "#BMS_Spec_PrevPlayer" },
		{ "+jump", "spec_mode", "#BMS_Spec_ChangeView" },
		{ "chooseteam", "chooseteam", pszTeamLabel },
	};

	bool bController = g_pInputSystem->GetLastInputSource() == 2;	// 2 = controller
	for ( int i = 0; i < ARRAYSIZE( hints ); i++ )
	{
		if ( !hints[i].m_pszLabel )
			continue;

#ifdef _MSC_VER
		SpectatorHint_t hint;
		memset( &hint, 0, sizeof( hint ) );
		hint.m_pwszLabel = BmsUI_Localize( hints[i].m_pszLabel );

		if ( bController ? GetControllerHint( hints[i], hint ) : ::GetKeyboardHint( hints[i], hint ) )
			m_Hints.AddToTail( hint );
#else
		SpectatorHint_t hint = {};
		hint.m_pwszLabel = BmsUI_Localize( hints[i].m_pszLabel );

		if ( bController ? ::GetControllerHint( hints[i], hint ) : ::GetKeyboardHint( hints[i], hint ) )
			m_Hints.AddToTail( hint );
#endif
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

	if ( gpGlobals->realtime >= m_flNextAvatarRequest )
	{
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
			BmsUI_RequestAvatar( i );

		m_flNextAvatarRequest = gpGlobals->realtime + 2.0f;
	}
}

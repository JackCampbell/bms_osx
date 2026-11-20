//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa spectator panel: scheme, update, spectated player and hint helpers.
//
//=============================================================================//

#include "cbase.h"
#include "bms_spectatorgui.h"
#include "igameresources.h"
#include "inputsystem/iinputsystem.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "mathlib/vector4d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

void CBlackMesaSpectatorGUI::HideDefaultElements()
{
	m_pTopBar->SetVisible( false );
	m_pBottomBarBlank->SetVisible( false );
	m_pPlayerLabel->SetVisible( false );

	const char *pszElements[] = { "extrainfo", "DividerBar", "titlelabel", "timerlabel" };
	for ( int i = 0; i < ARRAYSIZE( pszElements ); i++ )
	{
		Panel *pPanel = FindChildByName( pszElements[i] );
		if ( pPanel )
			pPanel->SetVisible( false );
	}
}

void CBlackMesaSpectatorGUI::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	m_Style.ApplySchemeSettings( pScheme );
	m_hHintFont = pScheme->GetFont( "BmsSpectatorHint", true );
	m_hGlyphFont = pScheme->GetFont( "BmsSpectatorGlyph", true );

	if ( m_iHealthTexture == -1 )
	{
		m_iHealthTexture = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_iHealthTexture, "vgui/hud/hud_health_overlay", true, false );
	}

	HideDefaultElements();
	m_flNextHintUpdate = 0;
}

void CBlackMesaSpectatorGUI::Update()
{
	BaseClass::Update();
	HideDefaultElements();
}

bool CBlackMesaSpectatorGUI::GetKeyboardHint( const SpectatorHintDef_t &def, SpectatorHint_t &hint )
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

bool CBlackMesaSpectatorGUI::GetControllerHint( const SpectatorHintDef_t &def, SpectatorHint_t &hint )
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

void CBlackMesaSpectatorGUI::DrawSpectatedPlayer( int x, int y, int wide, int tall )
{
	int iMode = GetSpectatorMode();
	if ( iMode == OBS_MODE_IN_EYE || iMode == OBS_MODE_CHASE )
	{
		IGameResources *gr = GameResources();
		int iTarget = GetSpectatorTarget();
		if ( iTarget <= 0 )
			return;
		if ( !gr || iTarget > gpGlobals->maxClients || !gr->IsConnected( iTarget ) )
			return;

		Color clrTitle = BmsUI_GetTeamColor( gr->GetTeam( iTarget ), g_clrBmsUIOrange );
		Color clrName = BmsUI_GetTeamColor( gr->GetTeam( iTarget ), g_clrBmsUIWhite );
		int right = x + wide - BmsUI_YRes( 26 );
		int iHealth = gr->GetHealth( iTarget );
		if ( !gr->IsAlive( iTarget ) || iHealth < 1 )
		{
			BmsUI_DrawPlayerPanel( m_Style, m_Avatar, x, y, wide, tall, clrTitle, "#BMS_Spec_Spectating", iTarget, clrName, right );
		}
		else
		{
			int counterWide = BmsUI_GetCounterWide( m_Style, iHealth );
			BmsUI_DrawPlayerPanel( m_Style, m_Avatar, x, y, wide, tall, clrTitle, "#BMS_Spec_Spectating", iTarget, clrName, right - counterWide );
			BmsUI_DrawCounter( m_Style, right, y + tall / 2, iHealth, m_iHealthTexture, gr->GetTeam( iTarget ) );
		}
	}
	else
	{
		BmsUI_DrawBackground( x, y, wide, tall );

		const char *pszMode = NULL;
		switch ( iMode )
		{
		case OBS_MODE_FIXED:
			pszMode = "#Spec_Mode2";
			break;
		case OBS_MODE_ROAMING:
			pszMode = "#Spec_Mode5";
			break;
		}

		BmsUI_DrawTitleAndText( m_Style, x + BmsUI_YRes( 26 ), y, tall, x + wide, "#BMS_Spec_Spectating", g_clrBmsUIOrange,
			BmsUI_Localize( pszMode ), g_clrBmsUIWhite );
	}
}

int CBlackMesaSpectatorGUI::GetHintWide( const SpectatorHint_t &hint )
{
	int wide;
	if ( !hint.m_wszGlyph[0] )
		wide = BmsUI_GetTextWide( m_hHintFont, hint.m_wszKey ) + BmsUI_YRes( 16 );
	else
		wide = BmsUI_GetTextWide( m_hGlyphFont, hint.m_wszGlyph );

	return wide + BmsUI_YRes( 10 ) + BmsUI_GetTextWide( m_hHintFont, hint.m_pwszLabel );
}

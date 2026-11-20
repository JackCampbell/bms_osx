//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa spectator panel: spectated player, health and button hints.
//			init_0283.cpp and init_0285.cpp.
//
//=============================================================================//

#ifndef BMS_SPECTATORGUI_H
#define BMS_SPECTATORGUI_H
#ifdef _WIN32
#pragma once
#endif

#include "game_controls/spectatorgui.h"
#include "bms_ui_draw.h"
#include "utlvector.h"

struct SpectatorHintDef_t
{
	const char	*m_pszBinding;
	const char	*m_pszAction;
	const char	*m_pszLabel;
};

struct SpectatorHint_t
{
	wchar_t			m_wszGlyph[2];
	wchar_t			m_wszKey[32];
	const wchar_t	*m_pwszLabel;
};

class CBlackMesaSpectatorGUI : public CSpectatorGUI
{
	DECLARE_CLASS_SIMPLE( CBlackMesaSpectatorGUI, CSpectatorGUI );

public:
	CBlackMesaSpectatorGUI( IViewPort *pViewPort );

	virtual void Paint();
	virtual void OnThink();
	virtual void Update();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	virtual int GetTopBarHeight() { return 0; }
	virtual int GetBottomBarHeight() { return 0; }

	bool GetKeyboardHint( const SpectatorHintDef_t &def, SpectatorHint_t &hint );
	bool GetControllerHint( const SpectatorHintDef_t &def, SpectatorHint_t &hint );
	int GetHintWide( const SpectatorHint_t &hint );

private:
	void HideDefaultElements();
	void UpdateHints();
	void DrawSpectatedPlayer( int x, int y, int wide, int tall );
	void DrawHints( int x, int y );

	BmsUIStyle_t		m_Style;
	CBmsPlayerAvatar	m_Avatar;
	int					m_iHealthTexture;
	vgui::HFont			m_hHintFont;
	vgui::HFont			m_hGlyphFont;
	CUtlVector< SpectatorHint_t > m_Hints;
	float				m_flNextHintUpdate;
	float				m_flNextAvatarRequest;
};

#endif // BMS_SPECTATORGUI_H

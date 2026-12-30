//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa team selection menus (deathmatch: init_0286.cpp, team deathmatch:
//			init_0289_chooseteam.cpp). Only used when the game is started with -oldgameui.
//
//=============================================================================//

#ifndef BMS_TEAMMENU_H
#define BMS_TEAMMENU_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_loadfadepanel.h"

class CBlackMesaDeathmatchMenu : public CBlackMesaLoadFadePanel
{
	DECLARE_CLASS_SIMPLE( CBlackMesaDeathmatchMenu, CBlackMesaLoadFadePanel );

public:
	CBlackMesaDeathmatchMenu( vgui::Panel *pParent );
	virtual ~CBlackMesaDeathmatchMenu();

	virtual const char *GetName( void ) { return "deathmatch"; }
	virtual void ShowPanel( bool bShow );
	virtual GameActionSet_t GetPreferredActionSet() { return GAME_ACTION_SET_NONE; }

protected:
	virtual void OnCommand( const char *command );
	virtual void OnKeyCodePressed( vgui::KeyCode code );
	virtual void OnThink();

	void UpdateButtons();

	vgui::Button	*m_pSpawnButton;
	vgui::Button	*m_pSpectateButton;
	vgui::Button	*m_pCancelTeamButton;
	ButtonCode_t	m_iScoreBoardKey;
	bool			m_bFadeStarted;
};

class CBlackMesaTeamMenu : public CBlackMesaLoadFadePanel
{
	DECLARE_CLASS_SIMPLE( CBlackMesaTeamMenu, CBlackMesaLoadFadePanel );

public:
	CBlackMesaTeamMenu( vgui::Panel *pParent );
	virtual ~CBlackMesaTeamMenu();

	virtual const char *GetName( void ) { return PANEL_TEAM; }
	virtual void ShowPanel( bool bShow );
	virtual GameActionSet_t GetPreferredActionSet() { return GAME_ACTION_SET_IN_GAME_HUD; }

protected:
	virtual void OnCommand( const char *command );
	virtual void OnKeyCodePressed( vgui::KeyCode code );
	virtual void OnThink();

	void UpdateButtons();
	void UpdatePlayerCount( vgui::Label *pLabel, int iTeam );

	vgui::Label		*m_pSciPlayerCount;
	vgui::Label		*m_pMarinePlayerCount;
	vgui::Button	*m_pAutoJoinButton;
	vgui::Button	*m_pSpectateButton;
	vgui::Button	*m_pCancelTeamButton;
	ButtonCode_t	m_iScoreBoardKey;
	bool			m_bFadeStarted;
};

#endif // BMS_TEAMMENU_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 main menu: a column of slots, each a button with an expandable content panel
//
//===========================================================================//

#ifndef GAMEUIMAINMENU_H
#define GAMEUIMAINMENU_H
#pragma once

#include "vgui_controls/EditablePanel.h"
#include "EventDispatcher.h"

class HybridButton;

enum EMainMenuSlotFlag
{
	MAINMENU_FLAG_INGAME = 0,
	MAINMENU_FLAG_INVALID,
};

class MainMenuSlot : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( MainMenuSlot, vgui::EditablePanel );

public:
	MainMenuSlot( vgui::Panel *pParent, const char *pszName );
	virtual ~MainMenuSlot();

	virtual void ApplySettings( KeyValues *inResourceData );

	int m_nContentGap;
	HybridButton *m_pButton;
	vgui::EditablePanel *m_pContent;
	int m_nVisibleFlags;
};

class CGameUIMainMenu : public vgui::EditablePanel, public HybridButtonListener, public IConfirmationCallback
{
	DECLARE_CLASS_SIMPLE( CGameUIMainMenu, vgui::EditablePanel );

public:
	CGameUIMainMenu( vgui::Panel *pParent, const char *pszName );
	virtual ~CGameUIMainMenu();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void OnCommand( const char *command );
	virtual void LoadControlSettings( const char *dialogResourceName, const char *pathID = NULL, KeyValues *pPreloadedKeyValues = NULL, KeyValues *pConditions = NULL );

	virtual void OnHybridButtonPressed( HybridButton *pButton );
	virtual void OnConfirm();
	virtual void OnCancel();

	static bool IsInGame();

	void Activate();
	void Deactivate();
	void RunFrame( float flFrameTime );
	void ReloadLayout();
	void ResetSlots();
	void SetActiveSlot( int nSlot, bool bInstant );

private:
	void LayoutSlots();

	char m_szResourceFile[MAX_PATH];
	int m_nActiveSlot;
	CUtlVector< MainMenuSlot * > m_Slots;
	IEventHandler< IConfirmationCallback > m_ConfirmationHandler;
	IEventHandler< HybridButtonListener > m_ButtonHandler;
};

#endif // GAMEUIMAINMENU_H

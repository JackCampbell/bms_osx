//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 main menu
//
//===========================================================================//

#ifndef GAMEUIMAINMENU_H
#define GAMEUIMAINMENU_H
#pragma once

#include "vgui_controls/EditablePanel.h"

class HybridButton;

class HybridButtonListener
{
public:
	virtual void OnHybridButtonPressed( HybridButton *pButton ) = 0;
};

class IConfirmationCallback
{
public:
	virtual void OnConfirm() = 0;
	virtual void OnCancel() = 0;
};

class CGameUIMainMenu : public vgui::EditablePanel, public HybridButtonListener, public IConfirmationCallback
{
	DECLARE_CLASS_SIMPLE( CGameUIMainMenu, vgui::EditablePanel );

public:
	CGameUIMainMenu( vgui::Panel *pParent, const char *pszName );
	virtual ~CGameUIMainMenu();

	virtual void OnHybridButtonPressed( HybridButton *pButton );
	virtual void OnConfirm();
	virtual void OnCancel();

	void Activate();
	void Deactivate();
	void RunFrame( float flFrameTime );
	void ReloadLayout();

	char m_Unknown[0x2f0 - 0x19b];
};

#endif // GAMEUIMAINMENU_H

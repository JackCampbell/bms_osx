//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's main menu (from Portal 2's BaseModUI MainMenu)
//
//=============================================================================//

#ifndef MAINMENU_H
#define MAINMENU_H
#ifdef _WIN32
#pragma once
#endif

#include "BlackMesaBaseFrame.h"

class MainMenu : public CBlackMesaBaseFrame
{
	DECLARE_CLASS_SIMPLE( MainMenu, CBlackMesaBaseFrame );

public:
	MainMenu( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority );
	~MainMenu();

protected:
	virtual void OnCommand( const char *command );
};

#endif // MAINMENU_H

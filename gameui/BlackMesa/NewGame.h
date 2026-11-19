//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's new game (chapter selection) menu
//
//=============================================================================//

#ifndef NEWGAME_H
#define NEWGAME_H
#ifdef _WIN32
#pragma once
#endif

#include "BlackMesaBaseFrame.h"

class NewGame : public CBlackMesaBaseFrame
{
	DECLARE_CLASS_SIMPLE( NewGame, CBlackMesaBaseFrame );

public:
	NewGame( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority );
	~NewGame();
};

#endif // NEWGAME_H

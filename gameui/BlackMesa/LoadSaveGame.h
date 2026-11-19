//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's load and save game menus
//
//=============================================================================//

#ifndef LOADSAVEGAME_H
#define LOADSAVEGAME_H
#ifdef _WIN32
#pragma once
#endif

#include "BlackMesaBaseFrame.h"

class LoadSaveGame : public CBlackMesaBaseFrame, public IBaseModFrameListener
{
	DECLARE_CLASS_SIMPLE( LoadSaveGame, CBlackMesaBaseFrame );

public:
	LoadSaveGame( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority );
	~LoadSaveGame();

	virtual void RunFrame();

private:
	unsigned char m_Unwritten[0x38];
};

#endif // LOADSAVEGAME_H

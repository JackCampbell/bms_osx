//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Root of Black Mesa's GameUI2 panels (main menu, dialogs, blur background)
//
//===========================================================================//

#ifndef GAMEUIROOTPANEL_H
#define GAMEUIROOTPANEL_H
#pragma once

#include "vgui_controls/EditablePanel.h"

class CGameUIRootPanel : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CGameUIRootPanel, vgui::EditablePanel );

public:
	static CGameUIRootPanel *Create();
	static CGameUIRootPanel *Get();

	void OnGameUIActivated();
	void OnGameUIHidden();
	void OnLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog );
	void OnLevelLoadingFinished( bool bError, const char *failureReason, const char *extendedReason );
	void RunFrame( float flFrameTime );
};

#endif // GAMEUIROOTPANEL_H

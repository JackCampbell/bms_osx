//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 options dialog
//
//===========================================================================//

#ifndef GAMEUIOPTIONSPANEL_H
#define GAMEUIOPTIONSPANEL_H
#pragma once

#include "GameUIBasePanel.h"

class CGameUIOptionsPanel : public CGameUIBasePanel
{
	DECLARE_CLASS_SIMPLE( CGameUIOptionsPanel, CGameUIBasePanel );

public:
	CGameUIOptionsPanel( vgui::Panel *pParent, const char *pszName );
	virtual ~CGameUIOptionsPanel();
};

#endif // GAMEUIOPTIONSPANEL_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 menu button (text, icon and animated highlight)
//
//===========================================================================//

#ifndef HYBRIDBUTTON_H
#define HYBRIDBUTTON_H
#pragma once

#include "vgui_controls/Button.h"

class HybridButton : public vgui::Button
{
	DECLARE_CLASS_SIMPLE( HybridButton, vgui::Button );

public:
	HybridButton( vgui::Panel *pParent, const char *pszName, const char *pszText, vgui::Panel *pActionSignalTarget = NULL, const char *pszCommand = NULL );
	virtual ~HybridButton();

	char m_Unknown[0x358 - 0x20b];
};

#endif // HYBRIDBUTTON_H

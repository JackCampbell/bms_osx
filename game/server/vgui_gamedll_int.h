//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Server-side VGUI initialization for NavUI tools (SERVER_USES_VGUI).
//
//=============================================================================//

#ifndef VGUI_GAMEDLL_INT_H
#define VGUI_GAMEDLL_INT_H
#ifdef _WIN32
#pragma once
#endif

#ifdef SERVER_USES_VGUI

#include "interface.h"

namespace vgui
{
	class Panel;
}

#ifdef BMS_WIN32_SERVER
void ShowGameDLLPanel( vgui::Panel *pPanel );
bool CanShowGameDLLPanel( void );
void VGui_Shutdown( void );
bool VGui_Init( CreateInterfaceFn appSystemFactory );
#else
bool VGui_Init( CreateInterfaceFn appSystemFactory );
void VGui_Shutdown( void );
void ShowGameDLLPanel( vgui::Panel *pPanel );
bool CanShowGameDLLPanel( void );
#endif

#endif // SERVER_USES_VGUI

#endif // VGUI_GAMEDLL_INT_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Server-side VGUI initialization for NavUI tools (SERVER_USES_VGUI).
//
//=============================================================================//

#include "cbase.h"

#ifdef SERVER_USES_VGUI

#include "vgui_gamedll_int.h"
#include "ienginevgui.h"
#include <vgui/IVGui.h>
#include <vgui_controls/Controls.h>
#include <vgui_controls/Panel.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

void ShowGameDLLPanel( vgui::Panel *pPanel )
{
	vgui::VPANEL root = enginevgui->GetPanel( PANEL_GAMEDLL );
	pPanel->SetParent( root );
	pPanel->SetVisible( true );
	pPanel->SetEnabled( true );
	pPanel->MoveToFront();
	pPanel->InvalidateLayout();
}

bool CanShowGameDLLPanel( void )
{
#ifdef BMS_WIN32_SERVER
	const bool bCanShow = enginevgui->GetPanel( PANEL_GAMEDLL ) != NULL;
	return bCanShow;
#else
	return enginevgui->GetPanel( PANEL_GAMEDLL ) != NULL;
#endif
}

void VGui_Shutdown( void )
{
	vgui::ivgui()->RunFrame();
}

bool VGui_Init( CreateInterfaceFn appSystemFactory )
{
	if ( !vgui::VGui_InitInterfacesList( "GAMEDLL", &appSystemFactory, 1 ) )
		return false;

	return true;
}

#endif // SERVER_USES_VGUI

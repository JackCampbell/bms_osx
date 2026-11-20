//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's main menu (from Portal 2's BaseModUI MainMenu)
//
//=============================================================================//

#include "MainMenu.h"
#include "BlackMesaBasePanel.h"
#include "GenericConfirmation.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//=============================================================================
static void AcceptQuitGameCallback()
{
	CBlackMesaBasePanel::GetSingleton().OnCommand( "QuitGame_NoConfirm" );
}

//=============================================================================
MainMenu::~MainMenu()
{
}

//=============================================================================
void MainMenu::OnCommand( const char *command )
{
	if ( !V_stricmp( command, "NewGame" ) )
	{
		CBlackMesaBasePanel::GetSingleton().OpenWindow( WT_NEWGAME, this, true );
	}
	else if ( !V_stricmp( command, "SaveGame" ) )
	{
		CBlackMesaBasePanel::GetSingleton().OpenWindow( WT_SAVEGAME, this, true );
	}
	else if ( !V_stricmp( command, "LoadGame" ) )
	{
		CBlackMesaBasePanel::GetSingleton().OpenWindow( WT_LOADGAME, this, true );
	}
	else if ( !V_stricmp( command, "Options" ) )
	{
		CBlackMesaBasePanel::GetSingleton().OpenWindow( WT_GAMEOPTIONS, this, true );
	}
	else if ( !V_stricmp( command, "QuitGame" ) )
	{
		GenericConfirmation *confirmation = static_cast< GenericConfirmation * >( CBlackMesaBasePanel::GetSingleton().OpenWindow( WT_GENERICCONFIRMATION, NULL, false ) );
		if ( confirmation )
		{
			GenericConfirmation::Data_t data;

			data.pWindowTitle = "#GameUI_QuitConfirmationTitle";
			data.pMessageText = "#GameUI_QuitConfirmationText";

			data.bOkButtonEnabled = true;
			data.pfnOkCallback = &AcceptQuitGameCallback;
			data.bCancelButtonEnabled = true;

			confirmation->SetUsageData( data );

			NavigateFrom();
		}
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

//=============================================================================
MainMenu::MainMenu( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority ) :
	BaseClass( parent, panelName, windowType, windowPriority )
{
	m_bUnknown22e = true;
	SetDeleteSelfOnClose( true );
}

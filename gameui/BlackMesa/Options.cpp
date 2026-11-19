//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's options pages for the BaseModUI-style menus
//
//=============================================================================//

#include "Options.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//=============================================================================
Options::~Options()
{
	delete m_pOptionsList;
}

//=============================================================================
void Options::OnCommand( const char *command )
{
	if ( !V_stricmp( command, "GameOptions" ) )
	{
		Close();
		CBlackMesaBasePanel::GetSingleton().OpenWindow( WT_GAMEOPTIONS, CBlackMesaBasePanel::GetSingleton().GetWindow( WT_MAINMENU ), true );
	}
	else if ( !V_stricmp( command, "MouseKeyboardOptions" ) )
	{
		Close();
		CBlackMesaBasePanel::GetSingleton().OpenWindow( WT_MOUSEKEYBOARDOPTIONS, CBlackMesaBasePanel::GetSingleton().GetWindow( WT_MAINMENU ), true );
	}
	else if ( !V_stricmp( command, "AudioOptions" ) )
	{
		Close();
		CBlackMesaBasePanel::GetSingleton().OpenWindow( WT_AUDIOOPTIONS, CBlackMesaBasePanel::GetSingleton().GetWindow( WT_MAINMENU ), true );
	}
	else if ( !V_stricmp( command, "VideoOptions" ) )
	{
		Close();
		CBlackMesaBasePanel::GetSingleton().OpenWindow( WT_VIDEOOPTIONS, CBlackMesaBasePanel::GetSingleton().GetWindow( WT_MAINMENU ), true );
	}
	else if ( !V_stricmp( command, "Reset" ) )
	{
		ResetOptions();
	}
	else if ( !V_stricmp( command, "Apply" ) )
	{
		ApplyOptions();
	}
	else if ( !V_stricmp( command, "Default" ) )
	{
		DefaultOptions();
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

//=============================================================================
void Options::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	RefreshList();
}

//=============================================================================
Options::Options( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority ) :
	BaseClass( parent, panelName, windowType, windowPriority )
{
	m_bUnknown22e = true;
	SetDeleteSelfOnClose( true );

	m_pOptionsList = new GenericPanelList( this, "OptionsList", GenericPanelList::ISM_PERITEM | GenericPanelList::ISM_ALPHA_INVISIBLE );
}

//=============================================================================
void Options::RefreshList()
{
	m_pOptionsList->RemoveAllPanelItems( false );
	PopulateOptions();
	m_pOptionsList->SetScrollBarVisible( true );
}

//=============================================================================
Options *Options::Create( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority )
{
	switch ( windowType )
	{
	case WT_GAMEOPTIONS:
		return new GameOptions( parent, panelName, windowPriority );
	case WT_MOUSEKEYBOARDOPTIONS:
		return new MouseKeyboardOptions( parent, panelName, windowPriority );
	case WT_AUDIOOPTIONS:
		return new AudioOptions( parent, panelName, windowPriority );
	case WT_VIDEOOPTIONS:
		return new VideoOptions( parent, panelName, WT_VIDEOOPTIONS, windowPriority );
	default:
		return NULL;
	}
}

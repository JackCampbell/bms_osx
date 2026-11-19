//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's new game (chapter selection) menu
//
// Not reconstructed yet (retail 0x20c4e0-0x20f220: NewGame and ChapterSelection); these
// definitions only keep GameUI linking.
//
//=============================================================================//

#include "NewGame.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

NewGame::NewGame( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority ) :
	BaseClass( parent, panelName, windowType, windowPriority )
{
	m_bUnknown22e = true;
	SetDeleteSelfOnClose( true );
}

NewGame::~NewGame()
{
}

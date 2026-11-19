//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's load and save game menus
//
// Not reconstructed yet (retail 0x207440-0x20bda0: LoadSaveGame, SaveGameItem, SaveGameImage,
// IBaseModFrameListener); these definitions only keep GameUI linking.
//
//=============================================================================//

#include "LoadSaveGame.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IBaseModFrameListener::~IBaseModFrameListener()
{
	CBlackMesaBasePanel::RemoveFrameListener( this );
}

LoadSaveGame::LoadSaveGame( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority ) :
	BaseClass( parent, panelName, windowType, windowPriority )
{
	m_bUnknown22e = true;
	SetDeleteSelfOnClose( true );
	CBlackMesaBasePanel::AddFrameListener( this );
}

LoadSaveGame::~LoadSaveGame()
{
}

void LoadSaveGame::RunFrame()
{
}

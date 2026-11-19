//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: multiplayer character customization
//
//=============================================================================//

#include "CharacterDialog.h"

#include <vgui_controls/Button.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CCharacterDialog::CCharacterDialog( vgui::Panel *parent ) : BaseClass( parent, "CharacterDialog" )
{
	m_StudioHdr.Init( NULL );
	SetSizeable( false );
	SetTitle( "#GameUI_CharacterDialog", true );
	SetApplyButtonVisible( true );

	m_pCharacterFile = NULL;
	m_pModelPreview = NULL;
	m_pPresetList = NULL;
	m_pNewPresetButton = NULL;
	m_pDeletePresetButton = NULL;
	m_pSubModel = NULL;
	m_pSubFace = NULL;

	LoadControlSettings( "Resource\\CharacterDialog.res" );
}

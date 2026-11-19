//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: character dialog page for the items
//
//=============================================================================//

#include "CharacterSubItems.h"
#include "CharacterDialog.h"
#include "CharacterPreview.h"

#include "tier1/convar.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

void CCharacterSubItems::UpdateFromCharacter()
{
}

CCharacterSubItems::~CCharacterSubItems()
{
}

void CCharacterSubItems::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "Resource/CharacterSubItems.res" );
}

void CCharacterSubItems::OnPageShow()
{
	CCharacterDialog *pDialog = GetCharacterDialog();
	if ( pDialog )
	{
		pDialog->GetModelPreview()->LookAtBody( 180.0f, true );
	}
}

void CCharacterSubItems::OnApplyChanges()
{
	CCharacter character = GetActiveCharacter();

	ConVarRef cl_charactername( "cl_charactername", true );
	cl_charactername.SetValue( character.GetName() );

	CCharacterDialog *pDialog = GetCharacterDialog();
	if ( pDialog )
	{
		pDialog->SaveCharacters();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CCharacterSubItems::CCharacterSubItems( Panel *parent ) : BaseClass( parent )
{
	LoadControlSettings( "Resource/CharacterSubItems.res" );
}

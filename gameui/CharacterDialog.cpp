//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: multiplayer character customization
//
//=============================================================================//

#include "CharacterDialog.h"
#include "CharacterPreview.h"
#include "CharacterSubModel.h"
#include "CharacterSubFace.h"

#include <vgui_controls/Button.h>
#include <vgui_controls/ComboBox.h>
#include <vgui_controls/PropertySheet.h>
#include "datacache/imdlcache.h"
#include "tier3/tier3.h"
#include "tier1/convar.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: Preset list; typing renames the active preset
//-----------------------------------------------------------------------------
class CCharacterComboBox : public vgui::ComboBox
{
	DECLARE_CLASS_SIMPLE( CCharacterComboBox, vgui::ComboBox );

public:
	CCharacterComboBox( Panel *parent, const char *panelName, int numLines, bool allowEdit ) : BaseClass( parent, panelName, numLines, allowEdit ) {}

	virtual void OnKeyCodeTyped( KeyCode code )
	{
		BaseClass::OnKeyCodeTyped( code );

		CCharacterDialog *pDialog = dynamic_cast< CCharacterDialog * >( GetParent() );
		if ( pDialog )
		{
			pDialog->OnPresetNameChanged();
		}
	}

	virtual void OnKeyTyped( wchar_t unichar )
	{
		BaseClass::OnKeyTyped( unichar );

		CCharacterDialog *pDialog = dynamic_cast< CCharacterDialog * >( GetParent() );
		if ( pDialog )
		{
			pDialog->OnPresetNameChanged();
		}
	}

	virtual void OnMenuItemSelected()
	{
		BaseClass::OnMenuItemSelected();

		CCharacterDialog *pDialog = dynamic_cast< CCharacterDialog * >( GetParent() );
		if ( pDialog )
		{
			pDialog->UpdateSubTabs();
		}
	}
};

class CNewCharacterButton : public Button
{
	DECLARE_CLASS_SIMPLE( CNewCharacterButton, Button );

public:
	CNewCharacterButton( Panel *parent, const char *panelName, const char *text, Panel *pActionSignalTarget = NULL, const char *pCmd = NULL ) : BaseClass( parent, panelName, text, pActionSignalTarget, pCmd ) {}

	virtual void DoClick()
	{
		BaseClass::DoClick();

		CCharacterDialog *pDialog = dynamic_cast< CCharacterDialog * >( GetParent() );
		if ( pDialog )
		{
			pDialog->OnNewCharacter();
		}
	}
};

class CDeleteCharacterButton : public Button
{
	DECLARE_CLASS_SIMPLE( CDeleteCharacterButton, Button );

public:
	CDeleteCharacterButton( Panel *parent, const char *panelName, const char *text, Panel *pActionSignalTarget = NULL, const char *pCmd = NULL ) : BaseClass( parent, panelName, text, pActionSignalTarget, pCmd ) {}

	virtual void DoClick()
	{
		BaseClass::DoClick();

		CCharacterDialog *pDialog = dynamic_cast< CCharacterDialog * >( GetParent() );
		if ( pDialog )
		{
			pDialog->OnDeleteCharacter();
		}
	}
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCharacterDialog::PerformLayout()
{
	BaseClass::PerformLayout();

	GetPropertySheet()->SetBounds( 390, 40, 380, 440 );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CCharacterDialog::~CCharacterDialog()
{
	m_pCharacterFile->DeleteThis();

	delete m_pModelPreview;
	m_pModelPreview = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: The preset combo box text was edited
//-----------------------------------------------------------------------------
void CCharacterDialog::OnPresetNameChanged()
{
	int itemID = m_pPresetList->GetActiveItem();

	char szName[512];
	szName[sizeof( szName ) - 1] = '\0';
	m_pPresetList->GetText( szName, sizeof( szName ) - 1 );

	CCharacter character( m_pPresetList->GetActiveItemUserData() );
	character.SetName( szName );

	m_pPresetList->UpdateItem( itemID, szName, NULL );

	GetActivePage()->PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCharacterDialog::UpdateSubTabs( int nUpdate )
{
	if ( nUpdate != UPDATE_FACE )
	{
		m_pSubModel->UpdateFromCharacter();
	}

	m_StudioHdr.Init( g_pMDLCache->GetStudioHdr( GetModelPreview()->m_RootMDL.m_MDL.GetMDL() ) );

	if ( nUpdate != UPDATE_MODEL )
	{
		m_pSubFace->UpdateFromCharacter();
	}
}

CCharacterPreview *CCharacterDialog::GetModelPreview()
{
	return m_pModelPreview;
}

CCharacterFile *CCharacterDialog::GetCharacterFile()
{
	return m_pCharacterFile;
}

CCharacter CCharacterDialog::GetActiveCharacter()
{
	return CCharacter( m_pPresetList->GetActiveItemUserData() );
}

CCharacterModel CCharacterDialog::GetActiveModel()
{
	return m_pSubModel->GetActiveModel();
}

CStudioHdr *CCharacterDialog::GetStudioHdr()
{
	return &m_StudioHdr;
}

//-----------------------------------------------------------------------------
// Purpose: Writes the presets in combo box order
//-----------------------------------------------------------------------------
void CCharacterDialog::SaveCharacters()
{
	m_pCharacterFile->ClearAll();

	int nCount = m_pPresetList->GetItemCount();
	for ( int i = 0; i < nCount; i++ )
	{
		int itemID = m_pPresetList->GetItemIDFromRow( i );
		CCharacter character( m_pPresetList->GetItemUserData( itemID ) );
		m_pCharacterFile->Add( character );
	}

	m_pCharacterFile->Write();
}

void CCharacterDialog::CreateModelPreview()
{
	m_pModelPreview = new CCharacterPreview( this, "ModelPreview" );
}

void CCharacterDialog::CreateSubTabs()
{
	m_pSubModel = new CCharacterSubModel( this );
	AddPage( m_pSubModel, "#GameUI_CharacterSubModel" );

	m_pSubFace = new CCharacterSubFace( this );
	AddPage( m_pSubFace, "#GameUI_CharacterSubFace" );

	GetPropertySheet()->SetTabWidth( 84 );
}

//-----------------------------------------------------------------------------
// Purpose: Fills the preset list from the character file
//-----------------------------------------------------------------------------
void CCharacterDialog::LoadPresets()
{
	m_pPresetList = new CCharacterComboBox( this, "PresetList", 20, false );

	ConVarRef cl_charactername( "cl_charactername", true );

	int nActive = 0;
	int nCount = m_pCharacterFile->GetCharacterCount();
	for ( int i = 0; i < nCount; i++ )
	{
		CCharacter character = m_pCharacterFile->GetCharacterByIndex( i );
		int itemID = m_pPresetList->AddItem( character.GetName(), character.GetRawKeyValues() );
		character.SetRawKeyValues( m_pPresetList->GetItemUserData( itemID ) );
		character.SetComboBoxId( itemID );

		if ( !V_strcmp( cl_charactername.GetString(), character.GetName() ) )
		{
			nActive = itemID;
		}
	}

	m_pPresetList->SilentActivateItem( nActive );

	UpdateSubTabs();
}

void CCharacterDialog::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadPresets();

	LoadControlSettings( "Resource\\CharacterDialog.res" );
}

void CCharacterDialog::OnCancel()
{
	BaseClass::OnCancel();

	ClearPresets();
	LoadPresets();
}

void CCharacterDialog::CreateButtons()
{
	m_pNewPresetButton = new CNewCharacterButton( this, "NewPreset", "#GameUI_CharacterNew" );
	m_pDeletePresetButton = new CDeleteCharacterButton( this, "DeletePresent", "#GameUI_CharacterDelete" );
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CCharacterDialog::CCharacterDialog( vgui::Panel *parent ) : BaseClass( parent, "CharacterDialog" )
{
	m_StudioHdr.Init( NULL );

	SetSizeable( false );
	SetTitle( "#GameUI_CharacterDialog", true );
	SetApplyButtonVisible( true );

	m_pCharacterFile = CCharacterFile::LoadCharacterFile();

	CreateModelPreview();
	CreateSubTabs();
	CreateButtons();

	LoadControlSettings( "Resource\\CharacterDialog.res" );
}

void CCharacterDialog::NewCharacter( bool bActivate )
{
	CCharacter character = m_pCharacterFile->CreateNewCharacter();
	int itemID = m_pPresetList->AddItem( character.GetName(), character.GetRawKeyValues() );
	character.SetRawKeyValues( m_pPresetList->GetItemUserData( itemID ) );
	character.SetComboBoxId( itemID );

	m_pPresetList->ActivateItem( itemID );

	UpdateSubTabs();
}

void CCharacterDialog::OnNewCharacter()
{
	NewCharacter( true );

	GetActivePage()->PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

void CCharacterDialog::OnDeleteCharacter()
{
	int nRow = GetRowForItemID( m_pPresetList->GetActiveItem() );
	m_pPresetList->DeleteItem( m_pPresetList->GetActiveItem() );

	if ( m_pPresetList->GetItemCount() == 0 )
	{
		NewCharacter( true );
	}
	else
	{
		if ( nRow >= m_pPresetList->GetItemCount() )
		{
			nRow = m_pPresetList->GetItemCount() - 1;
		}

		m_pPresetList->ActivateItemByRow( nRow );
	}

	GetActivePage()->PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

void CCharacterDialog::ClearPresets()
{
	m_pPresetList->RemoveAll();
}

int CCharacterDialog::GetRowForItemID( int itemID )
{
	int nCount = m_pPresetList->GetItemCount();
	for ( int i = 0; i < nCount; i++ )
	{
		if ( m_pPresetList->GetItemIDFromRow( i ) == itemID )
			return i;
	}

	return 0;
}

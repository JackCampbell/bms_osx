//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: character dialog page for the model, skin and colors
//
//=============================================================================//

#include "CharacterSubModel.h"
#include "CharacterDialog.h"
#include "CharacterPreview.h"

#include <vgui_controls/ComboBox.h>
#include "matsys_controls/colorpickerpanel.h"
#include "filesystem.h"
#include "studio.h"
#include "tier1/convar.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: Model list; selecting a model updates the preview and the skins
//-----------------------------------------------------------------------------
class CModelComboBox : public ComboBox
{
	DECLARE_CLASS_SIMPLE( CModelComboBox, vgui::ComboBox );

public:
	CModelComboBox( Panel *parent, const char *panelName, int numLines, bool allowEdit ) : BaseClass( parent, panelName, numLines, allowEdit ) {}

	virtual void OnMenuItemSelected()
	{
		BaseClass::OnMenuItemSelected();

		CCharacterSubModel *pSubModel = dynamic_cast< CCharacterSubModel * >( GetParent() );
		if ( pSubModel )
		{
			pSubModel->OnModelSelected();
		}
	}
};

class CSkinComboBox : public ComboBox
{
	DECLARE_CLASS_SIMPLE( CSkinComboBox, vgui::ComboBox );

public:
	CSkinComboBox( Panel *parent, const char *panelName, int numLines, bool allowEdit ) : BaseClass( parent, panelName, numLines, allowEdit ) {}

	virtual void OnMenuItemSelected()
	{
		BaseClass::OnMenuItemSelected();

		CCharacterSubModel *pSubModel = dynamic_cast< CCharacterSubModel * >( GetParent() );
		if ( pSubModel )
		{
			pSubModel->OnSkinSelected();
		}
	}
};

//-----------------------------------------------------------------------------
// Purpose: Picks one of the character's colors; cancelling restores all three
//-----------------------------------------------------------------------------
class CCharacterColorPickerButton : public CColorPickerButton
{
	DECLARE_CLASS_SIMPLE( CCharacterColorPickerButton, CColorPickerButton );

public:
	CCharacterColorPickerButton( int nColor, Panel *parent, const char *pName, Panel *pActionSignalTarget = NULL ) : BaseClass( parent, pName, pActionSignalTarget ), m_nColor( nColor ) {}

	virtual void DoClick()
	{
		CCharacterSubModel *pSubModel = dynamic_cast< CCharacterSubModel * >( GetParent() );
		if ( pSubModel )
		{
			CCharacter character = pSubModel->GetActiveCharacter();
			m_StartColors[0] = character.GetColor( CCharacter::CHARACTER_COLOR_PRIMARY );
			m_StartColors[1] = character.GetColor( CCharacter::CHARACTER_COLOR_SECONDARY );
			m_StartColors[2] = character.GetColor( CCharacter::CHARACTER_COLOR_TERTIARY );
		}

		BaseClass::DoClick();
	}

	virtual void OnPicked( KeyValues *data )
	{
		BaseClass::OnPicked( data );

		CCharacterSubModel *pSubModel = dynamic_cast< CCharacterSubModel * >( GetParent() );
		if ( pSubModel )
		{
			pSubModel->OnColorPicked( m_nColor, data->GetColor( "color" ) );
		}
	}

	virtual void OnCancelled()
	{
		CCharacterSubModel *pSubModel = dynamic_cast< CCharacterSubModel * >( GetParent() );
		if ( pSubModel )
		{
			pSubModel->RestoreColors( m_StartColors );
		}
	}

	virtual void OnPreview( KeyValues *data )
	{
		BaseClass::OnPreview( data );

		CCharacterSubModel *pSubModel = dynamic_cast< CCharacterSubModel * >( GetParent() );
		if ( pSubModel )
		{
			pSubModel->PreviewColor( m_nColor, data->GetColor( "color" ) );
		}
	}

private:
	Color m_StartColors[3];
	int m_nColor;
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCharacterModel::FindPreview()
{
	if ( !m_pKv )
		return;

	for ( KeyValues *pSub = m_pKv->GetFirstTrueSubKey(); pSub; pSub = pSub->GetNextKey() )
	{
		if ( !V_strcmp( pSub->GetName(), "preview" ) )
		{
			m_pPreview = pSub;
		}
	}
}

CCharacterSubModel::~CCharacterSubModel()
{
}

void CCharacterSubModel::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "Resource/CharacterSubModel.res" );
}

void CCharacterSubModel::OnPageShow()
{
	CCharacterDialog *pDialog = GetCharacterDialog();
	if ( pDialog )
	{
		pDialog->GetModelPreview()->LookAtBody( 180.0f, true );
	}
}

void CCharacterSubModel::OnApplyChanges()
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

CCharacterModel CCharacterSubModel::GetActiveModel()
{
	return CCharacterModel( m_pModelList->GetActiveItemUserData() );
}

CCharacterSkin CCharacterSubModel::GetActiveSkin()
{
	return CCharacterSkin( m_pSkinList->GetActiveItemUserData() );
}

//-----------------------------------------------------------------------------
// Purpose: Colors
//-----------------------------------------------------------------------------
void CCharacterSubModel::UpdateColorPickers()
{
	CCharacter character = GetActiveCharacter();

	m_pColorPickers[0]->SetColor( character.GetColor( CCharacter::CHARACTER_COLOR_PRIMARY ) );
	m_pColorPickers[1]->SetColor( character.GetColor( CCharacter::CHARACTER_COLOR_SECONDARY ) );
	m_pColorPickers[2]->SetColor( character.GetColor( CCharacter::CHARACTER_COLOR_TERTIARY ) );
}

void CCharacterSubModel::ApplyColorPickers()
{
	CCharacter character = GetActiveCharacter();

	character.SetColor( CCharacter::CHARACTER_COLOR_PRIMARY, m_pColorPickers[0]->GetColor() );
	character.SetColor( CCharacter::CHARACTER_COLOR_SECONDARY, m_pColorPickers[1]->GetColor() );
	character.SetColor( CCharacter::CHARACTER_COLOR_TERTIARY, m_pColorPickers[2]->GetColor() );
}

void CCharacterSubModel::UpdatePreviewColors()
{
	CCharacterPreview *pPreview = GetModelPreview();
	if ( !pPreview )
		return;

	CCharacter character = GetActiveCharacter();

	Color primary = character.GetColor( CCharacter::CHARACTER_COLOR_PRIMARY );
	Color secondary = character.GetColor( CCharacter::CHARACTER_COLOR_SECONDARY );
	Color tertiary = character.GetColor( CCharacter::CHARACTER_COLOR_TERTIARY );

	pPreview->SetColor( CCharacter::CHARACTER_COLOR_PRIMARY, primary );
	pPreview->SetColor( CCharacter::CHARACTER_COLOR_SECONDARY, secondary );
	pPreview->SetColor( CCharacter::CHARACTER_COLOR_TERTIARY, tertiary );
}

void CCharacterSubModel::OnColorPicked( int nColor, const Color &color )
{
	CCharacter character = GetActiveCharacter();
	character.SetColor( (CCharacter::ECharacterColor)nColor, color );
	UpdatePreviewColors();

	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

void CCharacterSubModel::PreviewColor( int nColor, const Color &color )
{
	CCharacter character = GetActiveCharacter();
	character.SetColor( (CCharacter::ECharacterColor)nColor, color );
	UpdatePreviewColors();
}

void CCharacterSubModel::RestoreColors( const Color *pColors )
{
	CCharacter character = GetActiveCharacter();

	character.SetColor( CCharacter::CHARACTER_COLOR_PRIMARY, pColors[0] );
	character.SetColor( CCharacter::CHARACTER_COLOR_SECONDARY, pColors[1] );
	character.SetColor( CCharacter::CHARACTER_COLOR_TERTIARY, pColors[2] );

	UpdatePreviewColors();
}

//-----------------------------------------------------------------------------
// Purpose: Fills the model list from the player model manifest
//-----------------------------------------------------------------------------
void CCharacterSubModel::CreateModelList()
{
	m_pModelList = new CModelComboBox( this, "ModelList", 20, false );

	KeyValues *pManifest = new KeyValues( "playermodel_manifest.txt" );
	if ( !pManifest->LoadFromFile( g_pFullFileSystem, "scripts/playermodel_manifest.txt", "MOD" ) )
	{
		Error( "Failed to open scripts/playermodel_manifest.txt\n" );
		pManifest->deleteThis();
		return;
	}

	for ( KeyValues *pModel = pManifest->GetFirstSubKey(); pModel; pModel = pModel->GetNextKey() )
	{
		const char *pszLabel = pModel->GetString( "label", "ERROR STRING" );
		int itemID = m_pModelList->AddItem( pszLabel, pModel );

		CCharacterModel model( m_pModelList->GetItemUserData( itemID ) );
		if ( model.m_pKv )
		{
			model.m_pKv->SetInt( "_combobox_id", itemID );
		}
	}

	pManifest->deleteThis();
}

void CCharacterSubModel::CreateSkinList()
{
	m_pSkinList = new CSkinComboBox( this, "SkinList", 20, false );
}

void CCharacterSubModel::CreateColorPickers()
{
	m_pColorPickers[0] = new CCharacterColorPickerButton( CCharacter::CHARACTER_COLOR_PRIMARY, this, "PrimaryPicker" );
	m_pColorPickers[1] = new CCharacterColorPickerButton( CCharacter::CHARACTER_COLOR_SECONDARY, this, "SecondaryPicker" );
	m_pColorPickers[2] = new CCharacterColorPickerButton( CCharacter::CHARACTER_COLOR_TERTIARY, this, "TertiaryPicker" );
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CCharacterSubModel::CCharacterSubModel( Panel *parent ) : BaseClass( parent )
{
	LoadControlSettings( "Resource/CharacterSubModel.res" );

	CreateModelList();
	CreateSkinList();
	CreateColorPickers();
}

//-----------------------------------------------------------------------------
// Purpose: One entry per skin family of the previewed model
//-----------------------------------------------------------------------------
void CCharacterSubModel::UpdateSkinList()
{
	m_pSkinList->RemoveAll();

	studiohdr_t *pStudioHdr = GetStudioHdr();
	if ( !pStudioHdr )
		return;

	CCharacter character = GetActiveCharacter();

	int nActive = 0;
	for ( int i = 0; i < pStudioHdr->numskinfamilies; i++ )
	{
		char szSkin[512];
		V_snprintf( szSkin, sizeof( szSkin ) - 1, "#%s_Skin%d", GetActiveModel().GetName(), i );

		KeyValues *pKv = new KeyValues( szSkin );
		int itemID = m_pSkinList->AddItem( szSkin, pKv );

		KeyValues *pData = m_pSkinList->GetItemUserData( itemID );
		if ( pData )
		{
			pData->SetInt( "_combobox_id", itemID );
			pData->SetInt( "index", i );
		}

		if ( character.GetSkin() == i )
		{
			nActive = itemID;
		}

		pKv->deleteThis();
	}

	m_pSkinList->SilentActivateItem( nActive );
}

void CCharacterSubModel::UpdateBodygroups( int nSkin )
{
	CCharacterPreview *pPreview = GetModelPreview();
	if ( !pPreview )
		return;

	pPreview->ResetBodygroups();

	KeyValues *pModel = m_pModelList->GetActiveItemUserData();
	if ( !pModel )
		return;

	KeyValues *pOverrides = pModel->FindKey( "bodygroup_overrides" );
	if ( !pOverrides )
		return;

	char szSkin[32];
	V_snprintf( szSkin, sizeof( szSkin ) - 1, "%d", nSkin );

	KeyValues *pSkin = pOverrides->FindKey( szSkin );
	if ( !pSkin )
		return;

	for ( KeyValues *pGroup = pSkin->GetFirstSubKey(); pGroup; pGroup = pGroup->GetNextKey() )
	{
		int iGroup = pPreview->FindBodygroupByName( pGroup->GetName() );
		if ( iGroup >= 0 )
		{
			pPreview->SetBodygroup( iGroup, pGroup->GetInt() );
		}
	}
}

void CCharacterSubModel::SetModel( CCharacterModel &model, bool bSelect )
{
	CCharacterPreview *pPreview = GetModelPreview();
	if ( pPreview )
	{
		pPreview->SetModel( model.GetModel(), model.GetBodyActivity(), model.GetFaceActivity() );
		pPreview->SetMergeModel( model.GetWeapon() );
		pPreview->LookAtBody( 180.0f, true );
	}

	CCharacter character = GetActiveCharacter();
	character.SetType( model.GetName() );

	if ( bSelect )
	{
		m_pModelList->SilentActivateItem( model.GetComboBoxId() );
	}

	if ( V_strstr( model.GetModel(), "mp_guard.mdl" ) )
	{
		GetModelPreview()->SetBodygroup( GetModelPreview()->FindBodygroupByName( "chest" ), 1 );
	}

	UpdatePreviewColors();
}

void CCharacterSubModel::OnModelSelected()
{
	CCharacterModel model = GetActiveModel();
	SetModel( model, false );

	UpdateSkinList();

	CCharacterDialog *pDialog = GetCharacterDialog();
	if ( pDialog )
	{
		pDialog->UpdateSubTabs( CCharacterDialog::UPDATE_FACE );
	}

	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

void CCharacterSubModel::SetSkin( CCharacterSkin &skin, bool bSelect )
{
	int nSkin = skin.GetIndex();

	CCharacterPreview *pPreview = GetModelPreview();
	if ( pPreview )
	{
		pPreview->SetSkin( nSkin );
		UpdateBodygroups( nSkin );
	}

	CCharacter character = GetActiveCharacter();
	character.SetSkin( nSkin );

	if ( bSelect )
	{
		m_pSkinList->ActivateItem( skin.GetComboBoxId() );
	}

	UpdatePreviewColors();
}

void CCharacterSubModel::OnSkinSelected()
{
	CCharacterSkin skin( m_pSkinList->GetItemUserData( m_pSkinList->GetActiveItem() ) );
	SetSkin( skin, false );

	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

void CCharacterSubModel::SetSkinByIndex( int nIndex, bool bSelect )
{
	CCharacterSkin skin = FindSkin( nIndex );
	SetSkin( skin, bSelect );
}

void CCharacterSubModel::SetSkinByItemID( int itemID, bool bSelect )
{
	CCharacterSkin skin( m_pSkinList->GetItemUserData( itemID ) );
	SetSkin( skin, bSelect );
}

CCharacterModel CCharacterSubModel::FindModel( const char *pszName )
{
	int nCount = m_pModelList->GetItemCount();
	for ( int i = 0; i < nCount; i++ )
	{
		CCharacterModel model( m_pModelList->GetItemUserData( m_pModelList->GetItemIDFromRow( i ) ) );
		if ( !V_strcmp( model.GetName(), pszName ) )
			return model;
	}

	return CCharacterModel( NULL );
}

void CCharacterSubModel::SetModel( const char *pszName, bool bSelect )
{
	CCharacterModel model = FindModel( pszName );
	SetModel( model, bSelect );
}

void CCharacterSubModel::UpdateFromCharacter()
{
	CCharacter character = GetActiveCharacter();

	CCharacterModel model = FindModel( character.GetType() );
	SetModel( model, true );

	UpdateSkinList();
	UpdateColorPickers();
	UpdatePreviewColors();

	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

CCharacterSkin CCharacterSubModel::FindSkin( int nIndex )
{
	int nCount = m_pSkinList->GetItemCount();
	for ( int i = 0; i < nCount; i++ )
	{
		CCharacterSkin skin( m_pSkinList->GetItemUserData( m_pSkinList->GetItemIDFromRow( i ) ) );
		if ( skin.GetIndex() == nIndex )
			return skin;
	}

	return CCharacterSkin( NULL );
}

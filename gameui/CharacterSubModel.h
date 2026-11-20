//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: character dialog page for the model, skin and colors
//
//=============================================================================//

#ifndef CHARACTERSUBMODEL_H
#define CHARACTERSUBMODEL_H
#ifdef _WIN32
#pragma once
#endif

#include "CharacterSubTab.h"
#include "KeyValues.h"
#include "tier1/strtools.h"

namespace vgui
{
	class ComboBox;
}

class CCharacterColorPickerButton;

//-----------------------------------------------------------------------------
// A model entry of the character manifest and its "preview" settings
//-----------------------------------------------------------------------------
class CCharacterModel
{
public:
	CCharacterModel( KeyValues *pKv ) : m_pKv( pKv )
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

	const char *GetName() { return m_pKv ? m_pKv->GetName() : "mp_scientist_hev"; }
	const char *GetModel() { return m_pKv ? m_pKv->GetString( "model", "models/error.mdl" ) : "models/error.mdl"; }
	int GetComboBoxId() { return m_pKv ? m_pKv->GetInt( "_combobox_id" ) : 0; }

	const char *GetFaceActivity() { return m_pPreview ? m_pPreview->GetString( "face_activity", "ACT_DIERAGDOLL" ) : "ACT_DIERAGDOLL"; }
	const char *GetBodyActivity() { return m_pPreview ? m_pPreview->GetString( "body_activity", "ACT_BMMP_IDLE_CROWBAR" ) : "ACT_BMMP_IDLE_CROWBAR"; }
	const char *GetWeapon() { return m_pPreview ? m_pPreview->GetString( "weapon", "models/error.mdl" ) : "models/error.mdl"; }

	KeyValues *m_pKv;
	KeyValues *m_pPreview;
};

class CCharacterSkin
{
public:
	CCharacterSkin( KeyValues *pKv ) : m_pKv( pKv ) {}

	int GetIndex() { return m_pKv ? m_pKv->GetInt( "index" ) : 0; }
	int GetComboBoxId() { return m_pKv ? m_pKv->GetInt( "_combobox_id" ) : 0; }

	KeyValues *m_pKv;
};

class CCharacterSubModel : public CCharacterSubTab
{
	DECLARE_CLASS_SIMPLE( CCharacterSubModel, CCharacterSubTab );

public:
	CCharacterSubModel( vgui::Panel *parent );
	~CCharacterSubModel();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void OnPageShow();
	virtual void OnApplyChanges();
	virtual void UpdateFromCharacter();

	CCharacterModel GetActiveModel();
	CCharacterSkin GetActiveSkin();

	void UpdateColorPickers();
	void ApplyColorPickers();
	void UpdatePreviewColors();
	void OnColorPicked( int nColor, const Color &color );
	void PreviewColor( int nColor, const Color &color );
	void RestoreColors( const Color *pColors );

	void OnModelSelected();
	void OnSkinSelected();

	void SetModel( CCharacterModel &model, bool bSelect );
	void SetModel( const char *pszName, bool bSelect );
	void SetSkin( CCharacterSkin &skin, bool bSelect );
	void SetSkinByIndex( int nIndex, bool bSelect );
	void SetSkinByItemID( int itemID, bool bSelect );

	CCharacterModel FindModel( const char *pszName );
	CCharacterSkin FindSkin( int nIndex );

private:
	void CreateModelList();
	void CreateSkinList();
	void CreateColorPickers();
	void UpdateSkinList();
	void UpdateBodygroups( int nSkin );

	vgui::ComboBox *m_pModelList;
	vgui::ComboBox *m_pSkinList;
	CCharacterColorPickerButton *m_pColorPickers[3];
};

#endif // CHARACTERSUBMODEL_H

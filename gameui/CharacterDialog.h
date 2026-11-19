//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: multiplayer character customization
//
//=============================================================================//

#ifndef CHARACTERDIALOG_H
#define CHARACTERDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/PropertyDialog.h>
#include "studio.h"
#include "CharacterFile.h"
#include "CharacterSubModel.h"

class CCharacterPreview;
class CCharacterComboBox;
class CCharacterSubFace;

class CCharacterDialog : public vgui::PropertyDialog
{
	DECLARE_CLASS_SIMPLE( CCharacterDialog, vgui::PropertyDialog );

public:
	enum
	{
		UPDATE_ALL = 0,
		UPDATE_FACE,
		UPDATE_MODEL,
	};

	CCharacterDialog( vgui::Panel *parent );
	~CCharacterDialog();

	virtual void PerformLayout();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void OnCancel();

	void UpdateSubTabs( int nUpdate = UPDATE_ALL );
	void OnPresetNameChanged();

	CCharacterPreview *GetModelPreview();
	CCharacterFile *GetCharacterFile();
	CCharacter GetActiveCharacter();
	CCharacterModel GetActiveModel();
	CStudioHdr *GetStudioHdr();

	void SaveCharacters();
	void NewCharacter( bool bActivate );
	void OnNewCharacter();
	void OnDeleteCharacter();
	void ClearPresets();
	int GetRowForItemID( int itemID );

private:
	void CreateModelPreview();
	void CreateSubTabs();
	void LoadPresets();
	void CreateButtons();

	CCharacterPreview *m_pModelPreview;
	CStudioHdr m_StudioHdr;
	CCharacterComboBox *m_pPresetList;
	vgui::Button *m_pNewPresetButton;
	vgui::Button *m_pDeletePresetButton;
	CCharacterFile *m_pCharacterFile;
	CCharacterSubModel *m_pSubModel;
	CCharacterSubFace *m_pSubFace;
	int m_nUnknown;
};

#endif // CHARACTERDIALOG_H

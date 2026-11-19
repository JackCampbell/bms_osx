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

class CCharacterPreview;
class CCharacterComboBox;
class CCharacterFile;
class CCharacterSubTab;

class CCharacterDialog : public vgui::PropertyDialog
{
	DECLARE_CLASS_SIMPLE( CCharacterDialog, vgui::PropertyDialog );

public:
	CCharacterDialog( vgui::Panel *parent );

private:
	CCharacterPreview *m_pModelPreview;		// +0x240
	CStudioHdr m_StudioHdr;					// +0x244
	CCharacterComboBox *m_pPresetList;		// +0x2d4
	vgui::Button *m_pNewPresetButton;
	vgui::Button *m_pDeletePresetButton;
	CCharacterFile *m_pCharacterFile;		// +0x2e0
	CCharacterSubTab *m_pSubModel;
	CCharacterSubTab *m_pSubFace;
	int m_nUnknown;							// +0x2ec
};

#endif // CHARACTERDIALOG_H

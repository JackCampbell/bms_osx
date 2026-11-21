//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: base class of the character dialog's property pages
//
//=============================================================================//

#ifndef CHARACTERSUBTAB_H
#define CHARACTERSUBTAB_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/PropertyPage.h>
#include "CharacterFile.h"

class CCharacterDialog;
class CCharacterPreview;
struct studiohdr_t;

class CCharacterSubTab : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( CCharacterSubTab, vgui::PropertyPage );

public:
	CCharacterSubTab( vgui::Panel *parent, const char *panelName = NULL ) : BaseClass( parent, panelName ) {}

	virtual bool HasUserConfigSettings() { return true; }

	// Re-reads the controls from the active character
	virtual void UpdateFromCharacter() = 0;

	CCharacterDialog *GetCharacterDialog();
	CCharacterPreview *GetModelPreview();
	CCharacter GetActiveCharacter();
	studiohdr_t *GetStudioHdr();
};

#endif // CHARACTERSUBTAB_H

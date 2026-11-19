//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: character dialog page for the items
//
//=============================================================================//

#ifndef CHARACTERSUBITEMS_H
#define CHARACTERSUBITEMS_H
#ifdef _WIN32
#pragma once
#endif

#include "CharacterSubTab.h"

class CCharacterSubItems : public CCharacterSubTab
{
	DECLARE_CLASS_SIMPLE( CCharacterSubItems, CCharacterSubTab );

public:
	CCharacterSubItems( vgui::Panel *parent );
	~CCharacterSubItems();

	virtual void UpdateFromCharacter();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void OnPageShow();
	virtual void OnApplyChanges();
};

#endif // CHARACTERSUBITEMS_H

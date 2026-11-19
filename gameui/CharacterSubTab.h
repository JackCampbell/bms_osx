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

class CCharacterSubTab : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( CCharacterSubTab, vgui::PropertyPage );

public:
	CCharacterSubTab( vgui::Panel *parent ) : BaseClass( parent, NULL ) {}

	// Re-reads the controls from the active character
	virtual void UpdateFromCharacter() = 0;
};

#endif // CHARACTERSUBTAB_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: character dialog page for the face flex sliders
//
//=============================================================================//

#ifndef CHARACTERSUBFACE_H
#define CHARACTERSUBFACE_H
#ifdef _WIN32
#pragma once
#endif

#include "CharacterSubTab.h"
#include "tier1/utlmap.h"

class CCharacterSubFace : public CCharacterSubTab
{
	DECLARE_CLASS_SIMPLE( CCharacterSubFace, CCharacterSubTab );

public:
	CCharacterSubFace( vgui::Panel *parent );

	virtual void UpdateFromCharacter();

	MESSAGE_FUNC_PTR( OnSliderMoved, "SliderMoved", panel );

private:
	int m_nUnknown;
	CUtlMap< vgui::Panel *, int, unsigned short > m_Sliders;
};

#endif // CHARACTERSUBFACE_H

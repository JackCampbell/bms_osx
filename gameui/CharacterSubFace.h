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
#include "tier1/utlstring.h"

namespace vgui
{
	class PanelListPanel;
}

class CCharacterSubFace : public CCharacterSubTab
{
	DECLARE_CLASS_SIMPLE( CCharacterSubFace, CCharacterSubTab );

public:
	CCharacterSubFace( vgui::Panel *parent );
	virtual ~CCharacterSubFace() {}

	virtual void UpdateFromCharacter();
	virtual void OnPageShow();
	virtual void OnApplyChanges();
	virtual void OnCommand( const char *command );
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	MESSAGE_FUNC_PARAMS( OnSliderMoved, "SliderMoved", data );

private:
	void SetFlexValue( LocalFlexController_t nIndex, float flValue );
	void UpdateSliders();
	void CreateSliders();

	vgui::PanelListPanel *m_pFlexList;
	CUtlMap< CUtlString, LocalFlexController_t, unsigned short > m_Sliders;
};

#endif // CHARACTERSUBFACE_H

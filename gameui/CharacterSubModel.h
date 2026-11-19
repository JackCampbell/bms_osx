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

	KeyValues *m_pKv;
	KeyValues *m_pPreview;
};

class CCharacterSkin
{
public:
	CCharacterSkin( KeyValues *pKv ) : m_pKv( pKv ) {}

	KeyValues *m_pKv;
};

class CCharacterSubModel : public CCharacterSubTab
{
	DECLARE_CLASS_SIMPLE( CCharacterSubModel, CCharacterSubTab );

public:
	CCharacterSubModel( vgui::Panel *parent );

	virtual void UpdateFromCharacter();

	CCharacterModel GetActiveModel();
	CCharacterSkin GetActiveSkin();

private:
	vgui::ComboBox *m_pModelList;
	vgui::ComboBox *m_pSkinList;
	CCharacterColorPickerButton *m_pColorPickers[3];
};

#endif // CHARACTERSUBMODEL_H

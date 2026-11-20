//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef LISTVIEWITEM_H
#define LISTVIEWITEM_H

#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Label.h>

namespace vgui
{
class ListViewPanel;

class ListViewItem : public Label
{
	DECLARE_CLASS_SIMPLE( ListViewItem, Label );

public:
	ListViewItem(Panel *parent);
	~ListViewItem();
	virtual void SetData(const KeyValues *data);
	virtual void OnMousePressed( MouseCode code);
	virtual void OnMouseDoublePressed( MouseCode code);
	virtual KeyValues *GetData();
	virtual void SetSelected(bool bSelected);
	virtual void PerformLayout();
	virtual void PaintBackground();
	virtual void ApplySchemeSettings(IScheme *pScheme);
	virtual void UpdateImage();

private:

	Color m_FgColor1;
	Color m_FgColor2;
	Color m_BgColor;
	Color m_ArmedFgColor2;
	Color m_ArmedBgColor;
	Color m_SelectionBG2Color;

	//IBorder			  *_keyFocusBorder;		// maybe in the future when I'm the 'active' but not selected item, I'll have a border

	KeyValues 			*m_pData;
	ListViewPanel		*m_pListViewPanel;
	bool				m_bSelected;
};
}

#endif // LISTVIEWITEM_H

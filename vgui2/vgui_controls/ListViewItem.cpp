//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include <assert.h>
#include <ctype.h>

#include <vgui/MouseCode.h>
#include <vgui/KeyCode.h>
#include <KeyValues.h>
#include <vgui/ISurface.h>
#include <vgui/IVGui.h>
#include <vgui/IInput.h>
#include <vgui/IPanel.h>
#include <vgui/ILocalize.h>

#include <vgui_controls/Controls.h>
#include <vgui_controls/ScrollBar.h>
#include <vgui_controls/ImageList.h>
#include <vgui_controls/ImagePanel.h>
#include <vgui_controls/Label.h>
#include <vgui_controls/TextImage.h>
#include <vgui_controls/ListViewPanel.h>
#include "ListViewItem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

using namespace vgui;
	
ListViewItem::ListViewItem(Panel *parent) : Label(parent, NULL, "")
{
	m_pListViewPanel = (ListViewPanel*) parent;
	m_pData = NULL;
	m_bSelected = false;
	SetPaintBackgroundEnabled(true);
}

ListViewItem::~ListViewItem()
{
	if (m_pData)
	{
		m_pData->deleteThis();
		m_pData = NULL;
	}
}

void ListViewItem::SetData(const KeyValues *data)
{
	if (m_pData)
	{
		m_pData->deleteThis();
	}
	m_pData = data->MakeCopy();
}

void ListViewItem::OnMousePressed( MouseCode code)
{
	m_pListViewPanel->OnItemMousePressed(this, code);
}

void ListViewItem::OnMouseDoublePressed( MouseCode code)
{
	// double press should only select the item
	m_pListViewPanel->OnItemMouseDoublePressed(this, code);
}

KeyValues *ListViewItem::GetData()
{ 
	return m_pData;
}

void ListViewItem::SetSelected(bool bSelected)
{
	if (bSelected == m_bSelected)
		return;

	m_bSelected = bSelected;
	if (bSelected)
	{
		RequestFocus();
	}

	UpdateImage();
	InvalidateLayout();
	Repaint();
}

void ListViewItem::PerformLayout()
{
	TextImage *textImage = GetTextImage();
	if (m_bSelected)
	{
		VPANEL focus = input()->GetFocus();
		// if one of the children of the SectionedListPanel has focus, then 'we have focus' if we're selected
		if (HasFocus() || (focus && ipanel()->HasParent(focus, GetVParent())))
		{
			textImage->SetColor(m_ArmedFgColor2);
		}
		else
		{
			textImage->SetColor(m_FgColor2);
		}
	}
	else
	{
		textImage->SetColor(GetFgColor());					
	}
	BaseClass::PerformLayout();
	Repaint();
}

void ListViewItem::PaintBackground()
{
	int wide, tall;
	GetSize(wide, tall);

	if ( m_bSelected )
	{
            VPANEL focus = input()->GetFocus();
            // if one of the children of the SectionedListPanel has focus, then 'we have focus' if we're selected
            if (HasFocus() || (focus && ipanel()->HasParent(focus, GetVParent())))
            {
		    surface()->DrawSetColor(m_ArmedBgColor);
            }
            else
            {
		    surface()->DrawSetColor(m_SelectionBG2Color);
            }
	}
	else
	{
		surface()->DrawSetColor(GetBgColor());
	}
	surface()->DrawFilledRect(0, 0, wide, tall);
}

void ListViewItem::ApplySchemeSettings(IScheme *pScheme)
{
	BaseClass::ApplySchemeSettings(pScheme);

	m_ArmedFgColor2 = GetSchemeColor("ListPanel.SelectedTextColor", pScheme);
	m_ArmedBgColor = GetSchemeColor("ListPanel.SelectedBgColor", pScheme);

	m_FgColor1 = GetSchemeColor("ListPanel.TextColor", pScheme);
	m_FgColor2 = GetSchemeColor("ListPanel.SelectedTextColor", pScheme);

	m_BgColor = GetSchemeColor("ListPanel.BgColor", GetBgColor(), pScheme);
	m_BgColor = GetSchemeColor("ListPanel.TextBgColor", m_BgColor, pScheme);
	m_SelectionBG2Color = GetSchemeColor("ListPanel.SelectedOutOfFocusBgColor", pScheme);
	SetBgColor(m_BgColor);
	SetFgColor(m_FgColor1);

	UpdateImage();
}

void ListViewItem::UpdateImage()
{
	if ( m_pListViewPanel->m_pImageList )
	{
		int imageIndex = 0;
		if ( m_bSelected )
		{
			imageIndex = m_pData->GetInt("imageSelected", 0);
		}
		if ( imageIndex == 0 )
		{
			imageIndex = m_pData->GetInt("image", 0);
		}
		if ( m_pListViewPanel->m_pImageList->IsValidIndex(imageIndex) )
		{
			SetImageAtIndex(0, m_pListViewPanel->m_pImageList->GetImage(imageIndex), 0);
		}
		else
		{
			// use the default 
			SetImageAtIndex(0, m_pListViewPanel->m_pImageList->GetImage(1), 0);
		}
		SizeToContents();
		InvalidateLayout();
	}
}

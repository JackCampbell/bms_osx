//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base of the GameUI2 dialogs (confirmation, options) and their factories
//
//===========================================================================//

#ifndef GAMEUIBASEPANEL_H
#define GAMEUIBASEPANEL_H
#pragma once

#include "vgui_controls/Frame.h"
#include "vgui_controls/PHandle.h"
#include "tier1/utlvector.h"

class KeyValues;
class CGameUIBasePanel;

namespace vgui
{
class Label;
};

enum EGameUIPanel
{
	GAMEUI_PANEL_MAINMENU = 0,
	GAMEUI_PANEL_CONFIRMATION,
	GAMEUI_PANEL_OPTIONS,

	GAMEUI_PANEL_COUNT,
};

enum EGameUILayer
{
	GAMEUI_LAYER_DIALOG = 0,
	GAMEUI_LAYER_POPUP,

	GAMEUI_LAYER_COUNT,
};

inline const char *GameUIPanelName( int ePanel )
{
	switch ( ePanel )
	{
	case GAMEUI_PANEL_MAINMENU:		return "MainMenu";
	case GAMEUI_PANEL_CONFIRMATION:	return "Confirmation";
	case GAMEUI_PANEL_OPTIONS:		return "Options";
	}
	return "INVALID";
}

class IBasePanelFactory
{
public:
	virtual ~IBasePanelFactory() {}
	virtual CGameUIBasePanel *Create( vgui::Panel *pParent, const char *pszName ) = 0;

	int m_ePanel;
	int m_eLayer;
};

class CBasePanelFactoryDictionary
{
public:
	CBasePanelFactoryDictionary();
	~CBasePanelFactoryDictionary();

	IBasePanelFactory *Get( int ePanel );
	void Set( IBasePanelFactory *pFactory, int ePanel );
	CGameUIBasePanel *Create( int ePanel, vgui::Panel *pParent, const char *pszName );

private:
	IBasePanelFactory *m_pFactories[GAMEUI_PANEL_COUNT + 1];
};

inline CBasePanelFactoryDictionary &BasePanelFactories()
{
	static CBasePanelFactoryDictionary s_Factories;
	return s_Factories;
}

class CGameUIBasePanel : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CGameUIBasePanel, vgui::Frame );

public:
	CGameUIBasePanel( vgui::Panel *pParent, const char *pszName );
	virtual ~CGameUIBasePanel();

	virtual void SetTitle( const char *title, bool surfaceTitle );
	virtual void SetTitle( const wchar_t *title, bool surfaceTitle );
	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void LoadControlSettings( const char *dialogResourceName, const char *pathID = NULL, KeyValues *pPreloadedKeyValues = NULL, KeyValues *pConditions = NULL );
	virtual void PaintBackground();
	virtual void OnSetFocus();
	virtual void OnMousePressed( vgui::MouseCode code );
	virtual vgui::Panel *NavigateBack();
	virtual void OnClose();

	virtual void SetData( KeyValues *pData );
	virtual void OnActivated();
	virtual void RunFrame();

	MESSAGE_FUNC( Close, "Close" );
	MESSAGE_FUNC_CHARPTR( OnNavigateTo, "OnNavigateTo", panelName );
	MESSAGE_FUNC( OnMovedPopupToFront, "OnMovedPopupToFront" );

	virtual void OnLayoutReloaded();

	CGameUIBasePanel *SetParentPanel( CGameUIBasePanel *pParent );
	void FocusDefault();
	void ReloadLayout();

	int GetPanelType() const { return m_ePanel; }
	int GetLayer() const { return m_eLayer; }
	bool ShouldBlurBackground() const { return m_bModal; }

protected:
	void PushModal();
	void PopModal();

private:
	template < class T > friend class SBasePanelFactory;

	CUtlVector< vgui::HPanel > m_PreviousModals;
	char m_szResourceFile[MAX_PATH];
	int m_ePanel;
	int m_eLayer;
	vgui::Panel *m_pDefaultFocus;
	vgui::DHANDLE< CGameUIBasePanel > m_hParentPanel;
	bool m_bHasParentPanel;
	bool m_bLayoutLoaded;
	bool m_bMoveToFront;
	bool m_bFullscreen;
	bool m_bPendingModal;

protected:
	bool m_bModal;

private:
	int m_nTitleInsetX;
	int m_nTitleInsetY;
	vgui::HFont m_hTitleFont;
	vgui::Label *m_pTitleLabel;
	Color m_TitleFgColor;
	Color m_TitleBgColor;
	Color m_ContentTopColor;
	Color m_ContentBottomColor;
	Color m_ContentBorderColor;
};

template < class T >
class SBasePanelFactory : public IBasePanelFactory
{
public:
	SBasePanelFactory( int ePanel, int eLayer )
	{
		m_ePanel = ePanel;
		m_eLayer = eLayer;
		BasePanelFactories().Set( this, ePanel );
	}

	virtual CGameUIBasePanel *Create( vgui::Panel *pParent, const char *pszName )
	{
		T *pPanel = new T( pParent, pszName );
		pPanel->m_ePanel = m_ePanel;
		pPanel->m_eLayer = m_eLayer;
		return pPanel;
	}
};

#define DECLARE_GAMEUI_PANEL( className, ePanel, eLayer ) \
	static SBasePanelFactory< className > g_##className##Factory( ePanel, eLayer );

#endif // GAMEUIBASEPANEL_H

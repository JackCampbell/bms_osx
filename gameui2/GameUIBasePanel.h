//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base of the GameUI2 dialogs (confirmation, options) and their factories
//
//===========================================================================//

#ifndef GAMEUIBASEPANEL_H
#define GAMEUIBASEPANEL_H
#pragma once

#include "vgui_controls/Frame.h"

class KeyValues;
class CGameUIBasePanel;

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
	virtual void Close();

	virtual void SetData( KeyValues *pData );
	virtual void OnActivated();
	virtual void RunFrame();
	virtual void OnHideConsole();
	virtual void OnDataApplied();

	void SetParentPanel( CGameUIBasePanel *pParent );
	void ReloadLayout();

	int GetPanelType() const { return m_ePanel; }
	int GetLayer() const { return m_eLayer; }
	bool ShouldBlurBackground() const { return m_bBlurBackground; }

	char m_Unknown0[0x340 - 0x223];
	int m_ePanel;
	int m_eLayer;
	char m_Unknown1[0x355 - 0x348];
	bool m_bBlurBackground;
};

#endif // GAMEUIBASEPANEL_H

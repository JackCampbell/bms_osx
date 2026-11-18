//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 menu button; colours, font and text placement come from the scheme
//			("HybridButton.<style>.*") and presses are dispatched to HybridButtonListeners
//
//===========================================================================//

#ifndef HYBRIDBUTTON_H
#define HYBRIDBUTTON_H
#pragma once

#include "vgui_controls/Button.h"
#include "EventDispatcher.h"

class HybridButton : public vgui::Button
{
	DECLARE_CLASS_SIMPLE( HybridButton, vgui::Button );

public:
	enum EButtonState
	{
		STATE_ENABLED = 0,
		STATE_DISABLED,
		STATE_FOCUS,
		STATE_FOCUS_DISABLED,

		STATE_COUNT,
	};

	HybridButton( vgui::Panel *pParent, const char *pszName, const char *pszText, vgui::Panel *pActionSignalTarget = NULL, const char *pszCommand = NULL );
	HybridButton( vgui::Panel *pParent, const char *pszName, const wchar_t *pszText, vgui::Panel *pActionSignalTarget = NULL, const char *pszCommand = NULL );
	virtual ~HybridButton();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void NavigateTo();
	virtual void NavigateFrom();
	virtual void OnCursorEntered();
	virtual void OnCursorExited();
	virtual void OnMousePressed( vgui::MouseCode code );
	virtual void Paint();
	virtual void OnHotkey();

	virtual void AddHandler( IEventHandler< HybridButtonListener > *pHandler );
	virtual void RemoveHandler( IEventHandler< HybridButtonListener > *pHandler );

	void SetStyle( const char *pszStyle );
	int GetState();

private:
	void LoadStyle( const char *pszStyle );
	void GetTextPos( int wide, int tall, int textWide, int textTall, int &x, int &y );

	char m_szStyle[MAX_PATH];
	int m_nTextOffsetX;
	int m_nTextOffsetY;
	vgui::HFont m_hTextFont;
	int m_eTextAlignment;
	Color m_TextColor[STATE_COUNT];
	Color m_BgColor[STATE_COUNT];
	IEventDispatcher< HybridButtonListener > m_Listeners;
};

#endif // HYBRIDBUTTON_H

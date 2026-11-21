//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's menu button (from Portal 2's BaseModHybridButton)
//
//=============================================================================//

#ifndef HYBRIDBUTTON_H
#define HYBRIDBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Button.h"
#include "utlstring.h"

class HybridButton : public vgui::Button
{
public:
	DECLARE_CLASS_SIMPLE( HybridButton, vgui::Button );

	enum State
	{
		Enabled = 0,
		Disabled,
		Focus,
		FocusDisabled,
		Open,			//when a hybrid button has spawned a flyout menu
		NUMSTATES		//must always be last!
	};

	enum ButtonStyle_t
	{
		BUTTON_SIMPLE = 0,
		BUTTON_MAINMENU,
		BUTTON_TAB,
		BUTTON_DROPDOWN,
	};

	HybridButton( Panel *parent, const char *panelName, const char *text, Panel *pActionSignalTarget = NULL, const char *pCmd = NULL );
	HybridButton( Panel *parent, const char *panelName, const wchar_t *text, Panel *pActionSignalTarget = NULL, const char *pCmd = NULL );
	virtual ~HybridButton();

	State			GetCurrentState();
	int				GetOriginalTall() { return m_originalTall; }
	ButtonStyle_t	GetStyle() { return m_nStyle; }

	virtual void	SetOpen();
	virtual void	SetClosed();

	void			EnableDropdownSelection( bool bEnable ) { m_bDropdownSelection = bEnable; }
	void			SetDropdownSelection( const char *pText ) { m_DropdownSelection = pText; }

	virtual void	NavigateTo();
	virtual void	NavigateFrom();

	virtual void	ApplySettings( KeyValues *inResourceData );

protected:
	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void	OnMousePressed( vgui::MouseCode code );
	virtual void	OnKeyCodePressed( vgui::KeyCode code );
	virtual void	OnKeyCodeReleased( vgui::KeyCode keycode );
	virtual void	Paint();
	virtual void	OnCursorEntered();
	virtual void	FireActionSignal( void );

	MESSAGE_FUNC( OnSiblingHybridButtonOpened, "OnSiblingHybridButtonOpened" );

private:
	bool			m_isNavigateTo; //to help cure flashing
	bool			m_isOpen;
	int				m_originalTall;
	ButtonStyle_t	m_nStyle;
	vgui::HFont		m_hTextFont;
	vgui::HFont		m_hTextBlurFont;
	bool			m_bDropdownSelection;
	CUtlString		m_DropdownSelection;

	struct StateSettings_t
	{
		Color	m_BgColor;
		Color	m_TextColor;
		int		m_nTextInsetX;
		int		m_nTextInsetY;
		vgui::Label::Alignment	m_nTextAlignment;
	};
	StateSettings_t	m_States[NUMSTATES];
};

#endif // HYBRIDBUTTON_H

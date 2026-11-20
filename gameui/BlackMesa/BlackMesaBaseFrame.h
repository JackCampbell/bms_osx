//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's base class for the BaseModUI-style menus (from Portal 2's CBaseModFrame)
//
//=============================================================================//

#ifndef BLACKMESABASEFRAME_H
#define BLACKMESABASEFRAME_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
#include "vgui_controls/Label.h"
#include "utlvector.h"
#include "BlackMesaBasePanel.h"

class IBaseModFrameListener
{
public:
	IBaseModFrameListener() { CBlackMesaBasePanel::AddFrameListener( this ); }
	virtual ~IBaseModFrameListener() { CBlackMesaBasePanel::RemoveFrameListener( this ); }
	virtual void RunFrame() = 0;
};

inline void CBlackMesaBasePanel::RunFrameOnListeners()
{
	for ( int i = 0; i < m_FrameListeners.Count(); i++ )
	{
		m_FrameListeners[i]->RunFrame();
	}
}

class CBlackMesaBaseFrame : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CBlackMesaBaseFrame, vgui::Frame );

public:
	CBlackMesaBaseFrame( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority );
	virtual ~CBlackMesaBaseFrame();

	virtual void SetTitle( const char *title, bool surfaceTitle );
	virtual void SetTitle( const wchar_t *title, bool surfaceTitle );

	virtual void ReloadSettings();
	virtual void LoadLayout();
	virtual void SetDataSettings( KeyValues *pSettings );

	virtual void OnKeyCodePressed( vgui::KeyCode code );
	virtual void OnKeyCodeTyped( vgui::KeyCode code );
	virtual void OnMousePressed( vgui::MouseCode code );
	virtual void OnOpen();
	virtual void OnClose();
	virtual void Activate();
	virtual void OnCommand( const char *command );

	virtual vgui::Panel *NavigateBack();
	CBlackMesaBaseFrame *SetNavBack( CBlackMesaBaseFrame *navBack );
	CBlackMesaBaseFrame *GetNavBack() { return m_NavBack.Get(); }
	bool CanNavBack() { return m_bCanNavBack; }

	virtual void LoadControlSettings( const char *dialogResourceName, const char *pathID = NULL, KeyValues *pPreloadedKeyValues = NULL, KeyValues *pConditions = NULL );

	MESSAGE_FUNC_CHARPTR( OnNavigateTo, "OnNavigateTo", panelName );

	void PushModalInputFocus();
	void PopModalInputFocus();

	virtual KeyValues *GetResourceLoadConditions() { return m_pResourceLoadConditions; }

	WINDOW_TYPE GetWindowType() { return m_WindowType; }
	WINDOW_PRIORITY GetWindowPriority() { return m_WindowPriority; }

	void RestoreFocusToActiveControl();

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void ApplySettings( KeyValues *inResourceData );

	friend class CBlackMesaBasePanel;

	WINDOW_TYPE m_WindowType;
	WINDOW_PRIORITY m_WindowPriority;
	bool m_CanBeActiveWindowType;
	bool m_bCanNavBack;
	bool m_bUnknown22e;
	bool m_bLayoutLoaded;
	bool m_bIsFullScreen;
	bool m_bDelayPushModalInputFocus;
	bool m_bModalInputFocus;
	char m_ResourceName[64];
	KeyValues *m_pResourceLoadConditions;

	int m_nBorderSize;
	Color m_FrameColor;
	Color m_FrameInnerColor;
	Color m_FrameBorderColor;
	int m_nTitleInsetX;
	int m_nTitleInsetY;
	Color m_TitleColor;
	vgui::HFont m_hTitleFont;

	vgui::Label *m_LblTitle;
	vgui::Panel *m_ActiveControl;
	vgui::DHANDLE< CBlackMesaBaseFrame > m_NavBack;
	CUtlVector< vgui::HPanel > m_vecModalInputFocusStack;
};

#endif // BLACKMESABASEFRAME_H

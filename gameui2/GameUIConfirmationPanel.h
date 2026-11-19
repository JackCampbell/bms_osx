//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 yes/no dialog; the caller passes text and an IEventHandler<IConfirmationCallback>
//			in the KeyValues given to SetData
//
//===========================================================================//

#ifndef GAMEUICONFIRMATIONPANEL_H
#define GAMEUICONFIRMATIONPANEL_H
#pragma once

#include "GameUIBasePanel.h"
#include "EventDispatcher.h"

class HybridButton;

class CGameUIConfirmationPanel : public CGameUIBasePanel
{
	DECLARE_CLASS_SIMPLE( CGameUIConfirmationPanel, CGameUIBasePanel );

public:
	CGameUIConfirmationPanel( vgui::Panel *pParent, const char *pszName );
	virtual ~CGameUIConfirmationPanel();

	virtual void OnCommand( const char *command );
	virtual void OnKeyCodePressed( vgui::KeyCode code );
	virtual void OnKeyCodeTyped( vgui::KeyCode code );

	virtual void SetData( KeyValues *pData );
	virtual void OnActivated();
	virtual void OnLayoutReloaded();

private:
	vgui::Label *m_pMessage;
	HybridButton *m_pOkButton;
	HybridButton *m_pCancelButton;
	KeyValues *m_pData;
	IEventDispatcher< IConfirmationCallback > m_Callbacks;
};

#endif // GAMEUICONFIRMATIONPANEL_H

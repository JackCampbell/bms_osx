//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Root of Black Mesa's GameUI2 panels (main menu, dialogs, blur background)
//
//===========================================================================//

#ifndef GAMEUIROOTPANEL_H
#define GAMEUIROOTPANEL_H
#pragma once

#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/PHandle.h"
#include "TextureHandler.h"

class KeyValues;
class CGameUIMainMenu;
class CGameUIBasePanel;
class CBlurPanel;

class CGameUIRootPanel : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CGameUIRootPanel, vgui::EditablePanel );

public:
	CGameUIRootPanel();
	virtual ~CGameUIRootPanel();

	static CGameUIRootPanel *Create();
	static CGameUIRootPanel *Get();
	static vgui::VPANEL GetRootVPanel();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void PaintBackground();
	virtual void PostChildPaint();

	void OnGameUIActivated();
	void OnGameUIHidden();
	void OnLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog );
	void OnLevelLoadingFinished( bool bError, const char *failureReason, const char *extendedReason );
	void RunFrame( float flFrameTime );

	void ShowOverlay( const char *pszTexture, float flDelay, float flFadeTime, float flWideScale, float flTallScale );
	void HideOverlay();
	void UpdateOverlay();
	void ReloadLayout();

	void ActivatePanel( CGameUIBasePanel *pPanel );
	void ShowPanel( int ePanel, KeyValues *pData, CGameUIBasePanel *pParent, bool bHideParent );
	void ShowConfirmation( KeyValues *pData, CGameUIBasePanel *pParent );
	void ClosePanels( int nKeepLayers );
	void OnPanelClosed( CGameUIBasePanel *pPanel );

	CGameUIBasePanel *GetTopPanel( int nSkipLayers = 0 );
	CGameUIBasePanel *GetPanelInLayer( int eLayer );
	CGameUIBasePanel *GetPanel( int ePanel );

	MESSAGE_FUNC_CHARPTR( OnNavigateTo, "OnNavigateTo", panelName );

private:
	CGameUIMainMenu *m_pMainMenu;
	CBlurPanel *m_pBlurPanel;
	CTextureHandler m_Background;
	CTextureHandler m_Logo;
	CTextureHandler m_Overlay;
	int m_nActivateDelayFrames;
	bool m_bClosingPanels;
	vgui::DHANDLE<CGameUIBasePanel> m_hLayers[2];
	vgui::DHANDLE<CGameUIBasePanel> m_hPanels[3];
};

#endif // GAMEUIROOTPANEL_H

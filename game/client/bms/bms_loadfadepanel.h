//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa map loading panel, base of the deathmatch and team menus
//
//=============================================================================//

#ifndef BMS_LOADFADEPANEL_H
#define BMS_LOADFADEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "game/client/iviewport.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/ProgressBar.h"

class KeyValues;

class CBlackMesaLoadFadePanel : public vgui::Frame, public IViewPortPanel
{
	DECLARE_CLASS_SIMPLE( CBlackMesaLoadFadePanel, vgui::Frame );

public:
	CBlackMesaLoadFadePanel( vgui::Panel *pParent, const char *pName, const char *pResFile );

	virtual void SetData( KeyValues *data ) {}
	virtual void Reset() {}
	virtual void Update();
	virtual bool NeedsUpdate( void ) { return false; }
	virtual bool HasInputElements( void ) { return true; }
	virtual void ShowPanel( bool bShow )
	{
		if ( BaseClass::IsVisible() == bShow )
			return;

		if ( bShow )
		{
			Update();
			SetMouseInputEnabled( true );
		}
		else
		{
			SetVisible( false );
			SetMouseInputEnabled( false );
		}
	}

	vgui::VPANEL GetVPanel( void ) { return BaseClass::GetVPanel(); }
	virtual bool IsVisible() { return BaseClass::IsVisible(); }
	virtual void SetParent( vgui::VPANEL parent ) { BaseClass::SetParent( parent ); }

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme ) { BaseClass::ApplySchemeSettings( pScheme ); }
	virtual void OnThink() { BaseClass::OnThink(); }
	virtual void PerformLayout() { BaseClass::PerformLayout(); }

	void LoadMapInfo( const char *pszMapName );
	const char *GetRandomKeyName( KeyValues *pKV );

	vgui::Panel			*m_pHeaderPanel;
	vgui::Panel			*m_pFooterPanel;
	vgui::ImagePanel	*m_pLogo;
	vgui::ImagePanel	*m_pMapImage;
	vgui::Label			*m_pMapNameLabel;
	vgui::Label			*m_pPlayerCountLabel;
	vgui::Label			*m_pMapDescriptionLabel;
	vgui::Label			*m_pTipHeaderLabel;
	vgui::Label			*m_pTipDescriptionLabel;
	vgui::ProgressBar	*m_pProgress;
	vgui::Label			*m_pInfoLabel;
	vgui::Button		*m_pCancelButton;
	vgui::Label			*m_pGametypeLabel;

	CPanelAnimationVar( int, m_iAdditionalIndentX, "AdditionalIndentX", "0" );
	CPanelAnimationVar( int, m_iAdditionalIndentY, "AdditionalIndentY", "0" );

	float				m_flStartTime;
	bool				m_bFirstUpdate;
	bool				m_bHasMapInfo;
};

#endif // BMS_LOADFADEPANEL_H

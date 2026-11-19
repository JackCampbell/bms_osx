//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: player model preview drawn over BlackMesaUI's multiplayer menus (init_0276)
//
//=============================================================================//

#ifndef BMS_PROXYUI_CHARACTERPREVIEW_H
#define BMS_PROXYUI_CHARACTERPREVIEW_H
#ifdef _WIN32
#pragma once
#endif

#include "matsys_controls/mdlpanel.h"

// The models list it reads is cached in a KeyValues that ui_reload releases
void ProxyUI_ReleaseCharacterPreviewData();

class ProxyUICharacterPreview : public CMDLPanel
{
public:
	ProxyUICharacterPreview( vgui::Panel *pParent );

	void Show( const char *pModel, int nSkin, float flYaw, int x, int y, int w, int h );
	void Hide();
	void SetOpacity( float flOpacity );

private:
	byte	m_Data[0x3c];
};

#endif // BMS_PROXYUI_CHARACTERPREVIEW_H

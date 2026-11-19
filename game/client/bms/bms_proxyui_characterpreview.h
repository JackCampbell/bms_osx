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
#include "materialsystem/imaterialsystem.h"

class KeyValues;

// scripts/playermodel_manifest.txt, cached until ui_reload releases it
KeyValues *ProxyUI_GetCharacterManifest();
void ProxyUI_ReleaseCharacterPreviewData();
KeyValues *ProxyUI_FindCharacter( const char *pName );
int ProxyUI_GetCharacterSkinCount( KeyValues *pCharacter );

class ProxyUICharacterPreview : public CMDLPanel
{
	DECLARE_CLASS_SIMPLE( ProxyUICharacterPreview, CMDLPanel );

public:
	ProxyUICharacterPreview( vgui::Panel *pParent );

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void Paint();

	void Show( const char *pModel, int nSkin, float flYaw, int x, int y, int w, int h );
	void Hide();
	void SetOpacity( float flOpacity );

private:
	virtual void PrePaint3D( IMatRenderContext *pRenderContext );
	virtual void PostPaint3D( IMatRenderContext *pRenderContext );

	void SetupLights( IMatRenderContext *pRenderContext );
	void UpdateCamera();
	int LookupSequence( const char *pActivityName );
	void SetModel( const char *pName, int nSkin );

	CUtlString			m_ModelName;
	int					m_nSkin;
	float				m_flYaw;
	bool				m_bModelChanged;
	float				m_flOpacity;
	CTextureReference	m_EnvCubemap;
	CTextureReference	m_HDREnvCubemap;
	bool				m_bSavedCascadedShadowMapping;
	MaterialFogMode_t	m_nSavedFogMode;
};

#endif // BMS_PROXYUI_CHARACTERPREVIEW_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 options dialog
//
//===========================================================================//

#include "GameUIOptionsPanel.h"
#include "mathlib/vector4d.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

DECLARE_GAMEUI_PANEL( CGameUIOptionsPanel, GAMEUI_PANEL_OPTIONS, GAMEUI_LAYER_DIALOG );

CGameUIOptionsPanel::~CGameUIOptionsPanel()
{
}

CGameUIOptionsPanel::CGameUIOptionsPanel( vgui::Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName )
{
	SetProportional( true );
	SetDeleteSelfOnClose( true );
	SetMoveable( false );
}

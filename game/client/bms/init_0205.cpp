//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa client DLL VGUI root panels (main HUD root and
//			fullscreen overlay root).
//
//=============================================================================//

#include "cbase.h"
#include "vgui_int.h"
#include "ienginevgui.h"
#include <vgui_controls/Panel.h>
#include "vgui/IVGui.h"
#include "utlvector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CPanelEffect;

class C_BlackMesaRootPanel : public vgui::Panel
{
	typedef vgui::Panel BaseClass;
public:
	C_BlackMesaRootPanel( vgui::VPANEL parent ) : BaseClass( NULL, "BlackMesa Root Panel" )
	{
		SetParent( parent );
		SetPaintEnabled( false );
		SetPaintBorderEnabled( false );
		SetPaintBackgroundEnabled( false );
		SetPostChildPaintEnabled( true );
		SetBounds( 0, 0, ScreenWidth(), ScreenHeight() );
		vgui::ivgui()->AddTickSignal( GetVPanel() );
	}

	virtual ~C_BlackMesaRootPanel( void ) {}

private:
	CUtlVector< CPanelEffect * > m_Effects;
};

static C_BlackMesaRootPanel *g_pRootPanel = NULL;
static C_BlackMesaRootPanel *g_pFullscreenRootPanel = NULL;

void VGUI_DestroyClientDLLRootPanel( void )
{
	delete g_pRootPanel;
	g_pRootPanel = NULL;

	delete g_pFullscreenRootPanel;
	g_pFullscreenRootPanel = NULL;
}

vgui::VPANEL VGui_GetClientDLLRootPanel( void )
{
	return g_pRootPanel->GetVPanel();
}

vgui::Panel *VGui_GetFullscreenRootPanel( void )
{
	return g_pFullscreenRootPanel;
}

vgui::VPANEL VGui_GetFullscreenRootVPANEL( void )
{
	return g_pFullscreenRootPanel->GetVPanel();
}

void VGUI_CreateClientDLLRootPanel( void )
{
	g_pRootPanel = new C_BlackMesaRootPanel( enginevgui->GetPanel( PANEL_CLIENTDLL ) );
	g_pFullscreenRootPanel = new C_BlackMesaRootPanel( enginevgui->GetPanel( PANEL_CLIENTDLL ) );
	g_pFullscreenRootPanel->SetZPos( 1 );
}

void VGui_GetPanelList( CUtlVector< vgui::Panel * > &list )
{
	list.AddToTail( g_pRootPanel );
}

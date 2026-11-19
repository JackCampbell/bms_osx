//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Root of Black Mesa's GameUI2 panels (main menu, dialogs, blur background)
//
//===========================================================================//

#include "GameUIRootPanel.h"
#include "GameUIBasePanel.h"
#include "GameUIMainMenu.h"
#include "BlurPanel.h"
#include "GameUI_Interface.h"
#include "EngineInterface.h"

#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/materialsystem_config.h"
#include "steam/steam_api.h"
#include "KeyValues.h"
#include "tier1/smartptr.h"
#include "tier1/convar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CGameUIRootPanel *s_pRootPanel = NULL;

CGameUIRootPanel *CGameUIRootPanel::Get()
{
	return s_pRootPanel;
}

vgui::VPANEL CGameUIRootPanel::GetRootVPanel()
{
	return s_pRootPanel->GetVPanel();
}

CGameUIRootPanel *CGameUIRootPanel::Create()
{
	if ( !s_pRootPanel )
	{
		s_pRootPanel = new CGameUIRootPanel();
	}
	return s_pRootPanel;
}

CGameUIRootPanel::CGameUIRootPanel() : BaseClass( NULL, "GameUIPanel" ), m_bClosingPanels( false )
{
	MakePopup( false, false );
	m_nActivateDelayFrames = 3;

	if ( steamapicontext && steamapicontext->SteamUtils() )
	{
		steamapicontext->SteamUtils()->SetOverlayNotificationPosition( k_EPositionTopRight );
	}

	SetScheme( vgui::scheme()->LoadSchemeFromFileEx( 0, "resource/gameui/gameui_scheme.res", "gameui_scheme" ) );

	char szStartupImage[MAX_PATH];
	engine->GetStartupImage( szStartupImage, sizeof( szStartupImage ) );

	// the startup image is authored for 4:3, 16:10 and 16:9
	const MaterialSystem_Config_t &config = materials->GetCurrentConfigForVideoCard();
	float flAspect = (float)config.m_VideoMode.m_Width / (float)config.m_VideoMode.m_Height;
	float flWideScale = 1.28f;
	float flTallScale = 1.7066667f;
	if ( flAspect == 1.6f )
	{
		flWideScale = 1.0666667f;
	}
	else if ( flAspect > 1.7f && flAspect < 1.8f )
	{
		flWideScale = 1.0666667f;
		flTallScale = 1.8962963f;
	}
	ShowOverlay( szStartupImage, 1.5f, 0.5f, flWideScale, flTallScale );

	m_Logo.m_flDelay = 2.0f;
	m_Logo.m_flTime = 1.0f;
	m_Logo.m_flFadeTime = 1.0f;
	m_Logo.m_flStartAlpha = 0.0f;
	m_Logo.m_flEndAlpha = 1.0f;

	m_pMainMenu = new CGameUIMainMenu( this, "MainMenu" );
	m_pBlurPanel = new CBlurPanel( this, "BlurPanel" );
}

CGameUIRootPanel::~CGameUIRootPanel()
{
	if ( m_pBlurPanel )
	{
		delete m_pBlurPanel;
	}
	if ( m_pMainMenu )
	{
		delete m_pMainMenu;
	}
}

void CGameUIRootPanel::OnNavigateTo( const char *panelName )
{
	vgui::Panel *pChild = FindChildByName( panelName );
	if ( !pChild )
		return;

	CGameUIBasePanel *pPanel = dynamic_cast< CGameUIBasePanel * >( pChild );
	if ( pPanel )
	{
		m_hLayers[pPanel->GetLayer()] = pPanel;
	}
}

void CGameUIRootPanel::PostChildPaint()
{
	int wide, tall;
	GetSize( wide, tall );

	static Color s_White( 255, 255, 255, 255 );
	m_Overlay.Paint( wide, tall, s_White );

	if ( m_Overlay.m_flTime > FLT_EPSILON )
	{
		SetPostChildPaintEnabled( true );
	}
}

void CGameUIRootPanel::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	CGameUIBasePanel *pTop = Get()->GetTopPanel();

	char szBackground[MAX_PATH];
	engine->GetMainMenuBackgroundImage( szBackground, sizeof( szBackground ) );
	m_Background.SetTexture( szBackground );
	m_Logo.SetTexture( "logo/BM_Logo" );

	m_pBlurPanel->SetPostChildPaintEnabled( true );
	m_pBlurPanel->SetPaintBackgroundEnabled( false );
	m_pBlurPanel->Reset();
	m_pBlurPanel->SetBlurred( pTop ? pTop->ShouldBlurBackground() : false );
	m_pBlurPanel->SetBounds( 0, 0, GetWide(), GetTall() );
	m_pBlurPanel->SetZPos( pTop ? pTop->GetZPos() - 1 : 0 );
}

CON_COMMAND( gameui_reload, "Reloads the resource files for the active UI window" )
{
	CGameUIRootPanel::Get()->ReloadLayout();
}

void CGameUIRootPanel::PaintBackground()
{
	if ( GameUI().IsInLevel() || GameUI().IsLoadingLevel() )
	{
		if ( !GameUI().IsInBackgroundLevel() )
			return;
	}

	int wide, tall;
	GetSize( wide, tall );

	static Color s_White( 255, 255, 255, 255 );
	static Color s_Black( 0, 0, 0, 255 );

	if ( GameUI().IsTransitioningToLoad() )
	{
		vgui::surface()->DrawSetColor( s_Black );
		vgui::surface()->DrawFilledRect( 0, 0, wide, tall );
		return;
	}

	if ( GameUI().IsInBackgroundLevel() )
		return;

	m_Background.Paint( wide, tall, s_White );
	m_Logo.Paint( 1024, 128, s_White );
}

void CGameUIRootPanel::OnGameUIActivated()
{
	if ( m_nActivateDelayFrames > 0 )
		return;

	SetVisible( true );
	m_pMainMenu->Activate();
}

void CGameUIRootPanel::OnGameUIHidden()
{
	SetVisible( false );
	m_pMainMenu->Deactivate();
}

void CGameUIRootPanel::RunFrame( float flFrameTime )
{
	if ( m_nActivateDelayFrames > 0 )
	{
		if ( --m_nActivateDelayFrames == 0 )
		{
			OnGameUIActivated();
		}
		return;
	}

	if ( m_pMainMenu->IsVisible() )
	{
		m_pMainMenu->RunFrame( flFrameTime );
	}

	if ( m_pBlurPanel->IsVisible() )
	{
		m_pBlurPanel->Update( flFrameTime );
	}

	for ( int i = 0; i < ARRAYSIZE( m_hLayers ); i++ )
	{
		CGameUIBasePanel *pPanel = m_hLayers[i];
		if ( pPanel )
		{
			pPanel->RunFrame();
		}
	}

	m_Logo.Update( flFrameTime );
	m_Overlay.Update( flFrameTime );
}

void CGameUIRootPanel::OnLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog )
{
	HideOverlay();
	ClosePanels( ( 1 << GAMEUI_LAYER_DIALOG ) | ( 1 << GAMEUI_LAYER_POPUP ) );
	m_pMainMenu->Deactivate();
}

void CGameUIRootPanel::OnLevelLoadingFinished( bool bError, const char *failureReason, const char *extendedReason )
{
	HideOverlay();

	if ( GameUI().IsInBackgroundLevel() )
	{
		GameUI().OnGameUIHidden();
		GameUI().OnGameUIActivated();
	}
}

void CGameUIRootPanel::ShowOverlay( const char *pszTexture, float flDelay, float flFadeTime, float flWideScale, float flTallScale )
{
	m_Overlay.SetTexture( pszTexture );
	m_Overlay.m_flWideScale = flWideScale;
	m_Overlay.m_flTallScale = flTallScale;
	m_Overlay.m_flTime = flFadeTime;
	m_Overlay.m_flFadeTime = flFadeTime;
	m_Overlay.m_flDelay = flDelay;
	m_Overlay.m_flStartAlpha = 1.0f;
	m_Overlay.m_flEndAlpha = 0.0f;
	SetPostChildPaintEnabled( flFadeTime > FLT_EPSILON );
}

void CGameUIRootPanel::HideOverlay()
{
	m_Overlay.m_flDelay = 0.0f;
	m_Overlay.m_flTime = 0.0f;
	SetPostChildPaintEnabled( false );
}

void CGameUIRootPanel::UpdateOverlay()
{
	SetPostChildPaintEnabled( m_Overlay.m_flTime > FLT_EPSILON );
}

void CGameUIRootPanel::ReloadLayout()
{
	if ( m_pMainMenu )
	{
		m_pMainMenu->InvalidateLayout( false, true );
		m_pMainMenu->ReloadLayout();
	}

	for ( int i = 0; i < ARRAYSIZE( m_hLayers ); i++ )
	{
		CGameUIBasePanel *pPanel = m_hLayers[i];
		if ( pPanel )
		{
			pPanel->InvalidateLayout( false, true );
			pPanel->ReloadLayout();
		}
	}
}

void CGameUIRootPanel::ActivatePanel( CGameUIBasePanel *pPanel )
{
	int nLayer = pPanel->GetLayer();
	m_hLayers[nLayer] = pPanel;

	CGameUIBasePanel *pTop = Get()->GetTopPanel();
	if ( pTop && nLayer < pTop->GetLayer() )
		return;

	pPanel->InvalidateLayout();
	pPanel->SetZPos( pTop->GetLayer() * 10 );
	pPanel->OnActivated();
	pPanel->SetVisible( true );
	pPanel->Activate();

	m_pBlurPanel->SetBlurred( pTop->ShouldBlurBackground() );
	m_pBlurPanel->SetZPos( pTop->GetZPos() - 1 );
}

void CGameUIRootPanel::ShowPanel( int ePanel, KeyValues *pData, CGameUIBasePanel *pParent, bool bHideParent )
{
	CGameUIBasePanel *pPanel = GetPanel( ePanel );
	if ( !pPanel )
	{
		pPanel = BasePanelFactories().Create( ePanel, this, GameUIPanelName( ePanel ) );
		pPanel->SetVisible( false );
	}

	m_hPanels[ePanel] = pPanel;
	pPanel->SetData( pData );
	pPanel->AddActionSignalTarget( this );
	pPanel->SetParentPanel( pParent );

	if ( pParent )
	{
		if ( bHideParent )
		{
			pParent->SetVisible( false );
		}
	}

	ActivatePanel( pPanel );

	if ( pData )
	{
		pData->deleteThis();
	}
}

void CGameUIRootPanel::ShowConfirmation( KeyValues *pData, CGameUIBasePanel *pParent )
{
	ShowPanel( GAMEUI_PANEL_CONFIRMATION, pData, pParent, false );
}

void CGameUIRootPanel::ClosePanels( int nKeepLayers )
{
	CAutoPushPop< bool > closing( m_bClosingPanels, true );

	for ( int i = ARRAYSIZE( m_hPanels ) - 1; i >= 0; i-- )
	{
		CGameUIBasePanel *pPanel = m_hPanels[i];
		if ( !pPanel )
			continue;

		int nLayerBit = 1 << pPanel->GetLayer();
		if ( !( nLayerBit & nKeepLayers ) )
		{
			pPanel->Close();
		}
	}
}

void CGameUIRootPanel::OnPanelClosed( CGameUIBasePanel *pPanel )
{
	if ( !pPanel )
		return;

	m_hLayers[pPanel->GetLayer()] = NULL;
	m_hPanels[pPanel->GetPanelType()] = NULL;

	m_pBlurPanel->SetBlurred( false );

	if ( m_bClosingPanels )
		return;

	CGameUIBasePanel *pTop = GetTopPanel();
	if ( pTop )
	{
		ActivatePanel( pTop );
	}
}

CGameUIBasePanel *CGameUIRootPanel::GetTopPanel( int nSkipLayers )
{
	for ( int i = ARRAYSIZE( m_hLayers ) - 1; i >= 0; i-- )
	{
		if ( nSkipLayers & ( 1 << i ) )
			continue;

		CGameUIBasePanel *pPanel = m_hLayers[i];
		if ( pPanel )
			return pPanel;
	}
	return NULL;
}

CGameUIBasePanel *CGameUIRootPanel::GetPanelInLayer( int eLayer )
{
	if ( (unsigned)eLayer >= ARRAYSIZE( m_hLayers ) )
		return NULL;

	return m_hLayers[eLayer];
}

CGameUIBasePanel *CGameUIRootPanel::GetPanel( int ePanel )
{
	if ( (unsigned)ePanel >= ARRAYSIZE( m_hPanels ) )
		return NULL;

	return m_hPanels[ePanel];
}


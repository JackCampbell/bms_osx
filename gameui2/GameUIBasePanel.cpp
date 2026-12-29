//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base of the GameUI2 dialogs (confirmation, options) and their factories
//
//===========================================================================//

#include "GameUIBasePanel.h"
#include "GameUIRootPanel.h"
#include "HybridButton.h"
#include "GameConsole.h"

#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/IVGui.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/BuildGroup.h"
#include "filesystem.h"
#include "KeyValues.h"
#include "mathlib/vector4d.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

inline Color ParseSchemeColor( IScheme *pScheme, const char *pszName, Color defaultColor = Color( 0, 0, 0, 255 ) )
{
	Color color = defaultColor;
	const char *pszColor = pScheme->GetResourceString( pszName );
	if ( pszColor && pszColor[0] )
	{
		int r, g, b, a;
		if ( sscanf( pszColor, "%i %i %i %i", &r, &g, &b, &a ) == 4 )
		{
			color.SetColor( r, g, b, a );
		}
		else
		{
			color = pScheme->GetColor( pszColor, defaultColor );
		}
	}
	return color;
}

inline int ParseSchemeInt( IScheme *pScheme, const char *pszName, int nDefault )
{
	const char *pszValue = pScheme->GetResourceString( pszName );
	if ( pszValue && pszValue[0] )
		return atoi( pszValue );
	return nDefault;
}

CGameUIBasePanel::CGameUIBasePanel( Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName, false, false ),
	m_ePanel( GAMEUI_PANEL_COUNT ),
	m_eLayer( GAMEUI_LAYER_COUNT ),
	m_pDefaultFocus( NULL ),
	m_bHasParentPanel( false ),
	m_bLayoutLoaded( false ),
	m_bMoveToFront( false ),
	m_bFullscreen( false ),
	m_bPendingModal( false ),
	m_bModal( false ),
	m_nTitleInsetX( 0 ),
	m_nTitleInsetY( 0 ),
	m_hTitleFont( 0 ),
	m_pTitleLabel( NULL )
{
	SetConsoleStylePanel( true );
	BaseClass::SetTitle( "", false );

	m_pTitleLabel = new Label( this, "LblTitle", "" );

	V_snprintf( m_szResourceFile, sizeof( m_szResourceFile ), "resource" CORRECT_PATH_SEPARATOR_S "gameui" CORRECT_PATH_SEPARATOR_S "%s.res", pszName );
	SetScheme( "gameui_scheme" );
}

CGameUIBasePanel::~CGameUIBasePanel()
{
	if ( m_pTitleLabel )
	{
		delete m_pTitleLabel;
	}
}

void CGameUIBasePanel::SetTitle( const char *title, bool surfaceTitle )
{
	m_pTitleLabel->SetText( title );

	int wide, tall;
	m_pTitleLabel->GetContentSize( wide, tall );
	m_pTitleLabel->SetSize( wide, tall );
}

void CGameUIBasePanel::SetTitle( const wchar_t *title, bool surfaceTitle )
{
	m_pTitleLabel->SetText( title );

	int wide, tall;
	m_pTitleLabel->GetContentSize( wide, tall );
	m_pTitleLabel->SetSize( wide, tall );
}

void CGameUIBasePanel::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );
}

void CGameUIBasePanel::LoadControlSettings( const char *dialogResourceName, const char *pathID, KeyValues *pPreloadedKeyValues, KeyValues *pConditions )
{
	m_pDefaultFocus = NULL;

	KeyValues *pResourceData = pPreloadedKeyValues;
	if ( !pResourceData )
	{
		pResourceData = new KeyValues( dialogResourceName );
		if ( pResourceData->LoadFromFile( g_pFullFileSystem, dialogResourceName, pathID ) )
		{
			if ( pConditions && pConditions->GetFirstSubKey() )
			{
				GetBuildGroup()->ProcessConditionalKeys( pResourceData, pConditions );
			}
		}
	}

	BaseClass::LoadControlSettings( dialogResourceName, pathID, pResourceData, pConditions );

	if ( pResourceData != pPreloadedKeyValues )
	{
		pResourceData->deleteThis();
	}
}

void CGameUIBasePanel::PaintBackground()
{
	int nPanelWide, nPanelTall;
	GetSize( nPanelWide, nPanelTall );
	int wide = nPanelWide;
	int tall = nPanelTall;

	surface()->DrawSetColor( m_ContentBottomColor );
	surface()->DrawFilledRect( 0, 0, wide, tall );
	surface()->DrawSetColor( m_ContentTopColor );
	surface()->DrawFilledRectFade( 0, 0, wide, tall, 255, 0, false );

	int nBorder = scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 1 );
	surface()->DrawSetColor( m_ContentBorderColor );
	surface()->DrawFilledRectFade( 0, 0, nBorder, tall, 255, 0, false );
	surface()->DrawFilledRectFade( wide - nBorder, 0, wide, tall, 0, 255, false );
	surface()->DrawFilledRectFade( 0, tall - nBorder, wide, tall, 0, 255, true );
	surface()->DrawFilledRectFade( 0, 0, wide, nBorder, 255, 0, true );

	int titleWide, titleTall, titleX, titleY;
	m_pTitleLabel->GetBounds( titleX, titleY, titleWide, titleTall );
	titleTall += scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 2 );
	surface()->DrawSetColor( m_TitleBgColor );
	surface()->DrawFilledRectFade( nBorder, nBorder, wide - nBorder, titleY + titleTall, 255, 0, true );
}

void CGameUIBasePanel::Close()
{
	BaseClass::Close();
}

void CGameUIBasePanel::OnNavigateTo( const char *panelName )
{
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		Panel *pChild = GetChild( i );
		if ( pChild && !Q_strcmp( panelName, pChild->GetName() ) )
		{
			m_pDefaultFocus = pChild;
			break;
		}
	}
}

Panel *CGameUIBasePanel::NavigateBack()
{
	if ( !m_bHasParentPanel )
		return NULL;

	CGameUIBasePanel *pParent = m_hParentPanel.Get();

	SetFadeEffectDisableOverride( true );
	Close();

	if ( !pParent )
	{
		pParent = CGameUIRootPanel::Get()->GetTopPanel();
	}

	if ( pParent )
	{
		CGameUIRootPanel::Get()->ActivatePanel( pParent );
	}

	SetFadeEffectDisableOverride( false );
	return pParent;
}

void CGameUIBasePanel::OnSetFocus()
{
	BaseClass::OnSetFocus();
	GameConsole().Hide();
}

void CGameUIBasePanel::OnMovedPopupToFront()
{
	GameConsole().Hide();
}

void CGameUIBasePanel::RunFrame()
{
	if ( m_bLayoutLoaded && m_bMoveToFront )
	{
		ipanel()->MoveToFront( GetVPanel() );
		m_bMoveToFront = false;
	}
}

void CGameUIBasePanel::OnMousePressed( MouseCode code )
{
	CGameUIBasePanel *pTop = CGameUIRootPanel::Get()->GetTopPanel();
	if ( pTop && pTop->m_ePanel == m_ePanel )
	{
		FocusDefault();
	}
}

CGameUIBasePanel *CGameUIBasePanel::SetParentPanel( CGameUIBasePanel *pParent )
{
	CGameUIBasePanel *pOldParent = m_hParentPanel.Get();
	m_hParentPanel = pParent;
	m_bHasParentPanel = ( pParent != NULL );
	return pOldParent;
}

void CGameUIBasePanel::FocusDefault()
{
	RequestFocus();
	if ( m_pDefaultFocus )
	{
		m_pDefaultFocus->NavigateTo();
	}
}

void CGameUIBasePanel::PopModal()
{
	if ( m_bFullscreen )
		return;

	VPANEL modal = input()->GetAppModalSurface();
	VPANEL self = GetVPanel();
	m_PreviousModals.FindAndRemove( ivgui()->PanelToHandle( GetVPanel() ) );
	if ( modal == self )
	{
		while ( m_PreviousModals.Count() > 0 )
		{
			HPanel hPanel = m_PreviousModals[0];
			m_PreviousModals.Remove( 0 );

			VPANEL panel = ivgui()->HandleToPanel( hPanel );
			if ( !panel )
				continue;

			if ( ipanel()->IsVisible( panel ) )
			{
				input()->SetAppModalSurface( panel );
				break;
			}
		}

		if ( m_PreviousModals.Count() == 0 )
		{
			input()->SetAppModalSurface( NULL );
		}
	}
}

void CGameUIBasePanel::OnClose()
{
	PopModal();
	BaseClass::OnClose();
	CGameUIRootPanel::Get()->OnPanelClosed( this );
}

void CGameUIBasePanel::PushModal()
{
	if ( !m_bModal )
		return;

	if ( !m_bLayoutLoaded )
	{
		m_bPendingModal = true;
		return;
	}

	if ( !m_bFullscreen )
	{
		HPanel hModal = ivgui()->PanelToHandle( input()->GetAppModalSurface() );
		if ( hModal )
		{
			m_PreviousModals.AddToHead( hModal );
		}
		input()->SetAppModalSurface( GetVPanel() );
	}
}

void CGameUIBasePanel::ReloadLayout()
{
	LoadControlSettings( m_szResourceFile );
	SetProportional( true );
	MakeReadyForUse();

	SetTitleBarVisible( false );
	SetMoveable( false );
	SetCloseButtonVisible( false );
	SetMinimizeButtonVisible( false );
	SetMaximizeButtonVisible( false );
	SetMenuButtonVisible( false );
	SetMinimizeToSysTrayButtonVisible( false );
	SetSizeable( false );
	SetPaintBackgroundEnabled( true );
	DisableFadeEffect();

	m_pTitleLabel->SetPos( m_nTitleInsetX, m_nTitleInsetY );
	m_pTitleLabel->SetFont( m_hTitleFont );

	int wide, tall;
	m_pTitleLabel->GetContentSize( wide, tall );
	m_pTitleLabel->SetSize( wide, tall );
	m_pTitleLabel->SetFgColor( m_TitleFgColor );

	int screenWide, screenTall;
	surface()->GetScreenSize( screenWide, screenTall );

	m_bFullscreen = ( GetWide() == screenWide && GetTall() == screenTall );
	OnLayoutReloaded();
	m_bFullscreen = ( GetWide() == screenWide && GetTall() == screenTall );

	m_bLayoutLoaded = true;
	if ( m_bPendingModal )
	{
		PushModal();
		m_bPendingModal = false;
	}
}

void CGameUIBasePanel::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	const char *pszFont = pScheme->GetResourceString( "GameUIFrame.TitleFont" );
	m_hTitleFont = pScheme->GetFont( ( pszFont && pszFont[0] ) ? pszFont : "Default" );
	m_nTitleInsetX = ParseSchemeInt( pScheme, "GameUIFrame.TitleTextInsetX", m_nTitleInsetX );
	m_nTitleInsetY = ParseSchemeInt( pScheme, "GameUIFrame.TitleTextInsetY", m_nTitleInsetY );
	m_TitleFgColor = ParseSchemeColor( pScheme, "GameUIFrame.TitleFGColor" );
	m_TitleBgColor = ParseSchemeColor( pScheme, "GameUIFrame.TitleBGColor" );
	m_ContentTopColor = ParseSchemeColor( pScheme, "GameUIFrame.ContentTopColor" );
	m_ContentBottomColor = ParseSchemeColor( pScheme, "GameUIFrame.ContentBottomColor" );
	m_ContentBorderColor = ParseSchemeColor( pScheme, "GameUIFrame.ContentBorderColor" );

	ReloadLayout();

	for ( int i = 0; i < GetChildCount(); i++ )
	{
		Panel *pChild = GetChild( i );
		HybridButton *pButton = dynamic_cast< HybridButton * >( pChild );
		if ( pButton && pButton->IsEnabled() && pButton->IsVisible() )
		{
			if ( m_pDefaultFocus )
			{
				m_pDefaultFocus->NavigateFrom();
			}
			pButton->NavigateTo();
			break;
		}
	}
}

void CGameUIBasePanel::OnActivated()
{
	SetVisible( true );
	SetAlpha( 255 );
	Activate();

	if ( m_pDefaultFocus )
	{
		m_pDefaultFocus->NavigateTo();
	}

	PushModal();
}

void CGameUIBasePanel::SetData( KeyValues *pData )
{
}

void CGameUIBasePanel::OnLayoutReloaded()
{
}

CBasePanelFactoryDictionary::CBasePanelFactoryDictionary()
{
	for ( int i = 0; i < ARRAYSIZE( m_pFactories ); i++ )
	{
		m_pFactories[i] = NULL;
	}
}

CBasePanelFactoryDictionary::~CBasePanelFactoryDictionary()
{
}

IBasePanelFactory *CBasePanelFactoryDictionary::Get( int ePanel )
{
	return m_pFactories[ePanel];
}

void CBasePanelFactoryDictionary::Set( IBasePanelFactory *pFactory, int ePanel )
{
	m_pFactories[ePanel] = pFactory;
}

CGameUIBasePanel *CBasePanelFactoryDictionary::Create( int ePanel, Panel *pParent, const char *pszName )
{
	IBasePanelFactory *pFactory = m_pFactories[ePanel];
	if ( pFactory )
		return pFactory->Create( pParent, pszName );

	return NULL;
}

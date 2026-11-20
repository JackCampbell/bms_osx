//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's base class for the BaseModUI-style menus (from Portal 2's CBaseModFrame)
//
//=============================================================================//

#include "BlackMesaBaseFrame.h"
#include "BlackMesaBasePanel.h"

#include "vgui/ISurface.h"
#include "vgui/IInput.h"
#include "vgui/IVGui.h"
#include "vgui/IPanel.h"
#include "vgui/IScheme.h"
#include "vgui_controls/Label.h"
#include "filesystem.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//=============================================================================
void CBlackMesaBaseFrame::SetDataSettings( KeyValues *pSettings )
{
	return;
}

//=============================================================================
CBlackMesaBaseFrame::CBlackMesaBaseFrame( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority ) :
		BaseClass( parent, panelName, true, false ),
		m_WindowType( windowType ),
		m_WindowPriority( windowPriority ),
		m_CanBeActiveWindowType( false ),
		m_bCanNavBack( false ),
		m_bUnknown22e( false ),
		m_bLayoutLoaded( false ),
		m_bIsFullScreen( false ),
		m_bDelayPushModalInputFocus( false ),
		m_bModalInputFocus( false ),
		m_pResourceLoadConditions( NULL ),
		m_nBorderSize( 0 ),
		m_FrameColor( 0, 0, 0, 0 ),
		m_FrameInnerColor( 0, 0, 0, 0 ),
		m_FrameBorderColor( 0, 0, 0, 0 ),
		m_nTitleInsetX( 6 ),
		m_nTitleInsetY( 4 ),
		m_TitleColor( 0, 0, 0, 0 ),
		m_hTitleFont( 0 ),
		m_ActiveControl( NULL )
{
	char szName[64];
	V_strncpy( szName, panelName, sizeof( szName ) );
	V_strlower( szName );
	V_snprintf( m_ResourceName, sizeof( m_ResourceName ), "resource/gameui/%s.res", szName );

	SetConsoleStylePanel( true );

	// bodge to disable the frames title image and display our own 
	//(the frames title has an invalid zpos and does not draw over the garnish)
	Frame::SetTitle( "", false );
	m_LblTitle = new Label( this, "LblTitle", "" );

	SetScheme( CBlackMesaBasePanel::GetSingleton().GetScheme() );

	DisableFadeEffect();

	// if we were supposed to take modal input focus, do it now
	if ( m_bDelayPushModalInputFocus )
	{
		PushModalInputFocus();
		m_bDelayPushModalInputFocus = false;
	}
}

//=============================================================================
CBlackMesaBaseFrame::~CBlackMesaBaseFrame()
{
	delete m_LblTitle;
}

//=============================================================================
void CBlackMesaBaseFrame::SetTitle( const char *title, bool surfaceTitle )
{
	m_LblTitle->SetText( title );
	m_LblTitle->SetAllCaps( true );

	int wide, tall;
	m_LblTitle->GetContentSize( wide, tall );
	m_LblTitle->SetSize( wide, tall );
}

//=============================================================================
void CBlackMesaBaseFrame::SetTitle( const wchar_t *title, bool surfaceTitle )
{
	m_LblTitle->SetText( title );
	m_LblTitle->SetAllCaps( true );

	int wide, tall;
	m_LblTitle->GetContentSize( wide, tall );
	m_LblTitle->SetSize( wide, tall );
}

//=============================================================================
void CBlackMesaBaseFrame::LoadLayout()
{
	SetProportional( true );
	SetPaintBorderEnabled( false );
	SetPaintBackgroundEnabled( false );

	LoadControlSettings( m_ResourceName, NULL, NULL, GetResourceLoadConditions() );
	MakeReadyForUse();

	SetTitleBarVisible( false );
	SetMoveable( false );
	SetMinimizeToSysTrayButtonVisible( false );
	SetSizeable( false );

	// determine if we're full screen
	int screenwide, screentall;
	vgui::surface()->GetScreenSize( screenwide, screentall );
	if ( ( GetWide() == screenwide ) && ( GetTall() == screentall ) )
	{
		m_bIsFullScreen = true;
	}

	m_bLayoutLoaded = true;

	// if we were supposed to take modal input focus, do it now
	if ( m_bDelayPushModalInputFocus )
	{
		PushModalInputFocus();
		m_bDelayPushModalInputFocus = false;
	}
}

//=============================================================================
void CBlackMesaBaseFrame::ReloadSettings()
{
	LoadControlSettings( m_ResourceName );
	InvalidateLayout( false, true );
	MakeReadyForUse();
}

//=============================================================================
void CBlackMesaBaseFrame::OnKeyCodePressed( KeyCode keycode )
{
	BaseClass::OnKeyCodePressed( keycode );
}

//=============================================================================
void CBlackMesaBaseFrame::OnKeyCodeTyped( vgui::KeyCode code )
{
	BaseClass::OnKeyCodeTyped( code );
}

//=============================================================================
void CBlackMesaBaseFrame::OnMousePressed( vgui::MouseCode code )
{
	if ( CBlackMesaBasePanel::GetSingleton().GetActiveWindowType() == GetWindowType() )
	{
		RestoreFocusToActiveControl();
	}

	BaseClass::OnMousePressed( code );
}

//=============================================================================
void CBlackMesaBaseFrame::Activate()
{
	BaseClass::Activate();
}

//=============================================================================
void CBlackMesaBaseFrame::OnCommand( const char *command )
{
	if ( !V_stricmp( "Cancel", command ) )
	{
		NavigateBack();
	}
}

//=============================================================================
void CBlackMesaBaseFrame::OnOpen()
{
	SetAlpha( 255 );//make sure we show up.
	Activate();

	if ( m_ActiveControl != 0 )
	{
		m_ActiveControl->NavigateTo();
	}

	PushModalInputFocus();
}

//=============================================================================
void CBlackMesaBaseFrame::OnClose()
{
	PopModalInputFocus();

	BaseClass::OnClose();

	CBlackMesaBasePanel::GetSingleton().OnFrameClosed( this );
}

//=============================================================================
vgui::Panel *CBlackMesaBaseFrame::NavigateBack()
{
	// don't do anything if we have nowhere to navigate back to
	if ( !CanNavBack() )
		return NULL;

	CBlackMesaBaseFrame *navBack = GetNavBack();
	CBlackMesaBaseFrame *mainMenu = CBlackMesaBasePanel::GetSingleton().GetWindow( WT_MAINMENU );

	// fix to cause panels navigating back to the main menu to close without
	// fading so weird blends do not occur
	bool bDisableFade = ( mainMenu != NULL && GetNavBack() == mainMenu );

	if ( bDisableFade )
	{
		SetFadeEffectDisableOverride( true );
	}

	Close();

	// If our nav back pointer is NULL, that means the thing we are supposed to nav back to has closed.  Just nav back to 
	// the topmost active window.
	if ( !navBack )
	{
		WINDOW_TYPE wt = CBlackMesaBasePanel::GetSingleton().GetActiveWindowType();
		if ( wt > WT_NONE )
		{
			navBack = CBlackMesaBasePanel::GetSingleton().GetWindow( wt );
		}
	}

	if ( navBack )
	{
		if ( ( GetWindowType() == WT_GENERICCONFIRMATION ) &&
			( CBlackMesaBasePanel::GetSingleton().GetActiveWindowPriority() >= WPRI_WAITSCREEN ) )
		{
			// Don't actually activate parent to avoid setting it visible while
			// waitscreen is already visible
		}
		else
		{
			if ( CBlackMesaBasePanel::GetSingleton().GetActiveWindowPriority() <= navBack->GetWindowPriority() )
			{
				navBack->SetVisible( true );
			}
			CBlackMesaBasePanel::GetSingleton().SetActiveWindow( navBack );
		}
	}

	if ( bDisableFade )
	{
		SetFadeEffectDisableOverride( false );
	}

	return navBack;
}

//=============================================================================
void CBlackMesaBaseFrame::RestoreFocusToActiveControl()
{
	RequestFocus();
	if ( m_ActiveControl )
	{
		m_ActiveControl->NavigateTo();
	}
}

//=============================================================================
void CBlackMesaBaseFrame::OnNavigateTo( const char *panelName )
{
	for ( int i = 0; i < GetChildCount(); ++i )
	{
		Panel *child = GetChild( i );
		if ( child != NULL && ( !Q_strcmp( panelName, child->GetName() ) ) )
		{
			m_ActiveControl = child;
			break;
		}
	}
}

//=============================================================================
static inline int GetSchemeResourceInt( vgui::IScheme *pScheme, const char *pName, int nDefault )
{
	const char *pValue = pScheme->GetResourceString( pName );
	if ( pValue && *pValue )
		return atoi( pValue );
	return nDefault;
}

static inline Color GetSchemeResourceColor( vgui::IScheme *pScheme, const char *pName, Color defaultColor )
{
	const char *pValue = pScheme->GetResourceString( pName );
	if ( pValue && *pValue )
		return pScheme->GetColor( pValue, defaultColor );
	return defaultColor;
}

static inline const char *GetSchemeResourceString( vgui::IScheme *pScheme, const char *pName, const char *pDefault )
{
	const char *pValue = pScheme->GetResourceString( pName );
	if ( pValue && *pValue )
		return pValue;
	return pDefault;
}

//=============================================================================
void CBlackMesaBaseFrame::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	m_nTitleInsetX = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, "BaseFrame.TitleInsetX", m_nTitleInsetX ) );
	m_nTitleInsetY = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, "BaseFrame.TitleInsetY", m_nTitleInsetY ) );
	m_TitleColor = GetSchemeResourceColor( pScheme, "BaseFrame.TitleColor", m_TitleColor );
	const char *pszTitleFont = GetSchemeResourceString( pScheme, "BaseFrame.TitleFont", "Default" );
	m_hTitleFont = pScheme->GetFont( pszTitleFont, true );
	m_nBorderSize = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, "BaseFrame.BorderSize", m_nBorderSize ) );
	m_FrameColor = GetSchemeResourceColor( pScheme, "BaseFrame.FrameColor", m_FrameColor );
	m_FrameInnerColor = GetSchemeResourceColor( pScheme, "BaseFrame.FrameInnerColor", m_FrameInnerColor );
	m_FrameBorderColor = GetSchemeResourceColor( pScheme, "BaseFrame.FrameBorderColor", m_FrameBorderColor );

	LoadLayout();

	DisableFadeEffect();
}

//=============================================================================
void CBlackMesaBaseFrame::LoadControlSettings( const char *dialogResourceName, const char *pathID, KeyValues *pPreloadedKeyValues, KeyValues *pConditions )
{
	// Active control can be stale after settings reload
	m_ActiveControl = NULL;

	// Use the keyvalues they passed in or load them
	KeyValues *rDat = pPreloadedKeyValues;
	if ( !rDat )
	{
		// load the resource data from the file
		rDat  = new KeyValues( dialogResourceName );

		bool bSuccess = rDat->LoadFromFile( g_pFullFileSystem, dialogResourceName, pathID );
		if ( bSuccess )
		{
			if ( pConditions && pConditions->GetFirstSubKey() )
			{
				GetBuildGroup()->ProcessConditionalKeys( rDat, pConditions );
			}
		}
	}

	BaseClass::LoadControlSettings( dialogResourceName, pathID, rDat, pConditions );
	if ( rDat != pPreloadedKeyValues )
	{
		rDat->deleteThis();
	}
}

//=============================================================================
void CBlackMesaBaseFrame::ApplySettings( KeyValues *pInResourceData )
{
	BaseClass::ApplySettings( pInResourceData );

	const char *pszTitleColor = pInResourceData->GetString( "TitleColor", "" );
	if ( pszTitleColor && *pszTitleColor )
	{
		m_TitleColor = pInResourceData->GetColor( "TitleColor" );
	}

	m_nTitleInsetX = pInResourceData->GetInt( "TitleInsetX", m_nTitleInsetX );
	m_nTitleInsetY = pInResourceData->GetInt( "TitleInsetY", m_nTitleInsetY );

	if ( m_hTitleFont )
	{
		m_LblTitle->SetFont( m_hTitleFont );
	}
	m_LblTitle->SetFgColor( m_TitleColor );
	m_LblTitle->SetPaintBackgroundEnabled( false );
	m_LblTitle->SetPos( m_nTitleInsetX, m_nTitleInsetY );

	int wide, tall;
	m_LblTitle->GetContentSize( wide, tall );
	m_LblTitle->SetSize( wide, tall );
}

//=============================================================================
void CBlackMesaBaseFrame::PushModalInputFocus()
{
	if ( m_bModalInputFocus )
	{
		if ( !m_bLayoutLoaded )
		{
			// if we haven't been loaded yet, we've just been created and will load our layout shortly,
			// delay this action until then
			m_bDelayPushModalInputFocus = true;
		}
		else if ( !m_bIsFullScreen )
		{
			// only need to do this if NOT full screen -- if we are full screen then you can't click outside
			// the topmost window.

			// maintain a stack of who had modal input focus
			HPanel handle = vgui::ivgui()->PanelToHandle( vgui::input()->GetAppModalSurface() );
			if ( handle )
			{
				m_vecModalInputFocusStack.AddToHead( handle );
			}

			// set ourselves modal so you can't mouse click outside this panel to a child panel
			vgui::input()->SetAppModalSurface( GetVPanel() );		
		}
	}
}

//=============================================================================
void CBlackMesaBaseFrame::PopModalInputFocus()
{
	// only need to do this if NOT full screen -- if we are full screen then you can't click outside
	// the topmost window.
	if ( !m_bIsFullScreen )
	{
		// In general we should have modal input focus since we should only pop modal input focus
		// if we are top most.  However, if all windows get closed at once we can get closed out of 
		// order so we may not actually have modal input focus.  Similarly, we should in general
		// NOT appear on the modal input focus stack but we may if we get closed out of order,
		// so remove ourselves from the stack if we're on it.
		bool bHaveModalInputFocus = ( vgui::input()->GetAppModalSurface() == GetVPanel() );

		HPanel handle = ivgui()->PanelToHandle( GetVPanel() );
		m_vecModalInputFocusStack.FindAndRemove( handle );

		if ( bHaveModalInputFocus )
		{
			// if we have modal input focus, figure out who is supposed to get it next

			// start from the top of the stack
			while ( m_vecModalInputFocusStack.Count() > 0 )
			{
				handle = m_vecModalInputFocusStack[0];

				// remove top stack entry no matter what
				m_vecModalInputFocusStack.Remove( 0 );

				VPANEL panel = ivgui()->HandleToPanel( handle );

				if ( !panel )
					continue;

				// if the panel on the modal input focus stack isn't visible any more, ignore it and go on
				if ( ipanel()->IsVisible( panel ) == false )
					continue;
				
				// found the top panel on the stack, give it the modal input focus
				vgui::input()->SetAppModalSurface( panel );
				break;
			}

			// there are no valid panels on the stack to receive modal input focus after us, so set it to NULL
			if ( m_vecModalInputFocusStack.Count() == 0 )
			{
				vgui::input()->SetAppModalSurface( NULL );
			}			
		}
	}
}

//=============================================================================
CBlackMesaBaseFrame *CBlackMesaBaseFrame::SetNavBack( CBlackMesaBaseFrame *navBack )
{
	CBlackMesaBaseFrame *lastNav = m_NavBack.Get();
	m_NavBack = navBack;
	m_bCanNavBack = navBack != NULL;

	return lastNav;
}

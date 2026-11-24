//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's menu button (from Portal 2's BaseModHybridButton)
//
//=============================================================================//

#include "KeyValues.h"
#include "HybridButton.h"
#include "FlyoutMenu.h"
#include "BlackMesaBasePanel.h"

#include "vgui/ISurface.h"
#include "vgui/IVGui.h"
#include "vgui/IScheme.h"
#include "fmtstr.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

DECLARE_BUILD_FACTORY_DEFAULT_TEXT( HybridButton, HybridButton );

//=============================================================================
void HybridButton::SetClosed()
{
	if ( !m_isOpen )
		return;

	m_isOpen = false;
}

//=============================================================================
HybridButton::~HybridButton()
{
}

//=============================================================================
void HybridButton::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
}

//=============================================================================
void HybridButton::OnSiblingHybridButtonOpened()
{
	bool bClosed = false;

	FlyoutMenu *pActiveFlyout = FlyoutMenu::GetActiveMenu();

	if ( pActiveFlyout )
	{
		HybridButton *button = dynamic_cast< HybridButton* >( pActiveFlyout->GetNavFrom() );
		if ( button && button == this )
		{
			// We need to close the flyout attached to this button
			FlyoutMenu::CloseActiveMenu();
			bClosed = true;
		}
	}

	if ( !bClosed )
	{
		SetClosed();
	}

	m_isNavigateTo = false;
}

//=============================================================================
void HybridButton::OnKeyCodePressed( KeyCode code )
{
	KeyCode localCode = GetBaseButtonCode( code );

	if ( ( localCode == KEY_XBUTTON_A ) )
	{
		if ( !IsEnabled() )
		{
			vgui::surface()->PlaySound( "player/suit_denydevice.wav" );
			return;
		}
	}

	BaseClass::OnKeyCodePressed( code );
}

//=============================================================================
void HybridButton::OnKeyCodeReleased( KeyCode keycode )
{
	//at some point vgui_controls/button.cpp got a 360 only change to never set the armed state to false ever. Too late to fix the logic behind that, just roll with it on PC
	//fixes bug where menu items de-highlight after letting go of the arrow key used to navigate to it
	bool bOldArmedState = IsArmed();

	BaseClass::OnKeyCodeReleased( keycode );

	if ( bOldArmedState && !IsArmed() )
		SetArmed( true );
}

//=============================================================================
void HybridButton::FireActionSignal( void )
{
	BaseClass::FireActionSignal();

	PostMessageToAllSiblingsOfType< HybridButton >( new KeyValues( "OnSiblingHybridButtonOpened" ) );
}

//=============================================================================
void HybridButton::NavigateTo()
{
	if ( !IsEnabled() )
	{
		vgui::Panel *pPanel = NULL;
		Panel::NAV_DIRECTION lastNavDirection = GetLastNavDirection();
		switch ( lastNavDirection )
		{
		case ND_UP:
			pPanel = this;
			do
			{
				pPanel = pPanel->GetNavUp();
				if ( !pPanel || ( pPanel->IsEnabled() && pPanel->IsVisible() ) )
				{
					break;
				}
			} 
			while ( pPanel != this );
			break;

		case ND_DOWN:
		default:
			pPanel = this;
			do
			{
				pPanel = pPanel->GetNavDown();
				if ( !pPanel || ( pPanel->IsEnabled() && pPanel->IsVisible() ) )
				{
					break;
				}
			}
			while ( pPanel != this );
			break;
		}

		if ( pPanel )
		{
			NavigateFrom();
			pPanel->NavigateTo();
		}

		return;
	}

	BaseClass::NavigateTo();

	FlyoutMenu* parentMenu = dynamic_cast< FlyoutMenu* >( GetParent() );
	if( parentMenu )
	{
		parentMenu->NotifyChildFocus( this );
	}

	if (GetVParent())
	{
		KeyValues *msg = new KeyValues("OnHybridButtonNavigatedTo");
		msg->SetInt("button", ToHandle() );

		ivgui()->PostMessage(GetVParent(), msg, GetVPanel());
	}

	m_isNavigateTo = true;
	RequestFocus( 0 );
}

//=============================================================================
void HybridButton::NavigateFrom()
{
	BaseClass::NavigateFrom();

	m_isNavigateTo = false;
}

//=============================================================================
void HybridButton::OnMousePressed( vgui::MouseCode code )
{
	if ( !IsEnabled() )
	{
		vgui::surface()->PlaySound( "player/suit_denydevice.wav" );
		return;
	}

	if ( code == MOUSE_RIGHT )
	{
		FlyoutMenu::CloseActiveMenu( this );
	}
	else
	{
		if ( ( code == MOUSE_LEFT ) && !IsEnabled() && ( dynamic_cast<FlyoutMenu *>( GetParent() ) == NULL ) )
		{
			// when trying to use an inactive item that isn't part of a flyout. Close any open flyouts.
			FlyoutMenu::CloseActiveMenu( this );
		}

		RequestFocus( 0 );
	}

	BaseClass::OnMousePressed( code );
}

//=============================================================================
void HybridButton::OnCursorEntered()
{
	BaseClass::OnCursorEntered();

	if ( !m_isOpen )
	{
		if ( IsEnabled() && !HasFocus() )
		{
			vgui::surface()->PlaySound( "UI/buttonrollover.wav" );
		}

		if ( GetParent() )
		{
			GetParent()->NavigateToChild( this );
		}
		else
		{
			NavigateTo();
		}
	}
}

//=============================================================================
void HybridButton::SetOpen()
{
	if ( m_isOpen )
		return;

	m_isOpen = true;
	PostMessageToAllSiblingsOfType< HybridButton >( new KeyValues( "OnSiblingHybridButtonOpened" ) );
}

//=============================================================================
HybridButton::State HybridButton::GetCurrentState()
{
	if ( !m_isOpen )
	{
		if ( HasFocus() || IsArmed() || m_isNavigateTo )
			return IsEnabled() ? Focus : FocusDisabled;

		if ( !IsEnabled() )
			return Disabled;
	}

	return Enabled;
}

//=============================================================================
void HybridButton::Paint()
{
	State curState = GetCurrentState();
	if ( curState == -1 )
		return;

	bool bPulse = false;
	bool bDrawBlur = false;
	bool bDrawText = false;
	switch ( curState )
	{
	case Focus:
		bPulse = true;
		bDrawBlur = true;
		bDrawText = true;
		break;
	case Disabled:
	case FocusDisabled:
		bDrawBlur = true;
		bDrawText = ( m_hTextBlurFont == 0 );
		break;
	default:
		bDrawText = true;
		break;
	}

	StateSettings_t &state = m_States[curState];

	int wide = 0, tall = 0;
	GetSize( wide, tall );

	vgui::surface()->DrawSetColor( state.m_BgColor );
	vgui::surface()->DrawFilledRect( 0, 0, wide, tall );

	wchar_t szText[512];
	GetText( szText, sizeof( szText ) );

	if ( bDrawText )
	{
		CBlackMesaBasePanel::DrawAlignedText( state.m_nTextAlignment, state.m_nTextInsetX, state.m_nTextInsetY, wide, tall, m_hTextFont, state.m_TextColor, szText );
	}

	if ( bDrawBlur && m_hTextBlurFont )
	{
		Color blurColor = state.m_TextColor;
		if ( bDrawText )
		{
			double flAlpha = bPulse ? ( sin( Plat_FloatTime() * 4.0 ) * 30.0 + 60.0 ) : 30.0;
			blurColor[3] = (unsigned char)flAlpha;
		}

		CBlackMesaBasePanel::DrawAlignedText( state.m_nTextAlignment, state.m_nTextInsetX, state.m_nTextInsetY, wide, tall, m_hTextBlurFont, blurColor, szText );
	}

	m_isNavigateTo = false;
}

//=============================================================================
static inline int GetSchemeResourceInt( vgui::IScheme *pScheme, const char *pName, int nDefault )
{
	const char *pValue = pScheme->GetResourceString( pName );
	return ( pValue && *pValue ) ? atoi( pValue ) : nDefault;
}

static inline int GetSchemeResourceScaledInt( vgui::IScheme *pScheme, const char *pName, int nDefault )
{
#ifdef _MSC_VER
	vgui::ISchemeManager *pSchemeMgr = vgui::scheme();
	const char *pValue = pScheme->GetResourceString( pName );
	return pSchemeMgr->GetProportionalScaledValue( 0, ( pValue && *pValue ) ? atoi( pValue ) : nDefault );
#else
	const char *pValue;
	return vgui::scheme()->GetProportionalScaledValue( 0, ( ( pValue = pScheme->GetResourceString( pName ) ) && *pValue ) ? atoi( pValue ) : nDefault );
#endif
}

static inline const char *GetSchemeResourceString( vgui::IScheme *pScheme, const char *pName, const char *pDefault )
{
	const char *pValue = pScheme->GetResourceString( pName );
	return ( pValue && *pValue ) ? pValue : pDefault;
}

static inline int GetStyleFromString( const char *pStyle, int nDefault )
{
	if ( pStyle && *pStyle )
	{
		if ( !V_stricmp( "Simple", pStyle ) )
			return 0;
		if ( !V_stricmp( "MainMenu", pStyle ) )
			return 1;
		if ( !V_stricmp( "Tab", pStyle ) )
			return 2;
		if ( !V_stricmp( "DropDown", pStyle ) )
			return 3;
	}
	return nDefault;
}

static inline int GetActivationTypeFromString( const char *pType, int nDefault )
{
	if ( pType && *pType )
	{
		if ( !V_stricmp( "PressAndRelease", pType ) )
			return 0;
		if ( !V_stricmp( "Press", pType ) )
			return 1;
		if ( !V_stricmp( "Release", pType ) )
			return 2;
	}
	return nDefault;
}

static inline Label::Alignment GetAlignmentFromString( const char *pAlignment, Label::Alignment nDefault )
{
	if ( pAlignment && *pAlignment )
	{
		if ( !V_stricmp( "northwest", pAlignment ) )
			return Label::a_northwest;
		if ( !V_stricmp( "north", pAlignment ) )
			return Label::a_north;
		if ( !V_stricmp( "northeast", pAlignment ) )
			return Label::a_northeast;
		if ( !V_stricmp( "west", pAlignment ) )
			return Label::a_west;
		if ( !V_stricmp( "center", pAlignment ) )
			return Label::a_center;
		if ( !V_stricmp( "east", pAlignment ) )
			return Label::a_east;
		if ( !V_stricmp( "southwest", pAlignment ) )
			return Label::a_southwest;
		if ( !V_stricmp( "south", pAlignment ) )
			return Label::a_south;
		if ( !V_stricmp( "southeast", pAlignment ) )
			return Label::a_southeast;
	}
	return nDefault;
}

//=============================================================================
void HybridButton::ApplySettings( KeyValues *pInResourceData )
{
	BaseClass::ApplySettings( pInResourceData );

	vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( GetScheme() );
	if ( !pScheme )
		return;

	m_nStyle = (ButtonStyle_t)GetStyleFromString( pInResourceData->GetString( "Style", "" ), BUTTON_MAINMENU );
	const char *pszStyleName;
	switch ( m_nStyle )
	{
	case BUTTON_SIMPLE: pszStyleName = "Simple"; break;
	case BUTTON_MAINMENU: pszStyleName = "MainMenu"; break;
	case BUTTON_TAB: pszStyleName = "Tab"; break;
	case BUTTON_DROPDOWN: pszStyleName = "DropDown"; break;
	default: pszStyleName = "INVALID"; break;
	}

	int nTextInsetX = GetSchemeResourceInt( pScheme, CFmtStr( "%sButton.TextInsetX", pszStyleName ), 0 );
	int nTextInsetY = GetSchemeResourceInt( pScheme, CFmtStr( "%sButton.TextInsetY", pszStyleName ), 0 );
	Label::Alignment nTextAlignment = GetAlignmentFromString( pScheme->GetResourceString( CFmtStr( "%sButton.TextAlignment", pszStyleName ) ), Label::a_west );

	for ( int i = 0; i < NUMSTATES; i++ )
	{
		const char *pszStateName;
		switch ( i )
		{
		case Enabled:
			pszStateName = "Enabled";
			break;
		case Disabled:
			pszStateName = "Disabled";
			break;
		case Focus:
			pszStateName = "Focus";
			break;
		case FocusDisabled:
			pszStateName = "FocusDisabled";
			break;
		case Open:
			pszStateName = "Open";
			break;
		default:
			pszStateName = "INVALID";
			break;
		}
		m_States[i].m_BgColor = GetSchemeColor( CFmtStr( "%sButton.%s.BgColor", pszStyleName, pszStateName ), Color( 0, 0, 0, 0 ), pScheme );
		m_States[i].m_TextColor = GetSchemeColor( CFmtStr( "%sButton.%s.TextColor", pszStyleName, pszStateName ), Color( 0, 0, 0, 0 ), pScheme );
		m_States[i].m_nTextInsetX = GetSchemeResourceScaledInt( pScheme, CFmtStr( "%sButton.%s.TextInsetX", pszStyleName, pszStateName ), nTextInsetX );
		m_States[i].m_nTextInsetY = GetSchemeResourceScaledInt( pScheme, CFmtStr( "%sButton.%s.TextInsetY", pszStyleName, pszStateName ), nTextInsetY );
		m_States[i].m_nTextAlignment = GetAlignmentFromString( pScheme->GetResourceString( CFmtStr( "%sButton.%s.TextAlignment", pszStyleName, pszStateName ) ), nTextAlignment );
	}

	m_hTextFont = pScheme->GetFont( GetSchemeResourceString( pScheme, CFmtStr( "%sButton.Font", pszStyleName ), "Default" ), true );
	m_hTextBlurFont = pScheme->GetFont( GetSchemeResourceString( pScheme, CFmtStr( "%sButton.FontBlur", pszStyleName ), "" ), true );

	ActivationType_t activationType = (ActivationType_t)GetActivationTypeFromString( pInResourceData->GetString( "ActivationType", "" ), ACTIVATE_ONPRESSED );
	SetButtonActivationType( activationType );
	SetReleasedSound( "UI/buttonclickrelease.wav" );
	SetFont( m_hTextFont );

	const char *pActionSignalTarget = pInResourceData->GetString( "ActionSignalTarget", "" );
	if ( pActionSignalTarget && *pActionSignalTarget )
	{
		Panel *pTarget = GetParent()->FindChildByName( pActionSignalTarget, true );
		if ( pTarget )
		{
			AddActionSignalTarget( pTarget );
		}
	}

	int x, y, wide, tall;
	GetBounds( x, y, wide, tall );
	m_originalTall = tall;
}

//=============================================================================
HybridButton::HybridButton( Panel *parent, const char *panelName, const char *text, Panel *pActionSignalTarget, const char *pCmd )
	: BaseClass( parent, panelName, text, pActionSignalTarget, pCmd ),
	m_isNavigateTo( false ),
	m_isOpen( false ),
	m_originalTall( 0 )
{
	SetProportional( true );
	SetPaintBorderEnabled( false );
	SetPaintBackgroundEnabled( false );
	SetContentAlignment( a_northwest );
	SetButtonActivationType( ACTIVATE_ONRELEASED );
	SetConsoleStylePanel( true );
}

//=============================================================================
HybridButton::HybridButton( Panel *parent, const char *panelName, const wchar_t *text, Panel *pActionSignalTarget, const char *pCmd )
	: BaseClass( parent, panelName, text, pActionSignalTarget, pCmd ),
	m_isNavigateTo( false ),
	m_isOpen( false ),
	m_originalTall( 0 )
{
	SetProportional( true );
	SetPaintBorderEnabled( false );
	SetPaintBackgroundEnabled( false );
	SetContentAlignment( a_northwest );
	SetButtonActivationType( ACTIVATE_ONRELEASED );
	SetConsoleStylePanel( true );
}

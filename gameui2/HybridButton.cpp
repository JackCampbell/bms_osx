//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 menu button
//
//===========================================================================//

#include "HybridButton.h"

#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "KeyValues.h"
#include "mathlib/vector4d.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

DECLARE_BUILD_FACTORY_DEFAULT_TEXT( HybridButton, HybridButton );

inline int ParseStyleInt( IScheme *pScheme, const char *pszName, int nDefault )
{
	const char *pszValue = pScheme->GetResourceString( pszName );
	if ( pszValue && pszValue[0] )
		return atoi( pszValue );
	return nDefault;
}

inline Color ParseStyleColor( IScheme *pScheme, const char *pszName, Color defaultColor )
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

inline const char *HybridButtonStateName( int nState )
{
	switch ( nState )
	{
	case HybridButton::STATE_ENABLED:			return "Enabled";
	case HybridButton::STATE_DISABLED:			return "Disabled";
	case HybridButton::STATE_FOCUS:				return "Focus";
	case HybridButton::STATE_FOCUS_DISABLED:	return "FocusDisabled";
	}
	return "";
}

void HybridButton::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
}

void HybridButton::NavigateTo()
{
	if ( !IsEnabled() )
	{
		// skip disabled buttons in the direction we came from
		Panel *pPanel = this;
		if ( GetLastNavDirection() == ND_UP )
		{
			do
			{
				pPanel = pPanel->GetNavUp();
				if ( !pPanel || ( pPanel->IsEnabled() && pPanel->IsVisible() ) )
					break;
			} while ( pPanel != this );
		}
		else
		{
			do
			{
				pPanel = pPanel->GetNavDown();
				if ( !pPanel || ( pPanel->IsEnabled() && pPanel->IsVisible() ) )
					break;
			} while ( pPanel != this );
		}

		if ( pPanel )
		{
			NavigateFrom();
			pPanel->NavigateTo();
		}
	}
	else
	{
		BaseClass::NavigateTo();
	}
}

void HybridButton::NavigateFrom()
{
	BaseClass::NavigateFrom();
}

void HybridButton::OnCursorExited()
{
	BaseClass::OnCursorExited();
	NavigateFrom();
}

void HybridButton::RemoveHandler( IEventHandler< HybridButtonListener > *pHandler )
{
	m_Listeners.RemoveHandler( pHandler );
}

void HybridButton::OnCursorEntered()
{
	BaseClass::OnCursorEntered();

	if ( GetParent() )
	{
		GetParent()->NavigateToChild( this );
	}
	else
	{
		NavigateTo();
	}
}

void HybridButton::OnMousePressed( MouseCode code )
{
	BaseClass::OnMousePressed( code );

	if ( code == MOUSE_RIGHT )
		return;

	RequestFocus();
	m_Listeners.Dispatch( &HybridButtonListener::OnHybridButtonPressed, this );
}

HybridButton::~HybridButton()
{
}

inline void HybridButton::GetTextPos( int textWide, int textTall, int wide, int tall, int &x, int &y )
{
	x = 0;
	switch ( m_eTextAlignment )
	{
	case Label::a_north:
	case Label::a_center:
	case Label::a_south:
		x = ( wide - textWide ) / 2;
		break;
	case Label::a_northeast:
	case Label::a_east:
	case Label::a_southeast:
		x = wide - textWide;
		break;
	}

	y = 0;
	switch ( m_eTextAlignment )
	{
	case Label::a_west:
	case Label::a_center:
	case Label::a_east:
		y = ( tall - textTall ) / 2;
		break;
	case Label::a_southwest:
	case Label::a_south:
	case Label::a_southeast:
		y = tall - textTall;
		break;
	}

	x += m_nTextOffsetX;
	y += m_nTextOffsetY;
}

void HybridButton::Paint()
{
	int nState = GetState();

	int wide, tall;
	GetSize( wide, tall );

	surface()->DrawSetColor( m_BgColor[nState] );
	surface()->DrawFilledRect( 0, 0, wide, tall );

	wchar_t szText[512];
	GetText( szText, sizeof( szText ) );

	int textWide, textTall;
	surface()->GetTextSize( m_hTextFont, szText, textWide, textTall );

	int x, y;
	GetTextPos( textWide, textTall, wide, tall, x, y );

	surface()->DrawSetTextColor( m_TextColor[nState] );
	surface()->DrawSetTextFont( m_hTextFont );
	surface()->DrawSetTextPos( x, y );

	int nAvailable = wide - x;
	if ( nAvailable >= textWide )
	{
		surface()->DrawUnicodeString( szText );
		return;
	}

	// clip with an ellipsis
	nAvailable -= surface()->GetCharacterWidth( m_hTextFont, '.' ) * 3;
	int nLength = wcslen( szText );
	int nEnd = x + nAvailable;
	for ( int i = 0; i < nLength; i++ )
	{
		surface()->DrawUnicodeChar( szText[i] );
		x += surface()->GetCharacterWidth( m_hTextFont, szText[i] );
		if ( x >= nEnd )
			break;
	}
	surface()->DrawPrintText( L"...", 3 );
}

int HybridButton::GetState()
{
	if ( HasFocus() || IsArmed() )
		return IsEnabled() ? STATE_FOCUS : STATE_FOCUS_DISABLED;

	return IsEnabled() ? STATE_ENABLED : STATE_DISABLED;
}

void HybridButton::SetStyle( const char *pszStyle )
{
	V_snprintf( m_szStyle, sizeof( m_szStyle ), "%s", pszStyle );
}

void HybridButton::LoadStyle( const char *pszStyle )
{
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	if ( !pScheme )
		return;

	char szKey[128];
	V_snprintf( szKey, sizeof( szKey ), "HybridButton.%s.TextOffsetX", pszStyle );
	m_nTextOffsetX = ParseStyleInt( pScheme, szKey, m_nTextOffsetX );
	V_snprintf( szKey, sizeof( szKey ), "HybridButton.%s.TextOffsetY", pszStyle );
	m_nTextOffsetY = ParseStyleInt( pScheme, szKey, m_nTextOffsetY );

	V_snprintf( szKey, sizeof( szKey ), "HybridButton.%s.TextFont", pszStyle );
	HFont hFont = m_hTextFont;
	const char *pszFont = pScheme->GetResourceString( szKey );
	if ( pszFont && pszFont[0] )
	{
		hFont = pScheme->GetFont( pszFont, true );
	}
	m_hTextFont = hFont;

	V_snprintf( szKey, sizeof( szKey ), "HybridButton.%s.TextAlignment", pszStyle );
	int eAlignment = m_eTextAlignment;
	const char *pszAlignment = pScheme->GetResourceString( szKey );
	if ( pszAlignment && pszAlignment[0] )
	{
		if ( !V_stricmp( "NorthWest", pszAlignment ) )
			eAlignment = Label::a_northwest;
		else if ( !V_stricmp( "North", pszAlignment ) )
			eAlignment = Label::a_north;
		else if ( !V_stricmp( "NorthEast", pszAlignment ) )
			eAlignment = Label::a_northeast;
		else if ( !V_stricmp( "West", pszAlignment ) )
			eAlignment = Label::a_west;
		else if ( !V_stricmp( "Center", pszAlignment ) )
			eAlignment = Label::a_center;
		else if ( !V_stricmp( "East", pszAlignment ) )
			eAlignment = Label::a_east;
		else if ( !V_stricmp( "SouthWest", pszAlignment ) )
			eAlignment = Label::a_southwest;
		else if ( !V_stricmp( "South", pszAlignment ) )
			eAlignment = Label::a_south;
		else if ( !V_stricmp( "SouthEast", pszAlignment ) )
			eAlignment = Label::a_southeast;
	}
	m_eTextAlignment = eAlignment;

	SetFont( m_hTextFont );
	SetButtonActivationType( ACTIVATE_ONRELEASED );

	for ( int i = 0; i < STATE_COUNT; i++ )
	{
		V_snprintf( szKey, sizeof( szKey ), "HybridButton.%s.%s.TextColor", pszStyle, HybridButtonStateName( i ) );
		m_TextColor[i] = ParseStyleColor( pScheme, szKey, m_TextColor[i] );
		V_snprintf( szKey, sizeof( szKey ), "HybridButton.%s.%s.BackGroundColor", pszStyle, HybridButtonStateName( i ) );
		m_BgColor[i] = ParseStyleColor( pScheme, szKey, m_BgColor[i] );
	}
}

void HybridButton::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	SetStyle( inResourceData->GetString( "Style", "default" ) );
	m_nTextOffsetX = 0;
	m_nTextOffsetY = 0;

	LoadStyle( "default" );
	if ( stricmp( m_szStyle, "default" ) )
	{
		LoadStyle( m_szStyle );
	}

	m_nTextOffsetX = scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), m_nTextOffsetX );
	m_nTextOffsetY = scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), m_nTextOffsetY );
}

HybridButton::HybridButton( Panel *pParent, const char *pszName, const char *pszText, Panel *pActionSignalTarget, const char *pszCommand ) : BaseClass( pParent, pszName, pszText, pActionSignalTarget, pszCommand ),
	m_nTextOffsetX( 0 ),
	m_nTextOffsetY( 0 ),
	m_hTextFont( 0 ),
	m_eTextAlignment( Label::a_center )
{
	SetPaintBorderEnabled( false );
	SetPaintBackgroundEnabled( false );
	SetButtonActivationType( ACTIVATE_ONRELEASED );
	SetConsoleStylePanel( true );
	SetStyle( "Default" );
	SetScheme( "gameui_scheme" );
}

HybridButton::HybridButton( Panel *pParent, const char *pszName, const wchar_t *pszText, Panel *pActionSignalTarget, const char *pszCommand ) : BaseClass( pParent, pszName, pszText, pActionSignalTarget, pszCommand ),
	m_nTextOffsetX( 0 ),
	m_nTextOffsetY( 0 ),
	m_hTextFont( 0 ),
	m_eTextAlignment( Label::a_center )
{
	SetPaintBorderEnabled( false );
	SetPaintBackgroundEnabled( false );
	SetButtonActivationType( ACTIVATE_ONRELEASED );
	SetConsoleStylePanel( true );
	SetStyle( "Default" );
	SetScheme( "gameui_scheme" );
}

void HybridButton::AddHandler( IEventHandler< HybridButtonListener > *pHandler )
{
	m_Listeners.m_Handlers.AddToTail( pHandler );
}

void HybridButton::OnHotkey()
{
	DoClick();
}

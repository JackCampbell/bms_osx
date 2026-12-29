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
	int result = nDefault;
	const char *pszValue = pScheme->GetResourceString( pszName );
	if ( pszValue && pszValue[0] )
	{
		result = atoi( pszValue );
	}
	return result;
}

inline HFont ParseStyleFont( IScheme *pScheme, const char *pszName, HFont hDefault )
{
	HFont result = hDefault;
	const char *pszValue = pScheme->GetResourceString( pszName );
	if ( pszValue && pszValue[0] )
	{
		result = pScheme->GetFont( pszValue, true );
	}
	return result;
}

inline const char * ParseStyleString( IScheme *pScheme, const char *pszName, const char * pszDefault )
{
	const char * result = pszDefault;
	const char *pszValue = pScheme->GetResourceString( pszName );
	if ( pszValue && pszValue[0] )
	{
		result = pszValue;
	}
	return result;
}

inline int ParseStyleAlignment( const char *pszAlignment, int eDefault )
{
	if ( pszAlignment && pszAlignment[0] )
	{
		if ( !V_stricmp( "NorthWest", pszAlignment ) )
			return Label::a_northwest;
		else if ( !V_stricmp( "North", pszAlignment ) )
			return Label::a_north;
		else if ( !V_stricmp( "NorthEast", pszAlignment ) )
			return Label::a_northeast;
		else if ( !V_stricmp( "West", pszAlignment ) )
			return Label::a_west;
		else if ( !V_stricmp( "Center", pszAlignment ) )
			return Label::a_center;
		else if ( !V_stricmp( "East", pszAlignment ) )
			return Label::a_east;
		else if ( !V_stricmp( "SouthWest", pszAlignment ) )
			return Label::a_southwest;
		else if ( !V_stricmp( "South", pszAlignment ) )
			return Label::a_south;
		else if ( !V_stricmp( "SouthEast", pszAlignment ) )
			return Label::a_southeast;
	}
	return eDefault;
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
	return "INVALID";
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
#if defined( _MSC_VER ) && !defined( PLATFORM_64BITS )
		Panel *pPanel;
		if ( GetLastNavDirection() != ND_UP )
		{
			pPanel = this;
			do
			{
				pPanel = pPanel->GetNavDown();
				if ( !pPanel || ( pPanel->IsEnabled() && pPanel->IsVisible() ) )
					break;
			} while ( pPanel != this );
		}
		else
		{
			pPanel = this;
			do
			{
				pPanel = pPanel->GetNavUp();
				if ( !pPanel || ( pPanel->IsEnabled() && pPanel->IsVisible() ) )
					break;
			} while ( pPanel != this );
		}
#else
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
#endif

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

inline void GetAlignedTextPos( int eAlignment, int textWide, int textTall, int wide, int tall, int &x, int &y )
{
	switch ( eAlignment )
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
	default:
		x = 0;
		break;
	}

	switch ( eAlignment )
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
	default:
		y = 0;
		break;
	}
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
	GetAlignedTextPos( m_eTextAlignment, textWide, textTall, wide, tall, x, y );
	x += m_nTextOffsetX;
	y += m_nTextOffsetY;

	surface()->DrawSetTextColor( m_TextColor[nState] );
	surface()->DrawSetTextFont( m_hTextFont );
	surface()->DrawSetTextPos( x, y );

	int nAvailable = wide - x;
	if ( textWide > nAvailable )
	{
		// clip with an ellipsis
		nAvailable -= surface()->GetCharacterWidth( m_hTextFont, '.' ) * 3;
		int nLength = V_wcslen( szText );
		int nEnd = x + nAvailable;
		int nCurX = x;
		for ( int i = 0; i < nLength; i++ )
		{
			surface()->DrawUnicodeChar( szText[i] );
			nCurX += surface()->GetCharacterWidth( m_hTextFont, szText[i] );
			if ( nCurX >= nEnd )
				break;
		}
		surface()->DrawPrintText( L"...", 3 );
	}
	else
	{
		surface()->DrawUnicodeString( szText );
	}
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
	m_hTextFont = ParseStyleFont( pScheme, szKey, m_hTextFont );

	V_snprintf( szKey, sizeof( szKey ), "HybridButton.%s.TextAlignment", pszStyle );
	m_eTextAlignment = ParseStyleAlignment( ParseStyleString( pScheme, szKey, "" ), m_eTextAlignment );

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

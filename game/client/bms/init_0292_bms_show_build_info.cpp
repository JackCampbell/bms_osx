//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Build number, Steam name and SteamID in three lines at the bottom of the screen
//			(bms_show_build_info 1). The build number is the compile date of this file in hex digits: year,
//			month, day.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Panel.h"
#include "vgui_controls/Label.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "tier1/utlstring.h"
#include "steam/steam_api.h"
#include "clientmode_bmsnormal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar bms_show_build_info( "bms_show_build_info", "0", FCVAR_DEVELOPMENTONLY );

using namespace vgui;

class CHudBuildInfo : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudBuildInfo, CHudElement );
public:
	CHudBuildInfo( const char *pElementName );

	virtual bool	ShouldDraw() { return bms_show_build_info.GetBool(); }

protected:
	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme );

private:
	int				GetMonthFromString( const char *pszDate );
	int				GetBuildDate();
	int				GetBuildTime();
	CUtlString		GetBuildString();

	vgui::Label		*m_pBuildTypeLabel;
	vgui::Label		*m_pUsernameLabel;
	vgui::Label		*m_pSteamIdLabel;
};

DECLARE_HUDELEMENT( CHudBuildInfo );

CHudBuildInfo::CHudBuildInfo( const char *pElementName ) :
	CHudElement( pElementName ), vgui::Panel( GetClientModeBlackMesaNormal()->GetViewport(), pElementName )
{
	UnregisterForRenderGroup( "nopostprocess" );
	SetHiddenBits( 0 );

	m_pSteamIdLabel = NULL;
	m_pUsernameLabel = NULL;
	m_pBuildTypeLabel = NULL;
}

CUtlString CHudBuildInfo::GetBuildString()
{
	CUtlString strBuild;
	strBuild.Format( "BLACK MESA (BUILD %X)", GetBuildDate() );
	return strBuild;
}

void CHudBuildInfo::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	if ( !steamapicontext->SteamUser() || !steamapicontext->SteamFriends() )
		return;

	vgui::HScheme hScheme = vgui::scheme()->GetScheme( "ClientScheme" );
	vgui::HFont hFont = vgui::scheme()->GetIScheme( hScheme )->GetFont( "Default" );

	CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
	const char *pszName = steamapicontext->SteamFriends()->GetFriendPersonaName( steamID );
	const char *pszSteamID = steamID.Render();

	CUtlString strBuild = GetBuildString();

	int y = ScreenHeight() - 48;

	m_pBuildTypeLabel = new vgui::Label( this, "BuildTypeLabel", strBuild );
	m_pBuildTypeLabel->SetContentAlignment( vgui::Label::a_center );
	m_pBuildTypeLabel->SetSize( ScreenWidth(), 12 );
	m_pBuildTypeLabel->SetPos( 0, y );
	m_pBuildTypeLabel->SetFont( hFont );

	y += 12;
	m_pUsernameLabel = new vgui::Label( this, "UsernameLabel", pszName );
	m_pUsernameLabel->SetContentAlignment( vgui::Label::a_center );
	m_pUsernameLabel->SetSize( ScreenWidth(), 12 );
	m_pUsernameLabel->SetPos( 0, y );
	m_pUsernameLabel->SetFont( hFont );

	y += 12;
	m_pSteamIdLabel = new vgui::Label( this, "SteamIdLabel", pszSteamID );
	m_pSteamIdLabel->SetContentAlignment( vgui::Label::a_center );
	m_pSteamIdLabel->SetSize( ScreenWidth(), 12 );
	m_pSteamIdLabel->SetPos( 0, y );
	m_pSteamIdLabel->SetFont( hFont );

	vgui::Panel::ApplySchemeSettings( pScheme );

	SetSize( ScreenWidth(), ScreenHeight() );
}

int CHudBuildInfo::GetBuildDate()
{
	char szDate[16];
	V_strncpy( szDate, __DATE__, sizeof( szDate ) );

	int nMonth = GetMonthFromString( szDate );

	int nYear, nDay;
	sscanf( szDate, "%*s %d %d", &nDay, &nYear );

	return ( (uint16)nYear << 16 ) | ( (uint8)nMonth << 8 ) | (uint8)nDay;
}

// Not called
int CHudBuildInfo::GetBuildTime()
{
	char szTime[16];
	V_strncpy( szTime, __TIME__, sizeof( szTime ) );

	int nTime = 0x961;
	for ( char *pszToken = strtok( szTime, ":" ); pszToken; pszToken = strtok( NULL, ":" ) )
	{
		nTime = ( nTime << 8 ) | V_atoi( pszToken );
	}

	return nTime;
}

int CHudBuildInfo::GetMonthFromString( const char *pszDate )
{
	const char *pszMonths[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

	for ( int i = 0; i < (int)ARRAYSIZE( pszMonths ); i++ )
	{
		if ( !V_strncmp( pszMonths[i], pszDate, 3 ) )
			return i + 1;
	}

	return 1;
}

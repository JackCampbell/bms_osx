//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa multiplayer panel drawing helpers and the spectator panel's
//			scheme/update handlers.
//
//=============================================================================//

#include "cbase.h"
#include "iclientmode.h"
#include "bms_spectatorgui.h"
#include "bm_mp_teamplay_gamerules.h"
#include "igameresources.h"
#include "ienginevgui.h"
#include "inputsystem/iinputsystem.h"
#include "vgui_avatarimage.h"
#include "steam/steam_api.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "mathlib/vector4d.h"
#if defined( PLATFORM_64BITS ) || ( defined( BMS_WIN32 ) && defined( CLIENT_DLL ) && defined( _M_IX86 ) )
#include "clientmode_bmsnormal.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

const Color g_clrBmsUIOrange( 255, 176, 0, 255 );
const Color g_clrBmsUIWhite( 255, 255, 255, 255 );
const Color g_clrBmsUIBackground( 0, 0, 0, 110 );

#define BMS_DEVELOPER_GROUP		CSteamID( (uint64)0x017000000000365cULL )

// Steam SDK 1.53's k_EInputActionOrigin_SteamDeck_A; our isteaminput.h ends at the PS5 origins
#define BMS_INPUT_ORIGIN_STEAMDECK_FIRST	( (EInputActionOrigin)333 )

extern IClientMode *GetClientModeNormal();

#if !defined( PLATFORM_64BITS ) && !( defined( BMS_WIN32 ) && defined( CLIENT_DLL ) && defined( _M_IX86 ) )
// Layout stand-in for ClientModeBlackMesaNormal (TU 200), which this tree does not define
struct ClientModeBlackMesaFade_t
{
#ifdef _WIN32
	byte	m_pad[0x424];
#else
	byte	m_pad[0x824];
#endif
	bool	m_bFading;
};
#endif

struct BmsGlyph_t
{
	const char	*m_pszName;
	wchar_t		m_nGlyph;
};

static const BmsGlyph_t s_SteamDeckGlyphs[] =
{
	{ "L_SHOULDER", 0x21b0 },
	{ "R_SHOULDER", 0x21b1 },
	{ "L_TRIGGER", 0x21b2 },
	{ "R_TRIGGER", 0x21b3 },
};

static const BmsGlyph_t s_SwitchGlyphs[] =
{
	{ "L_SHOULDER", 0x219c },
	{ "R_SHOULDER", 0x219d },
	{ "L_TRIGGER", 0x219a },
	{ "R_TRIGGER", 0x219b },
	{ "BACK", 0x21fd },
	{ "START", 0x21fe },
	{ "POV_UP", 0x2200 },
	{ "POV_DOWN", 0x2202 },
	{ "POV_LEFT", 0x21ff },
	{ "POV_RIGHT", 0x2201 },
	{ "DPAD", 0x21ce },
};

static const BmsGlyph_t s_PS5Glyphs[] =
{
	{ "BACK", 0x2206 },
	{ "START", 0x2208 },
};

static const BmsGlyph_t s_PSGlyphs[] =
{
	{ "A_BUTTON", 0x21e3 },
	{ "B_BUTTON", 0x21e2 },
	{ "X_BUTTON", 0x21e0 },
	{ "Y_BUTTON", 0x21e1 },
	{ "L_SHOULDER", 0x21b0 },
	{ "R_SHOULDER", 0x21b1 },
	{ "L_TRIGGER", 0x21b2 },
	{ "R_TRIGGER", 0x21b3 },
	{ "BACK", 0x21e6 },
	{ "START", 0x21e8 },
	{ "STICK1", 0x21ef },
	{ "STICK2", 0x21f0 },
	{ "POV_UP", 0x219f },
	{ "POV_DOWN", 0x21a1 },
	{ "POV_LEFT", 0x219e },
	{ "POV_RIGHT", 0x21a0 },
	{ "DPAD", 0x21ce },
};

static const BmsGlyph_t s_XboxGlyphs[] =
{
	{ "A_BUTTON", 0x21d3 },
	{ "B_BUTTON", 0x21d2 },
	{ "X_BUTTON", 0x21d0 },
	{ "Y_BUTTON", 0x21d1 },
	{ "L_SHOULDER", 0x2198 },
	{ "R_SHOULDER", 0x2199 },
	{ "L_TRIGGER", 0x2196 },
	{ "R_TRIGGER", 0x2197 },
	{ "START", 0x21fb },
	{ "BACK", 0x21fa },
	{ "STICK1", 0x21ba },
	{ "STICK2", 0x21bb },
	{ "POV_UP", 0x227b },
	{ "POV_DOWN", 0x227d },
	{ "POV_LEFT", 0x227a },
	{ "POV_RIGHT", 0x227c },
	{ "S1_UP", 0x21be },
	{ "S1_DOWN", 0x21c2 },
	{ "S1_LEFT", 0x21bc },
	{ "S1_RIGHT", 0x21c0 },
	{ "S2_UP", 0x21bf },
	{ "S2_DOWN", 0x21c3 },
	{ "S2_LEFT", 0x21bd },
	{ "S2_RIGHT", 0x21c1 },
	{ "LSTICK", 0x21cb },
	{ "RSTICK", 0x21cc },
	{ "DPAD", 0x2284 },
};

static const BmsGlyph_t s_KeyGlyphs[] =
{
	{ "ENTER", 0x242e },
	{ "SPACE", 0x243a },
	{ "BACKSPACE", 0x242d },
	{ "TAB", 0x242b },
	{ "CAPSLOCK", 0x242c },
	{ "NUMLOCK", 0x2433 },
	{ "SCROLLLOCK", 0x2431 },
	{ "ESCAPE", 0x242f },
	{ "INS", 0x2434 },
	{ "DEL", 0x2437 },
	{ "HOME", 0x2435 },
	{ "END", 0x2438 },
	{ "PGUP", 0x2436 },
	{ "PGDN", 0x2439 },
	{ "PAUSE", 0x2432 },
	{ "SHIFT", 0x2429 },
	{ "RSHIFT", 0x2450 },
	{ "CTRL", 0x2427 },
	{ "RCTRL", 0x244e },
	{ "ALT", 0x2428 },
	{ "RALT", 0x244c },
	{ "LWIN", 0x242a },
	{ "RWIN", 0x242a },
	{ "UPARROW", 0x23f6 },
	{ "DOWNARROW", 0x23f7 },
	{ "LEFTARROW", 0x23f4 },
	{ "RIGHTARROW", 0x23f5 },
	{ "F1", 0x2460 },
	{ "F2", 0x2461 },
	{ "F3", 0x2462 },
	{ "F4", 0x2463 },
	{ "F5", 0x2464 },
	{ "F6", 0x2465 },
	{ "F7", 0x2466 },
	{ "F8", 0x2467 },
	{ "F9", 0x2468 },
	{ "F10", 0x2469 },
	{ "F11", 0x246a },
	{ "F12", 0x246b },
	{ "'", 0xff07 },
	{ ",", 0xff0c },
	{ "-", 0xff0d },
	{ ".", 0xff0e },
	{ "/", 0xff0f },
	{ "SEMICOLON", 0xff1b },
	{ "=", 0xff1d },
	{ "[", 0xff3b },
	{ "\\", 0xff3c },
	{ "]", 0xff3d },
	{ "`", 0xff40 },
	{ "KP_INS", 0x247d },
	{ "KP_END", 0x2474 },
	{ "KP_DOWNARROW", 0x2475 },
	{ "KP_PGDN", 0x2476 },
	{ "KP_LEFTARROW", 0x2477 },
	{ "KP_5", 0x2478 },
	{ "KP_RIGHTARROW", 0x2479 },
	{ "KP_HOME", 0x247a },
	{ "KP_UPARROW", 0x247b },
	{ "KP_PGUP", 0x247c },
	{ "KP_DEL", 0x247e },
	{ "KP_ENTER", 0x247f },
	{ "KP_MINUS", 0x2480 },
	{ "KP_PLUS", 0x2481 },
	{ "KP_SLASH", 0x2482 },
	{ "KP_MULTIPLY", 0x2483 },
	{ "MOUSE1", 0x27f5 },
	{ "MOUSE2", 0x27f6 },
	{ "MOUSE3", 0x27f7 },
	{ "MOUSE4", 0x278d },
	{ "MOUSE5", 0x278e },
	{ "MWHEELUP", 0x27f0 },
	{ "MWHEELDOWN", 0x27f1 },
};

void BmsUIStyle_t::ApplySchemeSettings( IScheme *pScheme )
{
	m_hLabelFont = pScheme->GetFont( "BmsSpectatorLabel", true );
	m_hNameFont = pScheme->GetFont( "BmsSpectatorName", true );
	m_hLargeFont = pScheme->GetFont( "HudTextLarge", true );
	m_clrOrange = pScheme->GetColor( "Orange", g_clrBmsUIOrange );
	m_clrOrangeDark = pScheme->GetColor( "OrangeDark", Color( 90, 45, 15, 255 ) );
}

CBmsPlayerAvatar::CBmsPlayerAvatar() : m_pAvatar( new CAvatarImage ), m_pLargeAvatar( new CAvatarImage ), m_bLargeAvatarSet( false )
{
	m_pAvatar->SetDrawFriend( false );
	m_pLargeAvatar->SetDrawFriend( false );
}

CBmsPlayerAvatar::~CBmsPlayerAvatar()
{
	delete m_pAvatar;
	delete m_pLargeAvatar;
}

#ifdef _MSC_VER
static bool GetPlayerSteamID( int iPlayerIndex, CSteamID &steamID )
{
	player_info_t pi;
	if ( !engine->GetPlayerInfo( iPlayerIndex, &pi ) || !pi.friendsID )
		return false;

	if ( !steamapicontext->SteamUtils() )
		return false;

	steamID = CSteamID( pi.friendsID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );
	return true;
}
#else
static inline bool GetPlayerSteamID( int iPlayerIndex, CSteamID &steamID )
{
	player_info_t pi;
	if ( engine->GetPlayerInfo( iPlayerIndex, &pi ) && pi.friendsID && steamapicontext->SteamUtils() )
	{
		steamID = CSteamID( pi.friendsID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );
		return true;
	}
	return false;
}
#endif

bool CBmsPlayerAvatar::Draw( int iPlayerIndex, int x, int y, int size )
{
	CSteamID steamID;
	if ( !GetPlayerSteamID( iPlayerIndex, steamID ) )
		return false;
	if ( steamID != m_SteamID )
	{
		m_pAvatar->SetAvatarSteamID( steamID, k_EAvatarSize64x64 );
		m_pLargeAvatar->ClearAvatarSteamID();
		m_bLargeAvatarSet = false;
		m_SteamID = steamID;
	}

	bool bLarge = size > 96;

	CAvatarImage *pImage;
	if ( bLarge )
	{
		if ( !m_bLargeAvatarSet )
		{
			m_pLargeAvatar->SetAvatarSteamID( steamID, k_EAvatarSize184x184 );
			m_bLargeAvatarSet = true;
		}

		pImage = m_pLargeAvatar->IsValid() ? m_pLargeAvatar : m_pAvatar;
	}
	else
	{
		pImage = m_pAvatar;
	}

	if ( !BmsUI_IsFading() )
	{
		if ( pImage != m_pLargeAvatar && bLarge )
			m_pLargeAvatar->Paint();

		pImage->SetAvatarSize( size, size );
		pImage->SetPos( x, y );
		pImage->Paint();
	}

	return pImage->IsValid();
}

static int BmsUI_GetAvatarSize()
{
	return BmsUI_YRes( 100 ) - BmsUI_YRes( 14 ) * 2;
}

void BmsUI_RequestAvatar( int iPlayerIndex )
{
#ifdef _MSC_VER
	CSteamID steamID;
	ISteamFriends *pFriends = steamapicontext->SteamFriends();
	if ( !pFriends || !GetPlayerSteamID( iPlayerIndex, steamID ) )
		return;

	if ( !pFriends->RequestUserInformation( steamID, false ) )
	{
		pFriends->GetMediumFriendAvatar( steamID );
		if ( BmsUI_GetAvatarSize() > 96 )
			pFriends->GetLargeFriendAvatar( steamID );
	}
#else
	ISteamFriends *pFriends = steamapicontext->SteamFriends();
	if ( !pFriends )
		return;

	player_info_t pi;
	if ( engine->GetPlayerInfo( iPlayerIndex, &pi ) && pi.friendsID && steamapicontext->SteamUtils() )
	{
		CSteamID steamID( pi.friendsID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );
		if ( !pFriends->RequestUserInformation( steamID, false ) )
		{
			pFriends->GetMediumFriendAvatar( steamID );
			if ( BmsUI_GetAvatarSize() > 96 )
				pFriends->GetLargeFriendAvatar( steamID );
		}
	}
#endif
}

int BmsUI_YRes( int value )
{
	return (int)ceil( (float)( ScreenHeight() * value ) / 1080.0f );
}

bool BmsUI_IsGameUIVisible()
{
	return enginevgui->IsGameUIVisible();
}

#line 352
bool BmsUI_IsFading()
{
#if defined( BMS_WIN32 ) && defined( CLIENT_DLL ) && defined( _M_IX86 )
	return GetClientModeNormal() && static_cast< ClientModeBlackMesaNormal * >( GetClientModeNormal() )->IsFading();
#elif defined( PLATFORM_64BITS )
	ClientModeBlackMesaNormal *pMode = GetClientModeBlackMesaNormal();
	return pMode && pMode->IsFading();
#else
#line 354
	return GetClientModeNormal() && ( (ClientModeBlackMesaFade_t *)GetClientModeNormal() )->m_bFading;
#endif
}

#line 357
void BmsUI_RequestDeveloperGroup()
{
	if ( steamapicontext && steamapicontext->SteamFriends() )
		steamapicontext->SteamFriends()->RequestClanOfficerList( BMS_DEVELOPER_GROUP );
}

bool BmsUI_IsDeveloper( int iPlayerIndex )
{
	if ( !steamapicontext || !steamapicontext->SteamFriends() || !steamapicontext->SteamUtils() )
		return false;

	player_info_t pi;
	if ( !engine->GetPlayerInfo( iPlayerIndex, &pi ) || !pi.friendsID )
		return false;

	CSteamID steamID( pi.friendsID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );
	ISteamFriends *pFriends = steamapicontext->SteamFriends();
	int nOfficers = pFriends->GetClanOfficerCount( BMS_DEVELOPER_GROUP );
	for ( int i = 0; i < nOfficers; i++ )
	{
		if ( pFriends->GetClanOfficerByIndex( BMS_DEVELOPER_GROUP, i ).GetStaticAccountKey() == steamID.GetStaticAccountKey() )
			return true;
	}

	return false;
}

Color BmsUI_FadeColor( const Color &clr )
{
	if ( BmsUI_IsFading() )
		return Color( clr.r(), clr.g(), clr.b(), clr.a() * 0.3f );
	return clr;
}

#ifdef _MSC_VER
static bool BmsUI_TryGetTeamColor( int iTeam, Color &clr )
#else
static inline bool BmsUI_TryGetTeamColor( int iTeam, Color &clr )
#endif
{
	CBM_MP_Teamplay_GameRules *pRules = ( g_pGameRules && g_pGameRules->IsTeamplay() ) ? BlackMesaMPTeamplayGameRules() : NULL;
	if ( pRules && pRules->GetTeamColor( iTeam, clr ) )
		return true;
	return false;
}

Color BmsUI_GetTeamColor( int iTeam, const Color &clrDefault )
{
	Color clrTeam;
	if ( !BmsUI_TryGetTeamColor( iTeam, clrTeam ) )
		return clrDefault;

	return Color( clrTeam.r(), clrTeam.g(), clrTeam.b(), 255 );
}

Color BmsUI_GetTeamColorKeepAlpha( const Color &clrDefault, int iTeam )
{
	Color clrTeam;
	if ( !BmsUI_TryGetTeamColor( iTeam, clrTeam ) )
		return clrDefault;

	return Color( clrTeam.r(), clrTeam.g(), clrTeam.b(), clrDefault.a() );
}

const wchar_t *BmsUI_Localize( const char *pszToken )
{
	const wchar_t *pwszText = g_pVGuiLocalize->Find( pszToken );
	return pwszText ? pwszText : L"";
}

void BmsUI_DrawText( HFont font, int x, int y, const Color &clr, const wchar_t *pText )
{
	surface()->DrawSetTextFont( font );
	surface()->DrawSetTextColor( clr );
	surface()->DrawSetTextPos( x, y );
	ISurface *pSurface = surface();
	pSurface->DrawPrintText( pText, wcslen( pText ) );
}

int BmsUI_GetTextWide( HFont font, const wchar_t *pText )
{
	int wide, tall;
	surface()->GetTextSize( font, pText, wide, tall );
	return wide;
}

void BmsUI_DrawBackground( int x, int y, int wide, int tall )
{
	surface()->DrawSetColor( g_clrBmsUIBackground );
	surface()->DrawFilledRect( x, y, x + wide, y + tall );
}

void BmsUI_DrawTitleAndText( const BmsUIStyle_t &style, int x, int y, int tall, int maxX, const char *pszTitle,
	const Color &clrTitle, const wchar_t *pwszText, const Color &clrText )
{
	wchar_t wszTitle[64];
	V_wcsncpy( wszTitle, BmsUI_Localize( pszTitle ), sizeof( wszTitle ) );
	for ( wchar_t *p = wszTitle; *p; p++ )
		*p = towupper( *p );

	int titleTall = surface()->GetFontTall( style.m_hLabelFont );
	int gap = BmsUI_YRes( 4 );
	int totalTall = titleTall + gap + surface()->GetFontTall( style.m_hNameFont );
#ifdef _MSC_VER
	int startY = y + ( tall - totalTall ) / 2;

	BmsUI_DrawText( style.m_hLabelFont, x, startY, BmsUI_FadeColor( clrTitle ), wszTitle );

	wchar_t wszText[128];
	V_wcsncpy( wszText, pwszText, sizeof( wszText ) );
	int len = wcslen( wszText );
	while ( len > 0 && x + BmsUI_GetTextWide( style.m_hNameFont, wszText ) > maxX )
	{
		wszText[--len] = 0;
	}

	BmsUI_DrawText( style.m_hNameFont, x, startY + gap + titleTall, BmsUI_FadeColor( clrText ), wszText );
#else
	y += ( tall - totalTall ) / 2;

	BmsUI_DrawText( style.m_hLabelFont, x, y, BmsUI_FadeColor( clrTitle ), wszTitle );

	wchar_t wszText[128];
	V_wcsncpy( wszText, pwszText, sizeof( wszText ) );
	int len = wcslen( wszText );
	while ( len > 0 && x + BmsUI_GetTextWide( style.m_hNameFont, wszText ) > maxX )
	{
		wszText[--len] = 0;
	}

	BmsUI_DrawText( style.m_hNameFont, x, y + titleTall + gap, BmsUI_FadeColor( clrText ), wszText );
#endif
}

void BmsUI_DrawPlayerPanel( const BmsUIStyle_t &style, CBmsPlayerAvatar &avatar, int x, int y, int wide, int tall,
	const Color &clrTitle, const char *pszTitle, int iPlayerIndex, const Color &clrText, int maxX )
{
	BmsUI_DrawBackground( x, y, wide, tall );

	int inset = BmsUI_YRes( 14 );
	int avatarSize = BmsUI_GetAvatarSize();
	int avatarX = x + inset;
	int textX;
	if ( avatar.Draw( iPlayerIndex, avatarX, y + inset, avatarSize ) )
		textX = avatarX + avatarSize + BmsUI_YRes( 18 );
	else
		textX = x + BmsUI_YRes( 26 );

	player_info_t pi;
	const char *pszName = engine->GetPlayerInfo( iPlayerIndex, &pi ) ? UTIL_SafeName( pi.name ) : "";
	wchar_t wszName[32];
	g_pVGuiLocalize->ConvertANSIToUnicode( pszName, wszName, sizeof( wszName ) );

	int right = maxX - BmsUI_YRes( 20 );
	BmsUI_DrawTitleAndText( style, textX, y, tall, right, pszTitle, clrTitle, wszName, clrText );
}

int BmsUI_GetCounterWide( const BmsUIStyle_t &style, int nValue )
{
#ifdef _MSC_VER
	ISurface *pSurface = surface();
	int iconSize = BmsUI_YRes( 32 );
	int gap = BmsUI_YRes( 4 );
	int digitWide = pSurface->GetCharacterWidth( style.m_hLargeFont, '0' );
	int nDigits = ( nValue >= 1000 ) ? 4 : 3;
	return iconSize + gap + nDigits * digitWide;
#else
	int textWide = ( ( nValue > 999 ) + 3 ) * surface()->GetCharacterWidth( style.m_hLargeFont, '0' );
	textWide += BmsUI_YRes( 4 );
	return BmsUI_YRes( 32 ) + textWide;
#endif
}

int BmsUI_DrawCounter( const BmsUIStyle_t &style, int right, int y, int nValue, int iTexture, int iTeam )
{
	Color clr = BmsUI_GetTeamColorKeepAlpha( style.m_clrOrange, iTeam );

	int iconSize = BmsUI_YRes( 32 );
	int digitWide = surface()->GetCharacterWidth( style.m_hLargeFont, '0' );
#ifdef _MSC_VER
	int nDigits = ( nValue >= 1000 ) ? 4 : 3;
	int digitsWide = nDigits * digitWide;
	int textX = right - digitsWide - iconSize - BmsUI_YRes( 4 );
#else
	int nDigits = ( nValue > 999 ) ? 4 : 3;
	int digitsWide = nDigits * digitWide;
	int iconX = right - iconSize;
	int textRight = iconX - BmsUI_YRes( 4 );
	int textX = textRight - digitsWide;
#endif
	int textY = y - surface()->GetFontTall( style.m_hLargeFont ) / 2;

	surface()->DrawSetTextFont( style.m_hLargeFont );
	if ( BmsUI_IsFading() )
	{
		surface()->DrawSetTextColor( BmsUI_GetTeamColorKeepAlpha( style.m_clrOrangeDark, iTeam ) );
		for ( int i = 0; i < nDigits; i++ )
		{
			surface()->DrawSetTextPos( textX + i * digitWide, textY );
			surface()->DrawUnicodeChar( L'0' );
		}
	}

	wchar_t wszValue[16];
	V_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%d", nValue );
#ifdef _MSC_VER
	{
		int valueWide, valueTall;
		surface()->GetTextSize( style.m_hLargeFont, wszValue, valueWide, valueTall );
		BmsUI_DrawText( style.m_hLargeFont, textX + digitsWide - valueWide, textY, clr, wszValue );
	}

	if ( iTexture != -1 )
	{
		int iconX = right - iconSize;
		int iconY = y - iconSize / 2;
		surface()->DrawSetTexture( iTexture );
		surface()->DrawSetColor( clr );
		surface()->DrawTexturedRect( iconX, iconY, iconX + iconSize, iconY + iconSize );
	}
#else
	int valueWide = BmsUI_GetTextWide( style.m_hLargeFont, wszValue );
	BmsUI_DrawText( style.m_hLargeFont, textRight - valueWide, textY, clr, wszValue );

	if ( iTexture != -1 )
	{
		int iconY = y - iconSize / 2;
		surface()->DrawSetTexture( iTexture );
		surface()->DrawSetColor( clr );
		surface()->DrawTexturedRect( iconX, iconY, right, iconY + iconSize );
	}
#endif

	return right - textX;
}

template < int N >
static
#ifdef _MSC_VER
__declspec(noinline)
#endif
wchar_t FindGlyph( const BmsGlyph_t ( &glyphs )[N], const char *pszName )
{
	for ( int i = 0; i < N; i++ )
	{
		if ( !V_stricmp( glyphs[i].m_pszName, pszName ) )
			return glyphs[i].m_nGlyph;
	}
	return 0;
}

wchar_t BmsUI_GetKeyGlyph( const char *pszKey )
{
	if ( !pszKey || !*pszKey )
		return 0;

	wchar_t nGlyph = FindGlyph( s_KeyGlyphs, pszKey );
	if ( nGlyph )
		return nGlyph;

	if ( !pszKey[1] )
	{
		char c = toupper( *pszKey );
		if ( ( c >= '0' && c <= '9' ) || ( c >= 'A' && c <= 'Z' ) )
			return c + 0xfee0;
	}

	return 0;
}

static const char *GetOriginButtonName( EInputActionOrigin origin )
{
	switch ( origin )
	{
	case k_EInputActionOrigin_Switch_A: return "A_BUTTON";
	case k_EInputActionOrigin_Switch_B: return "B_BUTTON";
	case k_EInputActionOrigin_Switch_X: return "X_BUTTON";
	case k_EInputActionOrigin_Switch_Y: return "Y_BUTTON";
	default: break;
	}

	EInputActionOrigin xboxOrigin = origin;
	if ( origin < k_EInputActionOrigin_XBoxOne_A || origin >= (EInputActionOrigin)( k_EInputActionOrigin_XBoxOne_Reserved10 + 1 ) )
	{
		ISteamInput *pSteamInput = SteamInput();
		xboxOrigin = pSteamInput ? pSteamInput->TranslateActionOrigin( k_ESteamInputType_XBoxOneController, origin ) : k_EInputActionOrigin_None;
	}

	switch ( xboxOrigin )
	{
	case k_EInputActionOrigin_XBoxOne_A:					return "A_BUTTON";
	case k_EInputActionOrigin_XBoxOne_B:					return "B_BUTTON";
	case k_EInputActionOrigin_XBoxOne_X:					return "X_BUTTON";
	case k_EInputActionOrigin_XBoxOne_Y:					return "Y_BUTTON";
	case k_EInputActionOrigin_XBoxOne_LeftBumper:			return "L_SHOULDER";
	case k_EInputActionOrigin_XBoxOne_RightBumper:			return "R_SHOULDER";
	case k_EInputActionOrigin_XBoxOne_Menu:					return "START";
	case k_EInputActionOrigin_XBoxOne_View:					return "BACK";
	case k_EInputActionOrigin_XBoxOne_LeftTrigger_Pull:
	case k_EInputActionOrigin_XBoxOne_LeftTrigger_Click:	return "L_TRIGGER";
	case k_EInputActionOrigin_XBoxOne_RightTrigger_Pull:
	case k_EInputActionOrigin_XBoxOne_RightTrigger_Click:	return "R_TRIGGER";
	case k_EInputActionOrigin_XBoxOne_LeftStick_Move:		return "LSTICK";
	case k_EInputActionOrigin_XBoxOne_LeftStick_Click:		return "STICK1";
	case k_EInputActionOrigin_XBoxOne_LeftStick_DPadNorth:	return "S1_UP";
	case k_EInputActionOrigin_XBoxOne_LeftStick_DPadSouth:	return "S1_DOWN";
	case k_EInputActionOrigin_XBoxOne_LeftStick_DPadWest:	return "S1_LEFT";
	case k_EInputActionOrigin_XBoxOne_LeftStick_DPadEast:	return "S1_RIGHT";
	case k_EInputActionOrigin_XBoxOne_RightStick_Move:		return "RSTICK";
	case k_EInputActionOrigin_XBoxOne_RightStick_Click:		return "STICK2";
	case k_EInputActionOrigin_XBoxOne_RightStick_DPadNorth:	return "S2_UP";
	case k_EInputActionOrigin_XBoxOne_RightStick_DPadSouth:	return "S2_DOWN";
	case k_EInputActionOrigin_XBoxOne_RightStick_DPadWest:	return "S2_LEFT";
	case k_EInputActionOrigin_XBoxOne_RightStick_DPadEast:	return "S2_RIGHT";
	case k_EInputActionOrigin_XBoxOne_DPad_North:			return "POV_UP";
	case k_EInputActionOrigin_XBoxOne_DPad_South:			return "POV_DOWN";
	case k_EInputActionOrigin_XBoxOne_DPad_West:			return "POV_LEFT";
	case k_EInputActionOrigin_XBoxOne_DPad_East:			return "POV_RIGHT";
	case k_EInputActionOrigin_XBoxOne_DPad_Move:			return "DPAD";
	default:
		return NULL;
	}
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
int GetControllerFamily( EInputActionOrigin origin )
{
	if ( origin >= BMS_INPUT_ORIGIN_STEAMDECK_FIRST )
		return 4;
	if ( origin >= k_EInputActionOrigin_PS5_X )
		return 2;
	if ( origin >= k_EInputActionOrigin_Switch_A )
		return 3;
	if ( origin >= k_EInputActionOrigin_XBoxOne_A )
		return 0;
	return origin >= k_EInputActionOrigin_PS4_X ? 1 : 0;
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
int FindGlyphForFamily( int nFamily, const char *pszName )
{
	wchar_t nGlyph = 0;
	switch ( nFamily )
	{
	case 2:
		nGlyph = FindGlyph( s_PS5Glyphs, pszName );
		if ( !nGlyph )
			nGlyph = FindGlyph( s_PSGlyphs, pszName );
		break;
	case 1:
		nGlyph = FindGlyph( s_PSGlyphs, pszName );
		break;
	case 3:
		nGlyph = FindGlyph( s_SwitchGlyphs, pszName );
		break;
	case 4:
		nGlyph = FindGlyph( s_SteamDeckGlyphs, pszName );
		break;
	default:
		break;
	}
	if ( nGlyph )
		return nGlyph;

#ifdef _MSC_VER
	for ( int i = 0; i < (int)ARRAYSIZE( s_XboxGlyphs ); i++ )
	{
		if ( !V_stricmp( s_XboxGlyphs[i].m_pszName, pszName ) )
			return s_XboxGlyphs[i].m_nGlyph;
	}
	return 0;
#else
	return FindGlyph( s_XboxGlyphs, pszName );
#endif
}

wchar_t BmsUI_GetControllerGlyph( EInputActionOrigin origin )
{
	if ( origin != k_EInputActionOrigin_None )
	{
		const char *pszName = GetOriginButtonName( origin );
		return pszName ? (wchar_t)FindGlyphForFamily( GetControllerFamily( origin ), pszName ) : 0;
	}
	return 0;
}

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

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

Color g_clrBmsUIOrange( 255, 176, 0, 255 );
Color g_clrBmsUIWhite( 255, 255, 255, 255 );
Color g_clrBmsUIBackground( 0, 0, 0, 110 );

#define BMS_DEVELOPER_GROUP		CSteamID( 13916, k_EUniversePublic, k_EAccountTypeClan )

// Steam SDK 1.53's k_EInputActionOrigin_SteamDeck_A; our isteaminput.h ends at the PS5 origins
#define BMS_INPUT_ORIGIN_STEAMDECK_FIRST	( (EInputActionOrigin)333 )

extern IClientMode *GetClientModeNormal();

// Layout stand-in for ClientModeBlackMesaNormal (TU 200, bms-ccl-hud) until that class exists
struct ClientModeBlackMesaFade_t
{
	byte	m_pad[0x824];
	bool	m_bFading;
};

struct BmsGlyph_t
{
	const char	*m_pszName;
	int			m_nGlyph;
};

static BmsGlyph_t s_SteamDeckGlyphs[] =
{
	{ "L_SHOULDER", 0x21b0 },
	{ "R_SHOULDER", 0x21b1 },
	{ "L_TRIGGER", 0x21b2 },
	{ "R_TRIGGER", 0x21b3 },
};

static BmsGlyph_t s_SwitchGlyphs[] =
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

static BmsGlyph_t s_PS5Glyphs[] =
{
	{ "BACK", 0x2206 },
	{ "START", 0x2208 },
};

static BmsGlyph_t s_PSGlyphs[] =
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

static BmsGlyph_t s_XboxGlyphs[] =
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

static BmsGlyph_t s_KeyGlyphs[] =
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

bool CBmsPlayerAvatar::Draw( int iPlayerIndex, int x, int y, int size )
{
	player_info_t pi;
	if ( !engine->GetPlayerInfo( iPlayerIndex, &pi ) || !pi.friendsID )
		return false;

	if ( !steamapicontext->SteamUtils() )
		return false;

	CSteamID steamID( pi.friendsID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );
	if ( m_SteamID != steamID )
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

	if ( BmsUI_IsFading() )
		return pImage->IsValid();

	if ( pImage != m_pLargeAvatar && bLarge )
		m_pLargeAvatar->Paint();

	pImage->SetAvatarSize( size, size );
	pImage->SetPos( x, y );
	pImage->Paint();

	return pImage->IsValid();
}

void BmsUI_RequestAvatar( int iPlayerIndex )
{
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
			if ( BmsUI_YRes( 100 ) - BmsUI_YRes( 14 ) * 2 > 96 )
				pFriends->GetLargeFriendAvatar( steamID );
		}
	}
}

int BmsUI_YRes( int value )
{
	float flValue = (float)( ScreenHeight() * value ) / 1080.0f;
	int iValue = (int)flValue;
	if ( flValue > iValue )
		iValue++;
	return iValue;
}

bool BmsUI_IsGameUIVisible()
{
	return enginevgui->IsGameUIVisible();
}

bool BmsUI_IsFading()
{
	if ( !GetClientModeNormal() )
		return false;
	return ( (ClientModeBlackMesaFade_t *)GetClientModeNormal() )->m_bFading;
}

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
	if ( !engine->GetPlayerInfo( iPlayerIndex, &pi ) )
		return false;

	if ( !pi.friendsID )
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

Color BmsUI_GetTeamColor( int iTeam, const Color &clrDefault )
{
	Color clrTeam;
	if ( !g_pGameRules || !g_pGameRules->IsTeamplay() )
		return clrDefault;

	CBM_MP_Teamplay_GameRules *pRules = BlackMesaMPTeamplayGameRules();
	if ( !pRules || !pRules->GetTeamColor( iTeam, clrTeam ) )
		return clrDefault;

	return Color( clrTeam.r(), clrTeam.g(), clrTeam.b(), 255 );
}

Color BmsUI_GetTeamColorKeepAlpha( const Color &clrDefault, int iTeam )
{
	Color clrTeam;
	if ( !g_pGameRules || !g_pGameRules->IsTeamplay() )
		return clrDefault;

	CBM_MP_Teamplay_GameRules *pRules = BlackMesaMPTeamplayGameRules();
	if ( !pRules || !pRules->GetTeamColor( iTeam, clrTeam ) )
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
	surface()->DrawPrintText( pText, wcslen( pText ) );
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
	int textTall = surface()->GetFontTall( style.m_hNameFont );
	y += ( tall - ( textTall + titleTall + gap ) ) / 2;

	BmsUI_DrawText( style.m_hLabelFont, x, y, BmsUI_FadeColor( clrTitle ), wszTitle );

	wchar_t wszText[128];
	V_wcsncpy( wszText, pwszText, sizeof( wszText ) );
	for ( int len = wcslen( wszText ); len > 0; )
	{
		if ( x + BmsUI_GetTextWide( style.m_hNameFont, wszText ) <= maxX )
			break;
		wszText[--len] = 0;
	}

	BmsUI_DrawText( style.m_hNameFont, x, y + titleTall + gap, BmsUI_FadeColor( clrText ), wszText );
}

void BmsUI_DrawPlayerPanel( const BmsUIStyle_t &style, CBmsPlayerAvatar &avatar, int x, int y, int wide, int tall,
	const Color &clrTitle, const char *pszTitle, int iPlayerIndex, const Color &clrText, int maxX )
{
	BmsUI_DrawBackground( x, y, wide, tall );

	int inset = BmsUI_YRes( 14 );
	int avatarSize = BmsUI_YRes( 100 ) - BmsUI_YRes( 14 ) * 2;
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
	int textWide = ( ( nValue > 999 ) + 3 ) * surface()->GetCharacterWidth( style.m_hLargeFont, '0' );
	textWide += BmsUI_YRes( 4 );
	return BmsUI_YRes( 32 ) + textWide;
}

int BmsUI_DrawCounter( const BmsUIStyle_t &style, int right, int y, int nValue, int iTexture, int iTeam )
{
	Color clr = BmsUI_GetTeamColorKeepAlpha( style.m_clrOrange, iTeam );
	int iconSize = BmsUI_YRes( 32 );
	int digitWide = surface()->GetCharacterWidth( style.m_hLargeFont, '0' );
	int nDigits = ( nValue > 999 ) ? 4 : 3;
	int iconX = right - iconSize;
	int textRight = iconX - BmsUI_YRes( 4 );
	int textX = textRight - nDigits * digitWide;
	int textY = y - surface()->GetFontTall( style.m_hLargeFont ) / 2;

	surface()->DrawSetTextFont( style.m_hLargeFont );
	if ( BmsUI_IsFading() )
	{
		surface()->DrawSetTextColor( BmsUI_GetTeamColorKeepAlpha( style.m_clrOrangeDark, iTeam ) );
		int digitX = textX;
		for ( int i = 0; i < nDigits; i++ )
		{
			surface()->DrawSetTextPos( digitX, textY );
			surface()->DrawUnicodeChar( L'0' );
			digitX += digitWide;
		}
	}

	wchar_t wszValue[16];
	V_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%d", nValue );
	int valueWide, valueTall;
	surface()->GetTextSize( style.m_hLargeFont, wszValue, valueWide, valueTall );
	surface()->DrawSetTextFont( style.m_hLargeFont );
	surface()->DrawSetTextColor( clr );
	surface()->DrawSetTextPos( textRight - valueWide, textY );
	surface()->DrawPrintText( wszValue, wcslen( wszValue ) );

	if ( iTexture != -1 )
	{
		int iconY = y - iconSize / 2;
		surface()->DrawSetTexture( iTexture );
		surface()->DrawSetColor( clr );
		surface()->DrawTexturedRect( iconX, iconY, right, iconY + iconSize );
	}

	return right - textX;
}

wchar_t BmsUI_GetKeyGlyph( const char *pszKey )
{
	if ( !pszKey || !*pszKey )
		return 0;

	for ( int i = 0; i < ARRAYSIZE( s_KeyGlyphs ); i++ )
	{
		if ( !V_stricmp( s_KeyGlyphs[i].m_pszName, pszKey ) )
		{
			if ( s_KeyGlyphs[i].m_nGlyph )
				return s_KeyGlyphs[i].m_nGlyph;
			break;
		}
	}

	if ( !pszKey[1] )
	{
		char c = toupper( *pszKey );
		if ( ( c >= '0' && c <= '9' ) || ( c >= 'A' && c <= 'Z' ) )
			return c + 0xfee0;
	}

	return 0;
}

static int FindGlyph( const BmsGlyph_t *pGlyphs, int nGlyphs, const char *pszName )
{
	for ( int i = 0; i < nGlyphs; i++ )
	{
		if ( !V_stricmp( pGlyphs[i].m_pszName, pszName ) )
			return pGlyphs[i].m_nGlyph;
	}
	return 0;
}

wchar_t BmsUI_GetControllerGlyph( EInputActionOrigin origin )
{
	if ( origin == k_EInputActionOrigin_None )
		return 0;

	const char *pszName;
	switch ( origin )
	{
	case k_EInputActionOrigin_Switch_A:
		pszName = "A_BUTTON";
		break;
	case k_EInputActionOrigin_Switch_B:
		pszName = "B_BUTTON";
		break;
	case k_EInputActionOrigin_Switch_X:
		pszName = "X_BUTTON";
		break;
	case k_EInputActionOrigin_Switch_Y:
		pszName = "Y_BUTTON";
		break;
	default:
		{
			EInputActionOrigin xboxOrigin = origin;
			if ( origin < k_EInputActionOrigin_XBoxOne_A || origin > k_EInputActionOrigin_XBoxOne_Reserved10 )
			{
				if ( !SteamInput() )
					return 0;
				xboxOrigin = SteamInput()->TranslateActionOrigin( k_ESteamInputType_XBoxOneController, origin );
			}

			switch ( xboxOrigin )
			{
			case k_EInputActionOrigin_XBoxOne_A:				pszName = "A_BUTTON"; break;
			case k_EInputActionOrigin_XBoxOne_B:				pszName = "B_BUTTON"; break;
			case k_EInputActionOrigin_XBoxOne_X:				pszName = "X_BUTTON"; break;
			case k_EInputActionOrigin_XBoxOne_Y:				pszName = "Y_BUTTON"; break;
			case k_EInputActionOrigin_XBoxOne_LeftBumper:		pszName = "L_SHOULDER"; break;
			case k_EInputActionOrigin_XBoxOne_RightBumper:		pszName = "R_SHOULDER"; break;
			case k_EInputActionOrigin_XBoxOne_Menu:				pszName = "START"; break;
			case k_EInputActionOrigin_XBoxOne_View:				pszName = "BACK"; break;
			case k_EInputActionOrigin_XBoxOne_LeftTrigger_Pull:
			case k_EInputActionOrigin_XBoxOne_LeftTrigger_Click:	pszName = "L_TRIGGER"; break;
			case k_EInputActionOrigin_XBoxOne_RightTrigger_Pull:
			case k_EInputActionOrigin_XBoxOne_RightTrigger_Click:	pszName = "R_TRIGGER"; break;
			case k_EInputActionOrigin_XBoxOne_LeftStick_Move:	pszName = "LSTICK"; break;
			case k_EInputActionOrigin_XBoxOne_LeftStick_Click:	pszName = "STICK1"; break;
			case k_EInputActionOrigin_XBoxOne_LeftStick_DPadNorth:	pszName = "S1_UP"; break;
			case k_EInputActionOrigin_XBoxOne_LeftStick_DPadSouth:	pszName = "S1_DOWN"; break;
			case k_EInputActionOrigin_XBoxOne_LeftStick_DPadWest:	pszName = "S1_LEFT"; break;
			case k_EInputActionOrigin_XBoxOne_LeftStick_DPadEast:	pszName = "S1_RIGHT"; break;
			case k_EInputActionOrigin_XBoxOne_RightStick_Move:	pszName = "RSTICK"; break;
			case k_EInputActionOrigin_XBoxOne_RightStick_Click:	pszName = "STICK2"; break;
			case k_EInputActionOrigin_XBoxOne_RightStick_DPadNorth:	pszName = "S2_UP"; break;
			case k_EInputActionOrigin_XBoxOne_RightStick_DPadSouth:	pszName = "S2_DOWN"; break;
			case k_EInputActionOrigin_XBoxOne_RightStick_DPadWest:	pszName = "S2_LEFT"; break;
			case k_EInputActionOrigin_XBoxOne_RightStick_DPadEast:	pszName = "S2_RIGHT"; break;
			case k_EInputActionOrigin_XBoxOne_DPad_North:		pszName = "POV_UP"; break;
			case k_EInputActionOrigin_XBoxOne_DPad_South:		pszName = "POV_DOWN"; break;
			case k_EInputActionOrigin_XBoxOne_DPad_West:		pszName = "POV_LEFT"; break;
			case k_EInputActionOrigin_XBoxOne_DPad_East:		pszName = "POV_RIGHT"; break;
			case k_EInputActionOrigin_XBoxOne_DPad_Move:		pszName = "DPAD"; break;
			default:
				return 0;
			}
		}
		break;
	}

	int nGlyph = 0;
	if ( origin >= BMS_INPUT_ORIGIN_STEAMDECK_FIRST )
		nGlyph = FindGlyph( s_SteamDeckGlyphs, ARRAYSIZE( s_SteamDeckGlyphs ), pszName );
	else if ( origin >= k_EInputActionOrigin_PS5_X )
	{
		if ( !V_stricmp( "BACK", pszName ) )
			nGlyph = s_PS5Glyphs[0].m_nGlyph;
		else if ( !V_stricmp( "START", pszName ) )
			nGlyph = s_PS5Glyphs[1].m_nGlyph;
		if ( !nGlyph )
			nGlyph = FindGlyph( s_PSGlyphs, ARRAYSIZE( s_PSGlyphs ), pszName );
	}
	else if ( origin >= k_EInputActionOrigin_Switch_A )
		nGlyph = FindGlyph( s_SwitchGlyphs, ARRAYSIZE( s_SwitchGlyphs ), pszName );
	else if ( origin >= k_EInputActionOrigin_PS4_X && origin < k_EInputActionOrigin_XBoxOne_A )
		nGlyph = FindGlyph( s_PSGlyphs, ARRAYSIZE( s_PSGlyphs ), pszName );

	if ( nGlyph )
		return nGlyph;

	return FindGlyph( s_XboxGlyphs, ARRAYSIZE( s_XboxGlyphs ), pszName );
}

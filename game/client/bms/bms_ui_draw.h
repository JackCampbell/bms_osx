//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa multiplayer panel drawing helpers (spectator, target ID, scoreboard).
//			Defined in init_0283.cpp; names are ours.
//
//=============================================================================//

#ifndef BMS_UI_DRAW_H
#define BMS_UI_DRAW_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_ui_helpers.h"
#include "Color.h"
#include "steam/steamclientpublic.h"
#include "steam/isteaminput.h"

class CAvatarImage;

namespace vgui
{
	class IScheme;
}

extern const Color g_clrBmsUIOrange;
extern const Color g_clrBmsUIWhite;
extern const Color g_clrBmsUIBackground;

// Fonts and colours of the multiplayer info panels
struct BmsUIStyle_t
{
	void ApplySchemeSettings( vgui::IScheme *pScheme );

	vgui::HFont		m_hLabelFont;
	vgui::HFont		m_hNameFont;
	vgui::HFont		m_hLargeFont;
	Color			m_clrOrange;
	Color			m_clrOrangeDark;
};

// A player's Steam avatar, medium size with a large one fetched on demand
class CBmsPlayerAvatar
{
public:
	CBmsPlayerAvatar();
	~CBmsPlayerAvatar();

	bool Draw( int iPlayerIndex, int x, int y, int size );

	CAvatarImage	*m_pAvatar;
	CAvatarImage	*m_pLargeAvatar;
	CSteamID		m_SteamID;
	bool			m_bLargeAvatarSet;
};

void BmsUI_RequestAvatar( int iPlayerIndex );
bool BmsUI_IsGameUIVisible();
Color BmsUI_FadeColor( const Color &clr );
Color BmsUI_GetTeamColor( int iTeam, const Color &clrDefault );
Color BmsUI_GetTeamColorKeepAlpha( const Color &clrDefault, int iTeam );
const wchar_t *BmsUI_Localize( const char *pszToken );
void BmsUI_DrawBackground( int x, int y, int wide, int tall );
void BmsUI_DrawTitleAndText( const BmsUIStyle_t &style, int x, int y, int tall, int maxX, const char *pszTitle,
	const Color &clrTitle, const wchar_t *pwszText, const Color &clrText );
void BmsUI_DrawPlayerPanel( const BmsUIStyle_t &style, CBmsPlayerAvatar &avatar, int x, int y, int wide, int tall,
	const Color &clrTitle, const char *pszTitle, int iPlayerIndex, const Color &clrText, int maxX );
int BmsUI_GetCounterWide( const BmsUIStyle_t &style, int nValue );
int BmsUI_DrawCounter( const BmsUIStyle_t &style, int right, int y, int nValue, int iTexture, int iTeam );
wchar_t BmsUI_GetKeyGlyph( const char *pszKey );
wchar_t BmsUI_GetControllerGlyph( EInputActionOrigin origin );

#endif // BMS_UI_DRAW_H

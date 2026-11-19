//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa vgui drawing helpers. Defined in the TU after the scoreboard
//			(init_0283.cpp, ccl-world-a lane: retail 0x41ead0, 0x41eb40, 0x41eb80, 0x41ebd0,
//			0x41edb0, 0x41f060, 0x41f0f0); names are ours.
//
//=============================================================================//

#ifndef BMS_UI_HELPERS_H
#define BMS_UI_HELPERS_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui/VGUI.h"

class Color;

// ScreenHeight() * value / 480, rounded up
int BmsUI_YRes( int value );
// true while the client mode's fade flag (+0x824) is set
bool BmsUI_IsFading();
// the color with its alpha scaled while BmsUI_IsFading()
Color BmsUI_FadeColor( const Color &clr );
// the team's colour from the teamplay game rules, else clrDefault
Color BmsUI_GetTeamColor( int iTeam, const Color &clrDefault );
// asks Steam for the Crowbar Collective group (developer icons)
void BmsUI_RequestDeveloperGroup();
bool BmsUI_IsDeveloper( int iPlayerIndex );
void BmsUI_DrawText( vgui::HFont font, int x, int y, const Color &clr, const wchar_t *pText );
int BmsUI_GetTextWide( vgui::HFont font, const wchar_t *pText );

#endif // BMS_UI_HELPERS_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa vgui drawing helpers. Defined in init_0283.cpp.
//
//=============================================================================//

#ifndef BMS_UI_HELPERS_H
#define BMS_UI_HELPERS_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui/VGUI.h"

class Color;

// ScreenHeight() * value / 1080, rounded up. Not the 480 line units of .res files and YRES().
int BmsUI_YRes( int value );
// true during the extra pass that draws the HUD into _rt_Hud for its glow and scanlines (hud_post), see
// CBlackMesaViewRender::RenderHudPostProcessing(). The normal pass follows in the same frame.
bool BmsUI_IsFading();
// the colour with 30% of its alpha while BmsUI_IsFading()
Color BmsUI_FadeColor( const Color &clr );
// the team's colour from the teamplay game rules, else clrDefault
Color BmsUI_GetTeamColor( int iTeam, const Color &clrDefault );
// asks Steam for the Crowbar Collective group (developer icons)
void BmsUI_RequestDeveloperGroup();
bool BmsUI_IsDeveloper( int iPlayerIndex );
void BmsUI_DrawText( vgui::HFont font, int x, int y, const Color &clr, const wchar_t *pText );
int BmsUI_GetTextWide( vgui::HFont font, const wchar_t *pText );

#endif // BMS_UI_HELPERS_H

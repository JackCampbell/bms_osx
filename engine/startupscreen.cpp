//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar's startup screen (resource/startup_screen.res), drawn by
//          CVideoMode_Common::DrawStartupGraphic before the classic startup image.
//
//=============================================================================//

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Retail engine.so 0x4df300-0x4e1530 (seven functions, the main one at 0x4e0040) is not
// reconstructed yet; returning false keeps the classic startup image.
bool StartupScreen_Draw( int nWidth, int nHeight )
{
	return false;
}

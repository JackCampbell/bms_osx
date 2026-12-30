//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's input object. The game uses CInput directly.
//
//=============================================================================//

#include "cbase.h"
#include "input.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CInput g_Input;
::IInput *input = &g_Input;

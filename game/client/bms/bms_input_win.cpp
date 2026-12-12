#include "cbase.h"
#include "input.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// The Win32 BMS client uses CInput directly, including its Steam Input methods.
static CInput g_Input;
::IInput *input = &g_Input;

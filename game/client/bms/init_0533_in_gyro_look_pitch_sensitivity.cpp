//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's Steam Input support in CInput (joystick and gyro look).
//
//=============================================================================//

#include "cbase.h"
#include "input.h"
#include "inputsystem/iinputsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar in_joy_look_yaw_sensitivity( "in_joy_look_yaw_sensitivity", "0.80", FCVAR_ARCHIVE, "Joystick look yaw sensitivity." );
ConVar in_joy_look_pitch_sensitivity( "in_joy_look_pitch_sensitivity", "0.80", FCVAR_ARCHIVE, "Joystick look pitch sensitivity." );
ConVar in_gyro_look_yaw_sensitivity( "in_gyro_look_yaw_sensitivity", "0.85", FCVAR_ARCHIVE, "Gyro look yaw sensitivity." );
ConVar in_gyro_look_pitch_sensitivity( "in_gyro_look_pitch_sensitivity", "0.85", FCVAR_ARCHIVE, "Gyro look pitch sensitivity." );

struct ControllerDigitalActionToCommand
{
	const char *action;
	const char *cmd;
	int handle;
};

// Map action names to commands; the handles are filled in by InitializeSteamControllerGameActionSets.
static ControllerDigitalActionToCommand g_ControllerDigitalGameActions[] =
{
	{ "attack", "+attack", -1 },
	{ "attack2", "+attack2", -1 },
	{ "duck", "+duck", -1 },
	{ "jump", "+jump", -1 },
	{ "reload", "+reload", -1 },
	{ "sprint", "+speed", -1 },
	{ "use", "+use", -1 },
	{ "zoom", "+zoom", -1 },
	{ "quicktripmine", "+quicktripmine", -1 },
	{ "quickfrag", "+quickfrag", -1 },
	{ "flashlight", "impulse 100", -1 },
	{ "invprev", "invprev", -1 },
	{ "invnext", "invnext", -1 },
	{ "menu", "gameui_activate", -1 },
	{ "quicksave", "save quick", -1 },
	{ "quickload", "load quick", -1 },
	{ "gordon", "use weapon_crowbar", -1 },
	{ "spec_next", "spec_next", -1 },
	{ "spec_prev", "spec_prev", -1 },
	{ "spec_mode", "spec_mode", -1 },
	{ "chooseteam", "chooseteam", -1 },
	{ "showscores", "+showscores", -1 },
};

struct ControllerDigitalActionState
{
	bool bState;
	int nUnknown;
};

static ControllerDigitalActionState g_ControllerDigitalActionState[ARRAYSIZE( g_ControllerDigitalGameActions )];

static int g_ControllerMoveHandle = -1;
static int g_ControllerCameraHandle = -1;
static int g_ControllerJoystickCameraHandle = -1;

bool CInput::InitializeSteamControllerGameActionSets()
{
	bool bResult = inputsystem->IsSteamInputAvailable();
	if ( bResult )
	{
		V_memset( g_ControllerDigitalActionState, 0, sizeof( g_ControllerDigitalActionState ) );

		bool bGotHandle = true;
		for ( int i = 0; i < ARRAYSIZE( g_ControllerDigitalGameActions ); ++i )
		{
			int handle = inputsystem->RegisterDigitalAction( g_ControllerDigitalGameActions[i].action );
			if ( handle == -1 )
				bGotHandle = false;
			else
				g_ControllerDigitalGameActions[i].handle = handle;
		}

		g_ControllerMoveHandle = inputsystem->RegisterAnalogAction( "Move" );
		if ( g_ControllerMoveHandle == -1 )
			bGotHandle = false;

		g_ControllerCameraHandle = inputsystem->RegisterAnalogAction( "Camera" );
		if ( g_ControllerCameraHandle == -1 )
			bGotHandle = false;

		g_ControllerJoystickCameraHandle = inputsystem->RegisterAnalogAction( "JoystickCamera" );
		if ( g_ControllerJoystickCameraHandle == -1 )
			bGotHandle = false;

		if ( bGotHandle )
			m_PreferredGameActionSet = GAME_ACTION_SET_MENUCONTROLS;
		else
			bResult = false;
	}

	return bResult;
}

void CInput::SetPreferredGameActionSet( GameActionSet_t action_set )
{
	if ( m_PreferredGameActionSet != action_set )
	{
		m_PreferredGameActionSet = action_set;
		inputsystem->ActivateSteamControllerActionSet( m_PreferredGameActionSet );
	}
}

GameActionSet_t CInput::GetPreferredGameActionSet()
{
	return m_PreferredGameActionSet;
}

void CInput::SetGameActionSetFlags( GameActionSetFlags_t action_set_flags )
{
	m_GameActionSetFlags = action_set_flags;
}

bool CInput::IsSteamControllerActive()
{
	return m_bSteamControllerGameActionsInitialized && inputsystem->IsSteamControllerConnected();
}

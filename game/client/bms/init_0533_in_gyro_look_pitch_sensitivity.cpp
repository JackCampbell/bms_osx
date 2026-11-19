//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's Steam Input support in CInput (joystick and gyro look).
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar in_joy_look_yaw_sensitivity( "in_joy_look_yaw_sensitivity", "0.80", FCVAR_ARCHIVE, "Joystick look yaw sensitivity." );
ConVar in_joy_look_pitch_sensitivity( "in_joy_look_pitch_sensitivity", "0.80", FCVAR_ARCHIVE, "Joystick look pitch sensitivity." );
ConVar in_gyro_look_yaw_sensitivity( "in_gyro_look_yaw_sensitivity", "0.85", FCVAR_ARCHIVE, "Gyro look yaw sensitivity." );
ConVar in_gyro_look_pitch_sensitivity( "in_gyro_look_pitch_sensitivity", "0.85", FCVAR_ARCHIVE, "Gyro look pitch sensitivity." );

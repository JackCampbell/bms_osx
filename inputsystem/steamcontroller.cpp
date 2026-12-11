//=========== Copyright Valve Corporation, All rights reserved. ===============//
//
// Purpose: Native Steam Controller Interface
//=============================================================================//
#include "inputsystem.h"
#include "key_translation.h"
#include "filesystem.h"
#include "steam/isteamcontroller.h"
#include "tier0/icommandline.h"
#include "math.h"

#ifndef UINT64_MAX
const uint64 UINT64_MAX = 0xffffffffffffffff;
#endif

#if !defined( NO_STEAM )
#include "steam/steam_api.h"
#endif //NO_STEAM

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

#define STEAMPAD_MAX_ANALOGSAMPLE_GYRO		32768
#define STEAMPAD_MAX_ANALOGSAMPLE_TRIGGER	32768
#define STEAMPAD_MAX_ANALOGSAMPLE_LEFT		32768
#define STEAMPAD_MAX_ANALOGSAMPLE_RIGHT		32767
#define STEAMPAD_MAX_ANALOGSAMPLE_DOWN		32768
#define STEAMPAD_MAX_ANALOGSAMPLE_UP		32767
#define STEAMPAD_MAX_ANALOGSAMPLE_MAX		32768

#define STEAMPAD_ANALOG_TRIGGER_THRESHOLD	( ( int )( STEAMPAD_MAX_ANALOGSAMPLE_TRIGGER * 0.5f ) )
#define STEAMPAD_ANALOG_PAD_THRESHOLD		( ( int )( STEAMPAD_MAX_ANALOGSAMPLE_MAX * 0.25f ) )
#define STEAMPAD_ANALOG_GYRO_THRESHOLD		( ( int ) ( STEAMPAD_MAX_ANALOGSAMPLE_GYRO * 0.3f ) )

static const int s_nSteamPadDeadZoneTable[] =
{
	STEAMPAD_ANALOG_PAD_THRESHOLD,		// LEFTPAD_AXIS_X
	STEAMPAD_ANALOG_PAD_THRESHOLD,		// LEFTPAD_AXIS_Y
	STEAMPAD_ANALOG_PAD_THRESHOLD,		// RIGHTPAD_AXIS_X
	STEAMPAD_ANALOG_PAD_THRESHOLD,		// RIGHTPAD_AXIS_Y
	STEAMPAD_ANALOG_TRIGGER_THRESHOLD,  //LEFT_TRIGGER_AXIS
	STEAMPAD_ANALOG_TRIGGER_THRESHOLD,  //RIGHT_TRIGGER_AXIS
	STEAMPAD_ANALOG_GYRO_THRESHOLD,		//GYRO_AXIS_PITCH
	STEAMPAD_ANALOG_GYRO_THRESHOLD,		//GYRO_AXIS_ROLL
	STEAMPAD_ANALOG_GYRO_THRESHOLD,		//GYRO_AXIS_YAW
};

// Menu actions of the action manifest and the keys they press
#if defined( _MSC_VER ) && defined( _M_IX86 )
static CInputSystem::DigitalAction_t s_DigitalMenuActions[] =
#else
static const CInputSystem::DigitalAction_t s_DigitalMenuActions[] =
#endif
{
	{ "menu_up", STEAMCONTROLLER_DPAD_UP },
	{ "menu_down", STEAMCONTROLLER_DPAD_DOWN },
	{ "menu_left", STEAMCONTROLLER_DPAD_LEFT },
	{ "menu_right", STEAMCONTROLLER_DPAD_RIGHT },
	{ "menu_cancel", STEAMCONTROLLER_B },
	{ "menu_select", STEAMCONTROLLER_A },
	{ "menu_lb", STEAMCONTROLLER_F1 },
	{ "menu_rb", STEAMCONTROLLER_F2 },
	{ "menu_x", STEAMCONTROLLER_X },
	{ "menu_y", STEAMCONTROLLER_Y },
	{ "menu_view", STEAMCONTROLLER_SELECT },
	{ "menu_rs", STEAMCONTROLLER_F3 },
	{ "menu_ls", STEAMCONTROLLER_F4 },
	{ "menu_close", KEY_ESCAPE },
};

struct SGameActionSet
{
	const char *strName;
	GameActionSet_t eGameActionSet;
	ControllerActionSetHandle_t handle;
};
static SGameActionSet g_GameActionSets[] = {
	{ "MenuControls", GAME_ACTION_SET_MENUCONTROLS, 0 },
	{ "FPSControls", GAME_ACTION_SET_FPSCONTROLS, 0 },
	{ "InGameHUDControls", GAME_ACTION_SET_IN_GAME_HUD, 0 },
	{ "SpectatorControls", GAME_ACTION_SET_SPECTATOR, 0 },
};


// Table that maps a physical steam controller origin to the corresponding character in our icon font.
// If the EControllerActionOrigin enum or the font changes, this table must be changed to match.
static const wchar_t* g_MapSteamControllerOriginToIconFont[] = {
	L"",					// k_EControllerActionOrigin_None 
	L"A",					// k_EControllerActionOrigin_A
	L"B",					// k_EControllerActionOrigin_B
	L"X",					// k_EControllerActionOrigin_X
	L"Y",					// k_EControllerActionOrigin_Y
	L"2",					// k_EControllerActionOrigin_LeftBumper
	L"3",					// k_EControllerActionOrigin_RightBumper
	L"(",					// k_EControllerActionOrigin_LeftGrip
	L")",					// k_EControllerActionOrigin_RightGrip
	L"5",					// k_EControllerActionOrigin_Start
	L"4",					// k_EControllerActionOrigin_Back
	L"q",					// k_EControllerActionOrigin_LeftPad_Touch
	L"w",					// k_EControllerActionOrigin_LeftPad_Swipe
	L"e",					// k_EControllerActionOrigin_LeftPad_Click
	L"a",					// k_EControllerActionOrigin_LeftPad_DPadNorth
	L"s",					// k_EControllerActionOrigin_LeftPad_DPadSouth
	L"d",					// k_EControllerActionOrigin_LeftPad_DPadWest
	L"f",					// k_EControllerActionOrigin_LeftPad_DPadEast					
	L"y",					// k_EControllerActionOrigin_RightPad_Touch
	L"u",					// k_EControllerActionOrigin_RightPad_Swipe
	L"i",					// k_EControllerActionOrigin_RightPad_Click
	L"h",					// k_EControllerActionOrigin_RightPad_DPadNorth
	L"j",					// k_EControllerActionOrigin_RightPad_DPadSouth
	L"k",					// k_EControllerActionOrigin_RightPad_DPadWest
	L"l",					// k_EControllerActionOrigin_RightPad_DEast
	L"z",					// k_EControllerActionOrigin_LeftTrigger_Pull
	L"x",					// k_EControllerActionOrigin_LeftTrigger_Click
	L"n",					// k_EControllerActionOrigin_RightTrigger_Pull
	L"m",					// k_EControllerActionOrigin_RightTrigger_Click
	L"C",					// k_EControllerActionOrigin_LeftStick_Move
	L"V",					// k_EControllerActionOrigin_LeftStick_Click
	L"7",					// k_EControllerActionOrigin_LeftStick_DPadNorth
	L"8",					// k_EControllerActionOrigin_LeftStick_DPadSouth
	L"9",					// k_EControllerActionOrigin_LeftStick_DPadWest
	L"0",					// k_EControllerActionOrigin_LeftStick_DPadEast
	L"6",					// k_EControllerActionOrigin_Gyro_Move
	L"6",					// k_EControllerActionOrigin_Gyro_Pitch
	L"6",					// k_EControllerActionOrigin_Gyro_Yaw
	L"6",					// k_EControllerActionOrigin_Gyro_Roll
};

// Table that maps a physical steam controller origin to a short description string for user display (only use this
// if it's impractical to use the icon font).
// If the EControllerActionOrigin enum changes, this table must be changed to match.
static const wchar_t* g_MapSteamControllerOriginToDescription[] = {
	L"",					// k_EControllerActionOrigin_None 
	L"A",					// k_EControllerActionOrigin_A
	L"B",					// k_EControllerActionOrigin_B
	L"X",					// k_EControllerActionOrigin_X
	L"Y",					// k_EControllerActionOrigin_Y
	L"LB",					// k_EControllerActionOrigin_LeftBumper
	L"RB",					// k_EControllerActionOrigin_RightBumper
	L"LG",					// k_EControllerActionOrigin_LeftGrip
	L"RG",					// k_EControllerActionOrigin_RightGrip
	L"START",				// k_EControllerActionOrigin_Start
	L"BACK",				// k_EControllerActionOrigin_Back
	L"LPTOUCH",				// k_EControllerActionOrigin_LeftPad_Touch
	L"LPSWIPE",				// k_EControllerActionOrigin_LeftPad_Swipe
	L"LPCLICK",				// k_EControllerActionOrigin_LeftPad_Click
	L"LPUP",				// k_EControllerActionOrigin_LeftPad_DPadNorth
	L"LPDOWN",				// k_EControllerActionOrigin_LeftPad_DPadSouth
	L"LPLEFT",				// k_EControllerActionOrigin_LeftPad_DPadWest
	L"LPRIGHT",				// k_EControllerActionOrigin_LeftPad_DPadEast					
	L"RPTOUCH",				// k_EControllerActionOrigin_RightPad_Touch
	L"RPSWIPE",				// k_EControllerActionOrigin_RightPad_Swipe
	L"RPCLICK",				// k_EControllerActionOrigin_RightPad_Click
	L"RPUP",				// k_EControllerActionOrigin_RightPad_DPadNorth
	L"RPDOWN",				// k_EControllerActionOrigin_RightPad_DPadSouth
	L"RPLEFT",				// k_EControllerActionOrigin_RightPad_DPadWest
	L"RPRIGHT",				// k_EControllerActionOrigin_RightPad_DEast
	L"LT",					// k_EControllerActionOrigin_LeftTrigger_Pull
	L"LT",					// k_EControllerActionOrigin_LeftTrigger_Click
	L"LT",					// k_EControllerActionOrigin_RightTrigger_Pull
	L"LT",					// k_EControllerActionOrigin_RightTrigger_Click
	L"LS",					// k_EControllerActionOrigin_LeftStick_Move
	L"LSCLICK",				// k_EControllerActionOrigin_LeftStick_Click
	L"LSUP",				// k_EControllerActionOrigin_LeftStick_DPadNorth
	L"LSDOWN",				// k_EControllerActionOrigin_LeftStick_DPadSouth
	L"LSLEFT",				// k_EControllerActionOrigin_LeftStick_DPadWest
	L"LSRIGHT",				// k_EControllerActionOrigin_LeftStick_DPadEast
	L"GYRO",				// k_EControllerActionOrigin_Gyro_Move
	L"GYRO",				// k_EControllerActionOrigin_Gyro_Pitch
	L"GYRO",				// k_EControllerActionOrigin_Gyro_Yaw
	L"GYRO",				// k_EControllerActionOrigin_Gyro_Roll
};

ConVar sc_dbg_actions( "sc_dbg_actions", "0", 0 );

static void steam_input_show_bindings( const CCommand &args )
{
	if ( SteamInput() && g_pInputSystem->IsSteamInputActive() )
	{
		SteamInput()->ShowBindingPanel( g_pInputSystem->GetSteamControllerHandle( g_pInputSystem->GetLastActiveController() ) );
	}
}
static ConCommand steam_input_show_bindings_command( "steam_input_show_bindings", steam_input_show_bindings, "Shows the Steam Input bindings panel (if a controller is plugged in)." );


bool CInputSystem::IsSteamInputAvailable()
{
	return m_pSteamInput != NULL;
}

bool CInputSystem::IsSteamInputActive()
{
	return m_bSteamInputInitialized && m_bControllersConnected;
}

//-----------------------------------------------------------------------------
// Purpose: Counts the number of active gamepads connected
//-----------------------------------------------------------------------------
int CInputSystem::GetNumSteamControllersConnected()
{
	return m_nNumControllers;
}

bool CInputSystem::InitializeSteamInput()
{
	if ( !m_pSteamInput )
	{
		m_pSteamInput = SteamInput();
		if ( !m_pSteamInput )
		{
			DWarning( "InputSystem", 1, "[INPUT]: Steam Input interface not valid.\n" );
			return false;
		}

		if ( !m_pSteamInput->Init( true ) )
		{
			DWarning( "InputSystem", 1, "[INPUT]: Failed to initialize Steam Input interface.\n" );
			return false;
		}
	}

	if ( CommandLine()->HasParm( "-localcontrollerconfig" ) )
	{
#ifdef _WIN32
		static const char *s_pszActionManifestPath = "steam_input/action_manifest.vdf";
		char szManifestPath[MAX_PATH];
		V_MakeAbsolutePath( szManifestPath, sizeof( szManifestPath ), s_pszActionManifestPath );
#else
		char szManifestPath[MAX_PATH];
		V_MakeAbsolutePath( szManifestPath, sizeof( szManifestPath ), "steam_input/action_manifest.vdf" );
#endif
		if ( !m_pSteamInput->SetInputActionManifestFilePath( szManifestPath ) )
		{
			DWarning( "InputSystem", 1, "[INPUT]: Steam Input action manifest file is missing." );
			return false;
		}
	}

	m_pSteamInput->RunFrame( true );

	m_nNumControllers = m_pSteamInput->GetConnectedControllers( m_ControllerHandles );
	m_bControllersConnected = m_nNumControllers > 0;
	if ( !m_bControllersConnected )
	{
		DWarning( "InputSystem", 3, "[INPUT]: No active Steam Input devices were detected.\n" );
		return false;
	}

	if ( !m_bActionsInitialized )
	{
		m_bActionsInitialized = InitializeDigitalActions();
		if ( !m_bActionsInitialized )
		{
			DWarning( "InputSystem", 1, "[INPUT]: Steam Input Action initialization failed.\n" );
			return false;
		}
	}

	if ( !m_bActionSetsInitialized )
	{
		m_bActionSetsInitialized = InitializeActionSets();
		if ( !m_bActionSetsInitialized )
		{
			DWarning( "InputSystem", 1, "[INPUT]: Steam Input Action Set initialization failed.\n" );
			return false;
		}

		ActivateSteamControllerActionSet( GAME_ACTION_SET_MENUCONTROLS );
	}

	return true;
}

bool CInputSystem::UpdateConnectedControllers()
{
	m_nNumControllers = m_pSteamInput->GetConnectedControllers( m_ControllerHandles );
	m_bControllersConnected = m_nNumControllers > 0;
	return true;
}

bool CInputSystem::InitializeDigitalActions()
{
	bool bSuccess = true;

	for ( int i = 0; i != ARRAYSIZE( s_DigitalMenuActions ); ++i )
	{
		const char *pszName = s_DigitalMenuActions[i].m_pszName;
		if ( RegisterDigitalAction( pszName, s_DigitalMenuActions[i].m_ButtonCode ) == -1 )
		{
			DWarning( "InputSystem", 1, "[INPUT]: Failed to register digital action %s\n", pszName );
			bSuccess = false;
		}
	}

	return bSuccess;
}

bool CInputSystem::InitializeActionSets()
{
	bool bGotHandles = true;

	for ( int i = 0; i != ARRAYSIZE( g_GameActionSets ); ++i )
	{
		g_GameActionSets[i].handle = m_pSteamInput->GetActionSetHandle( g_GameActionSets[i].strName );
		bGotHandles = bGotHandles && g_GameActionSets[i].handle;
	}

	return bGotHandles;
}

void CInputSystem::PollSteamInput()
{
	if ( !m_pSteamInput )
		return;

	m_pSteamInput->RunFrame( true );

	if ( !m_bSteamInputInitialized )
	{
		m_bSteamInputInitialized = InitializeSteamInput();
		if ( !m_bSteamInputInitialized )
			return;
	}

	int nNumControllers = m_pSteamInput->GetConnectedControllers( m_ControllerHandles );
	bool bControllerCountChanged = ( m_nNumControllers != nNumControllers );
	if ( bControllerCountChanged )
	{
		if ( nNumControllers < m_nNumControllers )
		{
			DWarning( "InputSystem", 1, "[INPUT]: %d controllers were unplugged!\n", m_nNumControllers - nNumControllers );
		}
		else if ( nNumControllers > m_nNumControllers )
		{
			DWarning( "InputSystem", 1, "[INPUT]: %d controllers were plugged in!\n", nNumControllers - m_nNumControllers );
		}

		m_nNumControllers = nNumControllers;
	}

	if ( m_nNumControllers > 0 )
	{
		if ( bControllerCountChanged )
		{
			DWarning( "InputSystem", 1, "[INPUT]: Controller count changed: reactivating menu controls action set.\n" );
			ActivateSteamControllerActionSet( GAME_ACTION_SET_MENUCONTROLS );
		}

		if ( !m_bControllersConnected )
		{
			m_bControllersConnected = true;
		}

		for ( int i = 0; i < m_nAnalogActionCount; i++ )
		{
			AnalogAction_t &action = m_AnalogActions[i];
			for ( int j = 0; j < m_nNumControllers; j++ )
			{
				InputAnalogActionData_t data = m_pSteamInput->GetAnalogActionData( m_ControllerHandles[j], action.m_Handle );
				action.m_Data[j].bActive = data.bActive;
				if ( !data.bActive )
					continue;

				action.m_Data[j] = data;

				if ( data.x != 0.0f || data.y != 0.0f )
				{
					m_flLastControllerInputTime = Plat_FloatTime();
					m_nLastInputSource = INPUT_SOURCE_CONTROLLER;

					if ( ( data.eMode == k_EInputSourceMode_JoystickMove || data.eMode == k_EInputSourceMode_JoystickMouse || data.eMode == k_EInputSourceMode_JoystickCamera ) &&
						 data.x * data.x + data.y * data.y > 0.25f )
					{
						m_hLastActiveController = m_ControllerHandles[j];
					}
				}
			}
		}

		for ( int i = 0; i < m_nDigitalActionCount; i++ )
		{
			DigitalAction_t &action = m_DigitalActions[i];
			for ( int j = 0; j < m_nNumControllers; j++ )
			{
				InputDigitalActionData_t data = m_pSteamInput->GetDigitalActionData( m_ControllerHandles[j], action.m_Handle );
				action.m_State[j].m_Data.bActive = data.bActive;
				if ( !data.bActive )
					continue;

				action.m_State[j].m_bAwaitingDebounce = action.m_State[j].m_bAwaitingDebounce && data.bState;
				if ( data.bState == action.m_State[j].m_Data.bState )
					continue;

				if ( sc_dbg_actions.GetBool() )
				{
					DMsg( "InputSystem", 1, "[INPUT]: Action %s %s!\n", action.m_pszName, data.bState ? "pressed" : "released" );
				}

				m_flLastControllerInputTime = Plat_FloatTime();
				m_nLastInputSource = INPUT_SOURCE_CONTROLLER;
				action.m_State[j].m_Data.bState = data.bState;
				if ( data.bState )
				{
					m_hLastActiveController = m_ControllerHandles[j];
				}

				if ( action.m_ButtonCode == BUTTON_CODE_INVALID )
					continue;

				if ( action.m_State[j].m_Data.bState )
				{
					if ( !action.m_State[j].m_bAwaitingDebounce )
					{
						PostButtonPressedEvent( IE_ButtonPressed, m_nLastSampleTick, action.m_ButtonCode, action.m_ButtonCode );
					}
				}
				else
				{
					PostButtonReleasedEvent( IE_ButtonReleased, m_nLastSampleTick, action.m_ButtonCode, action.m_ButtonCode );
				}
			}
		}
	}
	else
	{
		m_bControllersConnected = false;
		m_nLastInputSource = INPUT_SOURCE_KEYBOARD_MOUSE;
	}
}

bool CInputSystem::GetRadialMenuStickValues( int nSlot, float &fX, float &fY )
{
	fX = 0.0f;
	fY = 0.0f;
	return true;
}

ControllerActionSetHandle_t CInputSystem::GetActionSetHandle( GameActionSet_t eActionSet )
{
	return g_GameActionSets[eActionSet].handle;
}

ControllerActionSetHandle_t CInputSystem::GetActionSetHandle( const char* szActionSet )
{
	for ( int i = 0; i != ARRAYSIZE( g_GameActionSets ); ++i )
	{
		if ( !Q_strcmp( szActionSet, g_GameActionSets[i].strName ) )
		{
			return g_GameActionSets[i].handle;
		}
	}

	return 0;
}


void CInputSystem::ActivateSteamControllerActionSetForSlot( int nSlot, GameActionSet_t eActionSet )
{
	if ( !m_pSteamInput )
		return;

	bool bChangedActionSet = false;

	if ( nSlot == -1 )
	{
		for ( int i = 0; i < m_nNumControllers; i++ )
		{
			if ( m_CurrentActionSet[i] != eActionSet )
			{
				bChangedActionSet = true;
				m_CurrentActionSet[i] = eActionSet;
			}
		}

		m_pSteamInput->ActivateActionSet( STEAM_INPUT_HANDLE_ALL_CONTROLLERS, g_GameActionSets[eActionSet].handle );
	}
	else if ( nSlot < m_nNumControllers )
	{
		if ( m_CurrentActionSet[nSlot] != eActionSet )
		{
			bChangedActionSet = true;
			m_CurrentActionSet[nSlot] = eActionSet;
		}

		m_pSteamInput->ActivateActionSet( m_ControllerHandles[nSlot], g_GameActionSets[eActionSet].handle );
	}

	if ( bChangedActionSet )
	{
		// If we changed action set, then flag everything for a debounce (meaning we demand to see an unpressed state before we'll register a pressed one)
		for ( int i = 0; i < m_nDigitalActionCount; i++ )
		{
			for ( int j = 0; j < m_nNumControllers; j++ )
			{
				m_DigitalActions[i].m_State[j].m_bAwaitingDebounce = true;
			}
		}
	}
}

const int CInputSystem::GetSteamPadDeadZone( ESteamPadAxis axis )
{
  int nDeadzone = s_nSteamPadDeadZoneTable[ axis ];

  // Do modifications if required here?

  return nDeadzone;
}

//-----------------------------------------------------------------------------
// Purpose: Processes data for controller
//-----------------------------------------------------------------------------
void CInputSystem::ReadSteamController( int iIndex )
{
}

// Gets the action origin (i.e. which physical input) maps to the given virtual button for the given action set
EInputActionOrigin CInputSystem::GetSteamControllerActionOrigin( const char* action, GameActionSet_t action_set )
{
#ifdef _WIN32
	if ( m_pSteamInput && m_nNumControllers )
	{
		SGameActionSet *pActionSet = NULL;
		for ( int i = 0; i < ARRAYSIZE( g_GameActionSets ); i++ )
		{
			if ( g_GameActionSets[i].eGameActionSet == action_set )
			{
				pActionSet = &g_GameActionSets[i];
				break;
			}
		}

		if ( pActionSet )
		{
			unsigned short nIndex = m_DigitalActionMap.Find( action );
			if ( nIndex != m_DigitalActionMap.InvalidIndex() )
			{
				InputDigitalActionHandle_t hAction = m_DigitalActions[ m_DigitalActionMap[nIndex] ].m_Handle;
				EInputActionOrigin origins[STEAM_INPUT_MAX_ORIGINS];
				int nOrigins = m_pSteamInput->GetDigitalActionOrigins( GetSteamControllerHandle( GetLastActiveController() ), pActionSet->handle, hAction, origins );
				if ( nOrigins > 0 )
				{
					return origins[0];
				}
			}
		}
	}
#else
	if ( !m_pSteamInput || !m_nNumControllers )
		return k_EInputActionOrigin_None;
	SGameActionSet* pActionSet = NULL;
	for ( int i = 0; i < ARRAYSIZE( g_GameActionSets ); i++ )
	{
		if ( g_GameActionSets[i].eGameActionSet == action_set )
		{
			pActionSet = &g_GameActionSets[i];
			break;
		}
	}

	if ( !pActionSet )
		return k_EInputActionOrigin_None;

	unsigned short nIndex = m_DigitalActionMap.Find( action );
	if ( nIndex != m_DigitalActionMap.InvalidIndex() )
	{
		InputDigitalActionHandle_t hAction = m_DigitalActions[ m_DigitalActionMap[nIndex] ].m_Handle;
		EInputActionOrigin origins[STEAM_INPUT_MAX_ORIGINS];
		int nOrigins = m_pSteamInput->GetDigitalActionOrigins( GetSteamControllerHandle( GetLastActiveController() ), pActionSet->handle, hAction, origins );
		if ( nOrigins > 0 )
		{
			return origins[0];
		}
	}
#endif

	return k_EInputActionOrigin_None;
}

// Gets the action origin (i.e. which physical input) maps to the given virtual button for the given action set
EInputActionOrigin CInputSystem::GetSteamControllerActionOrigin( const char* action, ControllerActionSetHandle_t action_set_handle )
{
#ifdef _WIN32
	if ( m_pSteamInput && action_set_handle && m_nNumControllers )
	{
		unsigned short nIndex = m_DigitalActionMap.Find( action );
		if ( nIndex != m_DigitalActionMap.InvalidIndex() )
		{
			InputDigitalActionHandle_t hAction = m_DigitalActions[ m_DigitalActionMap[nIndex] ].m_Handle;
			EInputActionOrigin origins[STEAM_INPUT_MAX_ORIGINS];
			int nOrigins = m_pSteamInput->GetDigitalActionOrigins( GetSteamControllerHandle( GetLastActiveController() ), action_set_handle, hAction, origins );
			if ( nOrigins > 0 )
			{
				return origins[0];
			}
		}
	}

	return k_EInputActionOrigin_None;
#else
	if ( !m_pSteamInput || !action_set_handle || !m_nNumControllers )
		return k_EInputActionOrigin_None;
	int nIndex = m_DigitalActionMap.Find( action );
	if ( nIndex == m_DigitalActionMap.InvalidIndex() )
		return k_EInputActionOrigin_None;

	InputDigitalActionHandle_t hAction = m_DigitalActions[ m_DigitalActionMap[nIndex] ].m_Handle;
	EInputActionOrigin origins[STEAM_INPUT_MAX_ORIGINS];
	int nOrigins = m_pSteamInput->GetDigitalActionOrigins( GetSteamControllerHandle( GetLastActiveController() ), action_set_handle, hAction, origins );
	if ( nOrigins > 0 )
	{
		return origins[0];
	}

	return k_EInputActionOrigin_None;
#endif
}

// Maps a Steam Controller action origin to a string (consisting of a single character) in our SC icon font
const wchar_t*	CInputSystem::GetSteamControllerFontCharacterForActionOrigin( EControllerActionOrigin origin )
{
	if ( origin >= 0 && origin < ARRAYSIZE( g_MapSteamControllerOriginToIconFont ) )
	{
		return g_MapSteamControllerOriginToIconFont[origin];
	}
	else
	{
		return L"";
	}
}

// Maps a Steam Controller action origin to a short text string (e.g. "X", "LB", "LDOWN") describing the control.
// Prefer to actually use the icon font wherever possible.
const wchar_t* CInputSystem::GetSteamControllerDescriptionForActionOrigin( EControllerActionOrigin origin )
{
	if ( origin >= 0 && origin < ARRAYSIZE( g_MapSteamControllerOriginToDescription ) )
	{
		return g_MapSteamControllerOriginToDescription[origin];
	}
	else
	{
		return L"";
	}
}

InputDigitalActionHandle_t CInputSystem::GetDigitalActionHandle( const char *pszActionName )
{
	if ( !pszActionName )
	{
		DWarning( "InputSystem", 1, "[INPUT]: GetDigitalActionHandle failed: szActionName == NULL.\n" );
		return 0;
	}

	unsigned short nIndex = m_DigitalActionMap.Find( pszActionName );
	if ( nIndex != m_DigitalActionMap.InvalidIndex() )
	{
		return m_DigitalActions[ m_DigitalActionMap[nIndex] ].m_Handle;
	}

	DWarning( "InputSystem", 1, "[INPUT]: Failed to find digital action handle for '%s'.\n", pszActionName );
	return 0;
}

InputAnalogActionHandle_t CInputSystem::GetAnalogActionHandle( const char *pszActionName )
{
	if ( !pszActionName )
	{
		DWarning( "InputSystem", 1, "[INPUT]: GetAnalogActionHandle failed: szActionName == NULL.\n" );
		return 0;
	}

	unsigned short nIndex = m_AnalogActionMap.Find( pszActionName );
	if ( nIndex != m_AnalogActionMap.InvalidIndex() )
	{
		return m_AnalogActions[ m_AnalogActionMap[nIndex] ].m_Handle;
	}

	DWarning( "InputSystem", 1, "[INPUT]: Failed to find analog action handle for '%s'.\n", pszActionName );
	return 0;
}

bool CInputSystem::GetDigitalActionData( int nController, int nAction, InputDigitalActionData_t *pData )
{
	if ( !IsSteamInputAvailable() )
	{
		DMsg( "InputSystem", 1, "GetDigitalActionData failed: Steam Input not available." );
		return false;
	}

	if ( nAction < 0 || nAction >= m_nDigitalActionCount )
	{
		DMsg( "InputSystem", 1, "GetDigitalActionData failed: Invalid action index '%d'.\n", nAction );
		return false;
	}

	if ( nController >= m_nNumControllers )
	{
		DMsg( "InputSystem", 1, "GetDigitalActionData failed: Invalid controller index '%d'.\n", nController );
		return false;
	}

	DigitalAction_t &action = m_DigitalActions[nAction];
	*pData = action.m_State[nController].m_Data;
	if ( action.m_State[nController].m_bAwaitingDebounce )
	{
		pData->bState = false;
	}

	return true;
}

bool CInputSystem::GetAnalogActionData( int nController, int nAction, InputAnalogActionData_t *pData )
{
	if ( !IsSteamInputAvailable() )
	{
		DMsg( "InputSystem", 1, "GetAnalogActionData failed: Steam Input not available." );
		return false;
	}

	if ( nAction < 0 || nAction >= m_nAnalogActionCount )
	{
		DMsg( "InputSystem", 1, "GetAnalogActionData failed: Invalid action index '%d'.\n", nAction );
		return false;
	}

	if ( nController >= m_nNumControllers )
	{
		DMsg( "InputSystem", 1, "GetAnalogActionData failed: Invalid controller index '%d'.\n", nController );
		return false;
	}

	AnalogAction_t &action = m_AnalogActions[nAction];
	*pData = action.m_Data[nController];
	return true;
}

InputHandle_t CInputSystem::GetSteamControllerHandle( int nController )
{
	if ( !IsSteamControllerActive() )
		return 0;

	if ( nController < m_nNumControllers )
		return m_ControllerHandles[nController];

	DWarning( "SteamInput", 1, "GetSteamControllerHandle failed: Invalid controller index '%d'.\n", nController );
	return 0;
}

int CInputSystem::GetLastActiveController()
{
	for ( int i = 0; i < m_nNumControllers; i++ )
	{
		if ( m_ControllerHandles[i] == m_hLastActiveController )
			return i;
	}

	return 0;
}

int CInputSystem::RegisterDigitalAction( const char *pszActionName, ButtonCode_t buttonCode )
{
	int nAction = RegisterDigitalAction( pszActionName );
	if ( nAction == -1 )
		return -1;

	m_DigitalActions[nAction].m_ButtonCode = buttonCode;
	DMsg( "InputSystem", 1, "[INPUT] Digital Action %s successfully registered.\n", pszActionName );
	return nAction;
}

const char *CInputSystem::GetSteamInputActionIcon( EInputActionOrigin origin )
{
	if ( !m_pSteamInput )
	{
		DWarning( "InputSystem", 1, "[INPUT]: GetSteamInputActionIcon failed. Steam Input not available!\n" );
		return NULL;
	}

	return m_pSteamInput->GetGlyphPNGForActionOrigin( origin, k_ESteamInputGlyphSize_Medium, 0 );
}

EInputActionOrigin CInputSystem::GetSteamInputActionOrigin( int nController, const char *pszActionName, bool bAnalog )
{
	if ( !m_pSteamInput )
	{
		DWarning( "InputSystem", 1, "[INPUT]: GetSteamInputActionOrigin failed: Steam Input not available.\n" );
		return k_EInputActionOrigin_None;
	}

	if ( !pszActionName )
	{
		DWarning( "InputSystem", 1, "[INPUT]: GetSteamInputActionOrigin failed: pszActionName == NULL.\n" );
		return k_EInputActionOrigin_None;
	}

	InputHandle_t hController = GetSteamControllerHandle( nController );
	if ( !hController )
	{
		DWarning( "InputSystem", 1, "[INPUT]: GetSteamInputActionOrigin failed: Invalid controller index '%d'.\n", nController );
		return k_EInputActionOrigin_None;
	}

	InputActionSetHandle_t hActionSet = GetCurrentActionSetForController( nController );
	if ( !hActionSet )
	{
		DWarning( "InputSystem", 1, "[INPUT]: GetSteamInputActionOrigin failed: No current action set active for controller '%d'.\n", nController );
		return k_EInputActionOrigin_None;
	}

	EInputActionOrigin origins[STEAM_INPUT_MAX_ORIGINS];
#ifdef _WIN32
	if ( bAnalog )
	{
		InputAnalogActionHandle_t hAction = GetAnalogActionHandle( pszActionName );
		if ( hAction )
		{
			int nOrigins = SteamInput()->GetAnalogActionOrigins( hController, hActionSet, hAction, origins );
			if ( nOrigins > 0 )
				return origins[0];
		}
	}
	else
	{
		InputDigitalActionHandle_t hAction = GetDigitalActionHandle( pszActionName );
		if ( hAction )
		{
			int nOrigins = SteamInput()->GetDigitalActionOrigins( hController, hActionSet, hAction, origins );
			if ( nOrigins > 0 )
				return origins[0];
		}
	}

	return k_EInputActionOrigin_None;
#else
	if ( bAnalog )
	{
		InputAnalogActionHandle_t hAction = GetAnalogActionHandle( pszActionName );
		if ( !hAction )
			return k_EInputActionOrigin_None;

		int nOrigins = SteamInput()->GetAnalogActionOrigins( hController, hActionSet, hAction, origins );
		return ( nOrigins > 0 ) ? origins[0] : k_EInputActionOrigin_None;
	}
	else
	{
		InputDigitalActionHandle_t hAction = GetDigitalActionHandle( pszActionName );
		if ( !hAction )
			return k_EInputActionOrigin_None;

		int nOrigins = SteamInput()->GetDigitalActionOrigins( hController, hActionSet, hAction, origins );
		return ( nOrigins > 0 ) ? origins[0] : k_EInputActionOrigin_None;
	}
#endif
}

InputActionSetHandle_t CInputSystem::GetCurrentActionSetForController( int nController )
{
	if ( !m_pSteamInput )
	{
		DWarning( "InputSystem", 1, "[INPUT]: GetCurrentActionSetForController failed. Steam Input not available!\n" );
		return 0;
	}

	InputHandle_t hController = GetSteamControllerHandle( nController );
	if ( !hController )
	{
		DWarning( "InputSystem", 1, "[INPUT]: GetCurrentActionSetForController failed: Invalid controller index %d.\n", nController );
		return 0;
	}

	return m_pSteamInput->GetCurrentActionSet( hController );
}

int CInputSystem::RegisterAnalogAction( const char *pszActionName )
{
	if ( !m_pSteamInput )
	{
		DWarning( "InputSystem", 1, "[INPUT]: RegisterAnalogAction failed. Steam Input not available!\n" );
		return -1;
	}

	if ( !pszActionName )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Attempted to register an invalid analog action!\n" );
		return -1;
	}

	int nIndex = m_AnalogActionMap.Find( pszActionName );
	if ( nIndex != m_AnalogActionMap.InvalidIndex() )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Analog action %s already registered.\n", pszActionName );
		return nIndex;
	}

	InputAnalogActionHandle_t hAction = m_pSteamInput->GetAnalogActionHandle( pszActionName );
	if ( !hAction )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Action '%s' not a valid analog action!\n", pszActionName );
		return -1;
	}

	int nAction = m_nAnalogActionCount;
	if ( nAction >= STEAM_INPUT_MAX_ANALOG_ACTIONS )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Analog action limit exceeded. Action '%s' not registered.\n", pszActionName );
		return -1;
	}

	AnalogAction_t &action = m_AnalogActions[nAction];
	memset( &action, 0, sizeof( action ) );
	action.m_pszName = pszActionName;
	action.m_Handle = hAction;
	m_AnalogActionMap.Insert( pszActionName, nAction );
	m_nAnalogActionCount++;
	DMsg( "InputSystem", 1, "[STEAM INPUT] Analog Action '%s' successfully registered.\n", pszActionName );
	return nAction;
}

int CInputSystem::RegisterDigitalAction( const char *pszActionName )
{
	if ( !m_pSteamInput )
	{
		DWarning( "InputSystem", 1, "[INPUT]: RegisterDigitalAction failed. Steam Input not available!\n" );
		return -1;
	}

	if ( !pszActionName )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Attempted to register an invalid digital action!\n" );
		return -1;
	}

	int nIndex = m_DigitalActionMap.Find( pszActionName );
	if ( nIndex != m_DigitalActionMap.InvalidIndex() )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Digital action %s already registered.\n", pszActionName );
		return nIndex;
	}

	InputDigitalActionHandle_t hAction = m_pSteamInput->GetDigitalActionHandle( pszActionName );
	if ( !hAction )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Action '%s' not a valid digital action!\n", pszActionName );
		return -1;
	}

	int nAction = m_nDigitalActionCount;
	if ( nAction >= STEAM_INPUT_MAX_DIGITAL_ACTIONS )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Digital action limit exceeded. Action '%s' not registered.\n", pszActionName );
		return -1;
	}

	DigitalAction_t &action = m_DigitalActions[nAction];
	memset( &action, 0, sizeof( action ) );
	action.m_pszName = pszActionName;
	action.m_Handle = hAction;
	m_DigitalActionMap.Insert( pszActionName, nAction );
	m_nDigitalActionCount++;
	DMsg( "InputSystem", 1, "[STEAM INPUT] Digital Action %s successfully registered.\n", pszActionName );
	return nAction;
}

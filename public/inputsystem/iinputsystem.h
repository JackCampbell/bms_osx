//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//===========================================================================//

#ifndef IINPUTSYSTEM_H
#define IINPUTSYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"
#include "appframework/IAppSystem.h"

#include "inputsystem/InputEnums.h"
#include "inputsystem/ButtonCode.h"
#include "inputsystem/AnalogCode.h"

#include "steam/isteamcontroller.h"
#include "steam/isteaminput.h"

#if defined( _MSC_VER ) && defined( _M_IX86 )
#define BMS_WIN32_INPUT
#endif

enum
{
	INPUT_SOURCE_NONE = 0,
	INPUT_SOURCE_KEYBOARD_MOUSE,
	INPUT_SOURCE_CONTROLLER,
};

//-----------------------------------------------------------------------------
// Main interface for input. This is a low-level interface
//-----------------------------------------------------------------------------
#define INPUTSYSTEM_INTERFACE_VERSION	"InputSystemVersion001"
abstract_class IInputSystem : public IAppSystem
{
public:
	// Attach, detach input system from a particular window
	// This window should be the root window for the application
	// Only 1 window should be attached at any given time.
	virtual void AttachToWindow( void* hWnd ) = 0;
	virtual void DetachFromWindow( ) = 0;

	// Enables/disables input. PollInputState will not update current 
	// button/analog states when it is called if the system is disabled.
	virtual void EnableInput( bool bEnable ) = 0;

	// Enables/disables the windows message pump. PollInputState will not
	// Peek/Dispatch messages if this is disabled
	virtual void EnableMessagePump( bool bEnable ) = 0;

	// Polls the current input state
	virtual void PollInputState() = 0;

	// Gets the time of the last polling in ms
	virtual int GetPollTick() const = 0;

	// Is a button down? "Buttons" are binary-state input devices (mouse buttons, keyboard keys)
	virtual bool IsButtonDown( ButtonCode_t code ) const = 0;

	// Returns the tick at which the button was pressed and released
	virtual int GetButtonPressedTick( ButtonCode_t code ) const = 0;
	virtual int GetButtonReleasedTick( ButtonCode_t code ) const = 0;

	// Gets the value of an analog input device this frame
	// Includes joysticks, mousewheel, mouse
	virtual int GetAnalogValue( AnalogCode_t code ) const = 0;

	// Gets the change in a particular analog input device this frame
	// Includes joysticks, mousewheel, mouse
	virtual int GetAnalogDelta( AnalogCode_t code ) const = 0;

	// Returns the input events since the last poll
	virtual int GetEventCount() const = 0;
	virtual const InputEvent_t* GetEventData( ) const = 0;

	// Posts a user-defined event into the event queue; this is expected
	// to be called in overridden wndprocs connected to the root panel.
	virtual void PostUserEvent( const InputEvent_t &event ) = 0;

	// FIXME: Currently force-feedback is only supported on the Xbox 360
	virtual void SetRumble( float fLeftMotor, float fRightMotor, int userId = INVALID_USER_ID ) = 0;
	virtual void StopRumble( void ) = 0;

	// Resets the input state
	virtual void ResetInputState() = 0;

	// Convert back + forth between ButtonCode/AnalogCode + strings
	virtual const char *ButtonCodeToString( ButtonCode_t code ) const = 0;
	virtual const char *AnalogCodeToString( AnalogCode_t code ) const = 0;
	virtual ButtonCode_t StringToButtonCode( const char *pString ) const = 0;
	virtual AnalogCode_t StringToAnalogCode( const char *pString ) const = 0;

	// Sleeps until input happens. Pass a negative number to sleep infinitely
	virtual void SleepUntilInput( int nMaxSleepTimeMS = -1 ) = 0;

	// Convert back + forth between virtual codes + button codes
	// FIXME: This is a temporary piece of code
	virtual ButtonCode_t VirtualKeyToButtonCode( int nVirtualKey ) const = 0;
	virtual int ButtonCodeToVirtualKey( ButtonCode_t code ) const = 0;
	virtual ButtonCode_t ScanCodeToButtonCode( int lParam ) const = 0;

	// How many times have we called PollInputState?
	virtual int GetPollCount() const = 0;

	// Sets the cursor position
	virtual void SetCursorPosition( int x, int y ) = 0;

	// read and clear accumulated raw input values
	virtual bool GetRawMouseAccumulators( int& accumX, int& accumY ) = 0;

	// tell the input system that we're not a game, we're console text mode.
	// this is used for dedicated servers to not initialize joystick system.
	// this needs to be called before CInputSystem::Init (e.g. in PreInit of
	// some system) if you want ot prevent the joystick system from ever
	// being initialized.
	virtual void SetConsoleTextMode( bool bConsoleTextMode ) = 0;

	virtual bool GetRadialMenuStickValues( int nSlot, float &fX, float &fY ) = 0;

	// Steam Input (SteamInput005, action manifest)
	virtual bool IsSteamInputAvailable() = 0;
	virtual bool IsSteamInputActive() = 0;
#ifdef BMS_WIN32_INPUT
	// Preserve the x86 virtual slots and keep the shared callers' names.
	virtual bool AreSteamControllersConnected() = 0;
	virtual int GetTotalSteamControllers() = 0;
	bool IsSteamControllerActive() { return AreSteamControllersConnected(); }
	int GetNumSteamControllersConnected() { return GetTotalSteamControllers(); }
#else
	virtual bool IsSteamControllerActive() = 0;
	virtual int GetNumSteamControllersConnected() = 0;
#endif

	// Registers an action from the action manifest; returns its index, or -1
	virtual int RegisterDigitalAction( const char *pszActionName ) = 0;
	virtual int RegisterAnalogAction( const char *pszActionName ) = 0;
	virtual bool GetDigitalActionData( int nController, int nAction, InputDigitalActionData_t *pData ) = 0;
	virtual bool GetAnalogActionData( int nController, int nAction, InputAnalogActionData_t *pData ) = 0;

	virtual InputHandle_t GetSteamControllerHandle( int nController ) = 0;
	virtual InputDigitalActionHandle_t GetDigitalActionHandle( const char *pszActionName ) = 0;
	virtual InputAnalogActionHandle_t GetAnalogActionHandle( const char *pszActionName ) = 0;
	virtual InputActionSetHandle_t GetCurrentActionSetForController( int nController ) = 0;
	virtual ControllerActionSetHandle_t GetActionSetHandle( GameActionSet_t eActionSet ) = 0;
	virtual ControllerActionSetHandle_t GetActionSetHandle( const char* szActionSet ) = 0;

	// Gets the action origin (i.e. which physical input) maps to the given action for the given action set
	virtual EInputActionOrigin GetSteamControllerActionOrigin( const char* action, GameActionSet_t action_set ) = 0;
	virtual EInputActionOrigin GetSteamControllerActionOrigin( const char* action, ControllerActionSetHandle_t action_set_handle ) = 0;

	// Path of the Steam Input glyph image for an origin
	virtual const char *GetSteamInputActionIcon( EInputActionOrigin origin ) = 0;

	// Maps a Steam Controller action origin to a string (consisting of a single character) in our SC icon font
	virtual const wchar_t* GetSteamControllerFontCharacterForActionOrigin( EControllerActionOrigin origin ) = 0;

	// Maps a Steam Controller action origin to a short text string (e.g. "X", "LB", "LDOWN") describing the control.
	// Prefer to actually use the icon font wherever possible.
	virtual const wchar_t* GetSteamControllerDescriptionForActionOrigin( EControllerActionOrigin origin ) = 0;

	// This is called with "true" by dedicated server initialization (before calling Init) in order to
	// force us to skip initialization of Steam (which messes up dedicated servers).
	virtual void SetSkipControllerInitialization( bool bSkip ) = 0;

	virtual void ActivateSteamControllerActionSetForSlot( int nSlot, GameActionSet_t eActionSet ) = 0;
	virtual EInputActionOrigin GetSteamInputActionOrigin( int nController, const char *pszActionName, bool bAnalog ) = 0;

	// INPUT_SOURCE_KEYBOARD_MOUSE or INPUT_SOURCE_CONTROLLER
	virtual int GetLastInputSource() = 0;
#ifdef BMS_WIN32_INPUT
	virtual int GetActiveControllerIndex() = 0;
	int GetLastActiveController() { return GetActiveControllerIndex(); }
#else
	virtual int GetLastActiveController() = 0;
#endif

	// Helper - activate same action set for all controller slots.
	void ActivateSteamControllerActionSet( GameActionSet_t eActionSet ) {
		ActivateSteamControllerActionSetForSlot( -1, eActionSet );
	}
};


#endif // IINPUTSYSTEM_H

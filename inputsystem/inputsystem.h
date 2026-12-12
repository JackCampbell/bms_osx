//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//===========================================================================//
#ifndef INPUTSYSTEM_H
#define INPUTSYSTEM_H
#ifdef _WIN32
#pragma once
#endif


#ifdef WIN32
#if !defined( _X360 )
#define _WIN32_WINNT 0x502
#include <windows.h>
#include <zmouse.h>
#include "xbox/xboxstubs.h"
#include "../../dx9sdk/include/XInput.h"
#endif
#endif

#ifdef POSIX
#include "posix_stubs.h"
#endif // POSIX

#include "appframework/ilaunchermgr.h"

#include "inputsystem/iinputsystem.h"
#include "tier2/tier2.h"

#include "inputsystem/ButtonCode.h"
#include "inputsystem/AnalogCode.h"
#include "bitvec.h"
#include "tier1/utlvector.h"
#include "tier1/utlflags.h"
#include "tier1/utlmap.h"
#include "tier1/utlstring.h"

#if defined( __linux__ ) && defined( __i386__ ) && __GNUC__ == 4 && __GNUC_MINOR__ == 8
#define BMS_SCOUT_INPUT
// Emit event-vector cleanup before the action-map tree destructor in Scout.
template<> inline CUtlVector< InputEvent_t >::~CUtlVector()
{
	Purge();
}
#endif

#if defined( _X360 )
#include "xbox/xbox_win32stubs.h"
#include "xbox/xbox_console.h"
#endif

#include "steam/steam_api.h"

class IVEngineServer;

#define STEAM_INPUT_MAX_DIGITAL_ACTIONS	128
#define STEAM_INPUT_MAX_ANALOG_ACTIONS	16

//-----------------------------------------------------------------------------
// Implementation of the input system
//-----------------------------------------------------------------------------
class CInputSystem : public CTier2AppSystem< IInputSystem >
{
	typedef CTier2AppSystem< IInputSystem > BaseClass;

public:
	// Constructor, destructor
	CInputSystem();

	// Inherited from IAppSystem
	virtual	InitReturnVal_t Init();
	virtual bool Connect( CreateInterfaceFn factory );

	virtual void Shutdown();

	// Inherited from IInputSystem
	virtual void AttachToWindow( void* hWnd );
	virtual void DetachFromWindow();
	virtual void EnableInput( bool bEnable );
	virtual void EnableMessagePump( bool bEnable );
	virtual int GetPollTick() const;
	virtual void PollInputState();
	virtual bool IsButtonDown( ButtonCode_t code ) const;
	virtual int GetButtonPressedTick( ButtonCode_t code ) const;
	virtual int GetButtonReleasedTick( ButtonCode_t code ) const;
	virtual int GetAnalogValue( AnalogCode_t code ) const;
	virtual int GetAnalogDelta( AnalogCode_t code ) const;
	virtual int GetEventCount() const;
	virtual const InputEvent_t* GetEventData() const;
	virtual void PostUserEvent( const InputEvent_t &event );
	virtual void SetRumble( float fLeftMotor, float fRightMotor, int userId );
	virtual void StopRumble( void );
	virtual void ResetInputState( void );
	virtual const char *ButtonCodeToString( ButtonCode_t code ) const;
	virtual const char *AnalogCodeToString( AnalogCode_t code ) const;
	virtual ButtonCode_t StringToButtonCode( const char *pString ) const;
	virtual AnalogCode_t StringToAnalogCode( const char *pString ) const;
	virtual ButtonCode_t VirtualKeyToButtonCode( int nVirtualKey ) const;
	virtual int ButtonCodeToVirtualKey( ButtonCode_t code ) const;
	virtual ButtonCode_t ScanCodeToButtonCode( int lParam ) const;
	virtual void SleepUntilInput( int nMaxSleepTimeMS );
	virtual int GetPollCount() const;
	virtual void SetCursorPosition( int x, int y );
	bool GetRawMouseAccumulators( int& accumX, int& accumY );
	virtual void SetConsoleTextMode( bool bConsoleTextMode );

	// Steam Input
	virtual bool GetRadialMenuStickValues( int nSlot, float &fX, float &fY );
	virtual bool IsSteamInputAvailable();
	virtual bool IsSteamInputActive();
#ifdef BMS_WIN32_INPUT
	virtual bool AreSteamControllersConnected() { return m_bControllersConnected; }
	virtual int GetTotalSteamControllers();
#else
	virtual bool IsSteamControllerActive() { return m_bControllersConnected; }
	virtual int GetNumSteamControllersConnected();
#endif
	virtual int RegisterDigitalAction( const char *pszActionName );
	virtual int RegisterAnalogAction( const char *pszActionName );
	virtual bool GetDigitalActionData( int nController, int nAction, InputDigitalActionData_t *pData );
	virtual bool GetAnalogActionData( int nController, int nAction, InputAnalogActionData_t *pData );
	virtual InputHandle_t GetSteamControllerHandle( int nController );
	virtual InputDigitalActionHandle_t GetDigitalActionHandle( const char *pszActionName );
	virtual InputAnalogActionHandle_t GetAnalogActionHandle( const char *pszActionName );
	virtual InputActionSetHandle_t GetCurrentActionSetForController( int nController );
	virtual ControllerActionSetHandle_t GetActionSetHandle( GameActionSet_t eActionSet );
	virtual ControllerActionSetHandle_t GetActionSetHandle( const char* szActionSet );
	virtual EInputActionOrigin GetSteamControllerActionOrigin( const char* action, GameActionSet_t action_set );
	virtual EInputActionOrigin GetSteamControllerActionOrigin( const char* action, ControllerActionSetHandle_t action_set_handle );
	virtual const char *GetSteamInputActionIcon( EInputActionOrigin origin );
	virtual const wchar_t* GetSteamControllerFontCharacterForActionOrigin( EControllerActionOrigin origin );
	virtual const wchar_t* GetSteamControllerDescriptionForActionOrigin( EControllerActionOrigin origin );

	// This is called with "true" by dedicated server initialization (before calling Init) in order to
	// force us to skip initialization of Steam (which messes up dedicated servers).
	virtual void SetSkipControllerInitialization( bool bSkip )
	{
		m_bSkipControllerInitialization = bSkip;
	}

	virtual void ActivateSteamControllerActionSetForSlot( int nSlot, GameActionSet_t eActionSet );
	virtual EInputActionOrigin GetSteamInputActionOrigin( int nController, const char *pszActionName, bool bAnalog );
	virtual int GetLastInputSource();
#ifdef BMS_WIN32_INPUT
	virtual int GetActiveControllerIndex();
#else
	virtual int GetLastActiveController();
#endif

	virtual ~CInputSystem();

	virtual void PollInputState_Platform();

	// Registers a digital action and binds it to a button code
	int RegisterDigitalAction( const char *pszActionName, ButtonCode_t buttonCode );

private:
	enum
	{
		INPUT_STATE_QUEUED = 0,
		INPUT_STATE_CURRENT,

		INPUT_STATE_COUNT,
	};

public:
	struct InputState_t
	{
		// Analog states
		CBitVec<BUTTON_CODE_LAST> m_ButtonState;
		int m_ButtonPressedTick[BUTTON_CODE_LAST];
		int m_ButtonReleasedTick[BUTTON_CODE_LAST];
		int m_pAnalogDelta[ANALOG_CODE_LAST];
		int m_pAnalogValue[ANALOG_CODE_LAST];
		CUtlVector< InputEvent_t > m_Events;
		bool m_bDirty;
	};

	struct DigitalActionState_t
	{
		InputDigitalActionData_t m_Data;
		bool m_bAwaitingDebounce;
	};

	struct DigitalAction_t
	{
		const char *m_pszName;
		ButtonCode_t m_ButtonCode;
		InputDigitalActionHandle_t m_Handle;
		DigitalActionState_t m_State[STEAM_INPUT_MAX_COUNT];
	};

	struct AnalogAction_t
	{
		const char *m_pszName;
		InputAnalogActionHandle_t m_Handle;
		InputAnalogActionData_t m_Data[STEAM_INPUT_MAX_COUNT];
	};

protected:
	// Dispatches all joystick button events through the game's window procs
	void ProcessEvent( UINT uMsg, WPARAM wParam, LPARAM lParam );

	// Post an event to the queue
	void PostEvent( int nType, int nTick, int nData = 0, int nData2 = 0, int nData3 = 0 );

	// Determines all mouse button presses
	int ButtonMaskFromMouseWParam( WPARAM wParam, ButtonCode_t code = BUTTON_CODE_INVALID, bool bDown = false ) const;

	// Updates the state of all mouse buttons
	void UpdateMouseButtonState( int nButtonMask, ButtonCode_t dblClickCode = BUTTON_CODE_INVALID );

	// Copies the input state record over
	void CopyInputState( InputState_t *pDest, const InputState_t &src, bool bCopyEvents );

	// Post an button press/release event to the queue
	void PostButtonPressedEvent( InputEventType_t nType, int nTick, ButtonCode_t scanCode, ButtonCode_t virtualCode );
	void PostButtonReleasedEvent( InputEventType_t nType, int nTick, ButtonCode_t scanCode, ButtonCode_t virtualCode );

	// Release all buttons
	void ReleaseAllButtons( int nFirstButton = 0, int nLastButton = BUTTON_CODE_LAST - 1 );

	// Zero analog state
	void ZeroAnalogState( int nFirstState, int nLastState );

	// Computes the sample tick
	int ComputeSampleTick();

	// Samples attached devices and appends events to the input queue
	void SampleDevices( void );

	// Clears the input state, doesn't generate key-up messages
	void ClearInputState();

	// Called for mouse move events. Sets the current x and y and posts events for the mouse moving.
	void UpdateMousePositionState( InputState_t &state, short x, short y );

	// Prints the input state with the engine's notify overlay (-inputdebug)
#ifdef BMS_WIN32_INPUT
	void PrintDebugOverlay();
#else
	void DrawDebugOverlay();
#endif

	// Steam Input
#ifdef BMS_WIN32_INPUT
	bool InitSteamInput();
#else
	bool InitializeSteamInput();
#endif
	bool UpdateConnectedControllers();
	bool InitializeDigitalActions();
	bool InitializeActionSets();
	void PollSteamInput();
	void ReadSteamController( int iIndex );

	// Converts SteamController keys to button codes
	ButtonCode_t SKeyToButtonCode( int nUserId, int nXKey ) const;
	const int GetSteamPadDeadZone( ESteamPadAxis axis );

#ifdef OSX
public:
	void JoystickHotplugAdded( int joystickIndex );
	void JoystickHotplugRemoved( int joystickId );
	void JoystickButtonPress( int joystickId, int button );
	void JoystickButtonRelease( int joystickId, int button );
	void JoystickAxisMotion( int joystickId, int axis, int value );
	void FingerEvent( int eventType, int fingerId, float x, float y, float dx, float dy );
#endif

#if defined( USE_SDL )
	ILauncherMgr *m_pLauncherMgr;
#endif

	bool m_bInputDebug = false;
	bool m_bEnabled = false;
	bool m_bPumpEnabled = false;
	bool m_bIsPolling = false;
#ifdef POSIX
	typedef uintp AttachedHWnd_t;
#else
	typedef HWND AttachedHWnd_t;
#endif
	AttachedHWnd_t m_hAttachedHWnd;

	// Current button state
	InputState_t m_InputState[INPUT_STATE_COUNT];

	DWORD m_StartupTimeTick = 0;
	int m_nLastPollTick = 0;
	int m_nLastSampleTick = 0;
	int m_nPollCount = 0;

	// Steam Input
	int m_nNumControllers = 0;
	InputHandle_t m_ControllerHandles[STEAM_INPUT_MAX_COUNT];
	int m_nDigitalActionCount = 0;
	DigitalAction_t m_DigitalActions[STEAM_INPUT_MAX_DIGITAL_ACTIONS];
	int m_nAnalogActionCount = 0;
	AnalogAction_t m_AnalogActions[STEAM_INPUT_MAX_ANALOG_ACTIONS];
	GameActionSet_t m_CurrentActionSet[STEAM_INPUT_MAX_COUNT];
	int m_nLastInputSource = INPUT_SOURCE_KEYBOARD_MOUSE;
	double m_flLastControllerInputTime = 0.0;
	InputHandle_t m_hLastActiveController = 0;
	bool m_bSteamInputInitialized = false;
	bool m_bActionsInitialized = false;
	bool m_bActionSetsInitialized = false;
	bool m_bControllersConnected = false;

	// raw mouse input
	bool m_bRawInputSupported = false;
	int	 m_mouseRawAccumX, m_mouseRawAccumY;

	bool m_bConsoleTextMode = false;
	bool m_bSkipControllerInitialization = false;

	ISteamInput *m_pSteamInput = NULL;
	CUtlMap< CUtlString, int > m_DigitalActionMap{ UtlStringLessFunc };
	CUtlMap< CUtlString, int > m_AnalogActionMap{ UtlStringLessFunc };

	IVEngineServer *m_pEngineServer = NULL;
	double m_flPollingTime = 0.0;

#ifdef OSX
	struct JoystickInfo_t
	{
		void *m_pDevice;
		void *m_pHaptic;
		float m_fCurrentRumble;
		bool m_bRumbleEnabled;
		int m_nButtonCount;
		int m_nDeviceId;
	};
	struct appKey_t
	{
		int repeats;
		int sample;
	};

	void InitializeJoysticks( void );
	void ShutdownJoysticks( void );
	void InitializeTouch( void );
	void ShutdownTouch( void );
	void EnableJoystickInput( int nJoystick, bool bEnable );
	void JoystickButtonEvent( ButtonCode_t button, int sample );
	void UpdateJoystickButtonState( int nJoystick );
	void UpdateJoystickPOVControl( int nJoystick );
	void PollJoystick( void );
	void SetXDeviceRumble( float fLeftMotor, float fRightMotor, int userId );
	bool GetTouchAccumulators( int fingerId, float &dx, float &dy );

	CUtlFlags<unsigned short> m_JoysticksEnabled;
	JoystickInfo_t m_pJoystickInfo[ MAX_JOYSTICKS ];
	appKey_t m_appXKeys[ XUSER_MAX_COUNT ][ XK_MAX_KEYS ];
	int m_nJoystickCount;
	bool m_bJoystickInitialized;
	bool m_bXController;
	bool m_bTouchInitialized;
	float m_touchAccumX[TOUCH_FINGER_MAX_COUNT];
	float m_touchAccumY[TOUCH_FINGER_MAX_COUNT];
#endif
};

#endif // INPUTSYSTEM_H

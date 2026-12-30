# inputsystem

Interfaces provided by `inputsystem.dll` on Windows and `inputsystem.so` on Linux. [Back to the index](README.md).

## IInputSystem

- **Version name:** `InputSystemVersion001`
- **Declared in:** [public/inputsystem/iinputsystem.h](../../public/inputsystem/iinputsystem.h#L38)
- **Provided by:** `CInputSystem` in [inputsystem/inputsystem_linux32.cpp](../../inputsystem/inputsystem_linux32.cpp#L19) on Linux, [inputsystem/inputsystem_win32.cpp](../../inputsystem/inputsystem_win32.cpp#L65) on Windows
- **Only in the SP SDK:** `GetJoystickCount`, `EnableJoystickInput`, `EnableJoystickDiagonalPOV`, `SampleDevices`, `SetPrimaryUserId`, `GetHapticsInterfaceAddress`, `SetNovintPure`

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | 5 | `const AppSystemInfo_t* GetDependencies()` | From `IAppSystem`. Returns all dependent libraries |
| 6 | 6 | `AppSystemTier_t GetTier()` | From `IAppSystem`. Returns the tier |
| 7 | 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | From `IAppSystem`. Reconnect to a particular interface |
| 8 | 8 | `void AttachToWindow( void* hWnd )` |  |
| 9 | 9 | `void DetachFromWindow( )` |  |
| 10 | 10 | `void EnableInput( bool bEnable )` | Enables/disables input. PollInputState will not update current button/analog states when it is called if the system is disabled. |
| 11 | 11 | `void EnableMessagePump( bool bEnable )` | Enables/disables the windows message pump. PollInputState will not Peek/Dispatch messages if this is disabled |
| 12 | 12 | `void PollInputState()` | Polls the current input state |
| 13 | 13 | `int GetPollTick() const` | Gets the time of the last polling in ms |
| 14 | 14 | `bool IsButtonDown( ButtonCode_t code ) const` | Is a button down? "Buttons" are binary-state input devices (mouse buttons, keyboard keys) |
| 15 | 15 | `int GetButtonPressedTick( ButtonCode_t code ) const` | Returns the tick at which the button was pressed and released |
| 16 | 16 | `int GetButtonReleasedTick( ButtonCode_t code ) const` |  |
| 17 | 17 | `int GetAnalogValue( AnalogCode_t code ) const` | Gets the value of an analog input device this frame Includes joysticks, mousewheel, mouse |
| 18 | 18 | `int GetAnalogDelta( AnalogCode_t code ) const` | Gets the change in a particular analog input device this frame Includes joysticks, mousewheel, mouse |
| 19 | 19 | `int GetEventCount() const` | Returns the input events since the last poll |
| 20 | 20 | `const InputEvent_t* GetEventData( ) const` |  |
| 21 | 21 | `void PostUserEvent( const InputEvent_t &event )` | Posts a user-defined event into the event queue; this is expected to be called in overridden wndprocs connected to the root panel. |
| 22 | 22 | `void SetRumble( float fLeftMotor, float fRightMotor, int userId = INVALID_USER_ID )` | FIXME: Currently force-feedback is only supported on the Xbox 360 |
| 23 | 23 | `void StopRumble( void )` |  |
| 24 | 24 | `void ResetInputState()` | Resets the input state |
| 25 | 25 | `const char *ButtonCodeToString( ButtonCode_t code ) const` | Convert back + forth between ButtonCode/AnalogCode + strings |
| 26 | 26 | `const char *AnalogCodeToString( AnalogCode_t code ) const` |  |
| 27 | 27 | `ButtonCode_t StringToButtonCode( const char *pString ) const` |  |
| 28 | 28 | `AnalogCode_t StringToAnalogCode( const char *pString ) const` |  |
| 29 | 29 | `void SleepUntilInput( int nMaxSleepTimeMS = -1 )` | Sleeps until input happens. Pass a negative number to sleep infinitely |
| 30 | 30 | `ButtonCode_t VirtualKeyToButtonCode( int nVirtualKey ) const` |  |
| 31 | 31 | `int ButtonCodeToVirtualKey( ButtonCode_t code ) const` |  |
| 32 | 32 | `ButtonCode_t ScanCodeToButtonCode( int lParam ) const` |  |
| 33 | 33 | `int GetPollCount() const` | How many times have we called PollInputState? |
| 34 | 34 | `void SetCursorPosition( int x, int y )` | Sets the cursor position |
| 35 | 35 | `bool GetRawMouseAccumulators( int& accumX, int& accumY )` | read and clear accumulated raw input values |
| 36 | 36 | `void SetConsoleTextMode( bool bConsoleTextMode )` | tell the input system that we're not a game, we're console text mode. this is used for dedicated servers to not initialize joystick system. this needs to be called before CInputSystem::Init (e.g. in PreInit of some system) if you want ot prevent the joystick system from ever being initialized. |
| 37 | 37 | `bool GetRadialMenuStickValues( int nSlot, float &fX, float &fY )` | **Not in the SP SDK.** |
| 38 | 38 | `bool IsSteamInputAvailable()` | **Added for Black Mesa.** Steam Input (SteamInput005, action manifest) |
| 39 | 39 | `bool IsSteamInputActive()` | **Added for Black Mesa.** |
| 40 | – | `bool IsSteamControllerActive()` | **Not in the SP SDK.** |
| – | 40 | `bool AreSteamControllersConnected()` | **Added for Black Mesa.** |
| 41 | – | `int GetNumSteamControllersConnected()` | **Not in the SP SDK.** |
| – | 41 | `int GetTotalSteamControllers()` | **Added for Black Mesa.** |
| 42 | 42 | `int RegisterDigitalAction( const char *pszActionName )` | **Added for Black Mesa.** Registers an action from the action manifest; returns its index, or -1 |
| 43 | 43 | `int RegisterAnalogAction( const char *pszActionName )` | **Added for Black Mesa.** |
| 44 | 44 | `bool GetDigitalActionData( int nController, int nAction, InputDigitalActionData_t *pData )` | **Added for Black Mesa.** |
| 45 | 45 | `bool GetAnalogActionData( int nController, int nAction, InputAnalogActionData_t *pData )` | **Added for Black Mesa.** |
| 46 | 46 | `InputHandle_t GetSteamControllerHandle( int nController )` | **Added for Black Mesa.** |
| 47 | 47 | `InputDigitalActionHandle_t GetDigitalActionHandle( const char *pszActionName )` | **Added for Black Mesa.** |
| 48 | 48 | `InputAnalogActionHandle_t GetAnalogActionHandle( const char *pszActionName )` | **Added for Black Mesa.** |
| 49 | 49 | `InputActionSetHandle_t GetCurrentActionSetForController( int nController )` | **Added for Black Mesa.** |
| 50 | 51 | `ControllerActionSetHandle_t GetActionSetHandle( GameActionSet_t eActionSet )` | **Not in the SP SDK.** |
| 51 | 50 | `ControllerActionSetHandle_t GetActionSetHandle( const char* szActionSet )` | **Not in the SP SDK.** |
| 52 | 53 | `EInputActionOrigin GetSteamControllerActionOrigin( const char* action, GameActionSet_t action_set )` | **Not in the SP SDK.** Gets the action origin (i.e. which physical input) maps to the given action for the given action set |
| 53 | 52 | `EInputActionOrigin GetSteamControllerActionOrigin( const char* action, ControllerActionSetHandle_t action_set_handle )` | **Not in the SP SDK.** |
| 54 | 54 | `const char *GetSteamInputActionIcon( EInputActionOrigin origin )` | **Added for Black Mesa.** Path of the Steam Input glyph image for an origin |
| 55 | 55 | `const wchar_t* GetSteamControllerFontCharacterForActionOrigin( EControllerActionOrigin origin )` | **Not in the SP SDK.** Maps a Steam Controller action origin to a string (consisting of a single character) in our SC icon font |
| 56 | 56 | `const wchar_t* GetSteamControllerDescriptionForActionOrigin( EControllerActionOrigin origin )` | **Not in the SP SDK.** Maps a Steam Controller action origin to a short text string (e.g. "X", "LB", "LDOWN") describing the control. Prefer to actually use the icon font wherever possible. |
| 57 | 57 | `void SetSkipControllerInitialization( bool bSkip )` | **Not in the SP SDK.** This is called with "true" by dedicated server initialization (before calling Init) in order to force us to skip initialization of Steam (which messes up dedicated servers). |
| 58 | 58 | `void ActivateSteamControllerActionSetForSlot( int nSlot, GameActionSet_t eActionSet )` | **Added for Black Mesa.** |
| 59 | 59 | `EInputActionOrigin GetSteamInputActionOrigin( int nController, const char *pszActionName, bool bAnalog )` | **Added for Black Mesa.** |
| 60 | 60 | `int GetLastInputSource()` | **Added for Black Mesa.** INPUT_SOURCE_KEYBOARD_MOUSE or INPUT_SOURCE_CONTROLLER |
| 61 | – | `int GetLastActiveController()` | **Added for Black Mesa.** |
| – | 61 | `int GetActiveControllerIndex()` | **Added for Black Mesa.** |

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Win32 input system implementation
//
//===========================================================================//

#if defined( _MSC_VER ) && defined( _M_IX86 ) && !defined( NO_STRICT )
// The Win32 input code saw the window procedure getter before winuser.h.
struct HWND__;
extern "C" __declspec(dllimport) long __stdcall GetWindowLongW( HWND__ *hWnd, int nIndex );
#endif

#include "inputsystem.h"
#include "key_translation.h"
#include "inputsystem/ButtonCode.h"
#include "inputsystem/AnalogCode.h"
#include "tier0/etwprof.h"

typedef BOOL (WINAPI *RegisterRawInputDevices_t)
(
	PCRAWINPUTDEVICE pRawInputDevices,
	UINT uiNumDevices,
	UINT cbSize
);

typedef UINT (WINAPI *GetRawInputData_t)
(
	HRAWINPUT hRawInput,
	UINT uiCommand,
	LPVOID pData,
	PUINT pcbSize,
	UINT cbSizeHeader
);

static RegisterRawInputDevices_t pfnRegisterRawInputDevices;
static GetRawInputData_t pfnGetRawInputData;

class CInputSystemWin32 : public CInputSystem
{
public:
	CInputSystemWin32();
	virtual ~CInputSystemWin32();

	virtual InitReturnVal_t Init();
	virtual void Shutdown();
	virtual void AttachToWindow( void* hWnd );
	virtual void DetachFromWindow();
	virtual void SleepUntilInput( int nMaxSleepTimeMS );
	virtual void SetCursorPosition( int x, int y );
	virtual void PollInputState_Platform();

	LRESULT WindowProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

private:
	inline LRESULT ChainWindowMessage( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

	WNDPROC m_ChainedWndProc;
	void *m_pXInputDLL;
	void *m_pRawInputDLL;
	UINT m_uiMouseWheel;
	HANDLE m_hEvent;
};

static CInputSystemWin32 g_InputSystem;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CInputSystem, IInputSystem,
						INPUTSYSTEM_INTERFACE_VERSION, g_InputSystem );

static LRESULT CALLBACK InputSystemWindowProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	return g_InputSystem.WindowProc( hwnd, uMsg, wParam, lParam );
}

CInputSystemWin32::CInputSystemWin32()
{
	m_ChainedWndProc = 0;
	m_pXInputDLL = 0;
	m_pRawInputDLL = 0;
	m_uiMouseWheel = 0;
	m_hEvent = 0;
}

CInputSystemWin32::~CInputSystemWin32()
{
	if ( m_pXInputDLL )
	{
		FreeLibrary( (HMODULE)m_pXInputDLL );
		m_pXInputDLL = NULL;
	}
	if ( m_pRawInputDLL )
	{
		FreeLibrary( (HMODULE)m_pRawInputDLL );
		m_pRawInputDLL = NULL;
	}
}

InitReturnVal_t CInputSystemWin32::Init()
{
	InitReturnVal_t nRetVal = CInputSystem::Init();
	if ( nRetVal != INIT_OK )
		return nRetVal;

	m_pRawInputDLL = LoadLibraryW( L"User32.dll" );
	if ( m_pRawInputDLL )
	{
		pfnRegisterRawInputDevices = (RegisterRawInputDevices_t)GetProcAddress( (HMODULE)m_pRawInputDLL, "RegisterRawInputDevices" );
		pfnGetRawInputData = (GetRawInputData_t)GetProcAddress( (HMODULE)m_pRawInputDLL, "GetRawInputData" );
		if ( pfnRegisterRawInputDevices && pfnGetRawInputData )
		{
			m_bRawInputSupported = true;
		}
	}

	m_uiMouseWheel = RegisterWindowMessage( "MSWHEEL_ROLLMSG" );
	m_hEvent = CreateEvent( NULL, FALSE, FALSE, NULL );
	return m_hEvent != NULL ? INIT_OK : INIT_FAILED;
}

void CInputSystemWin32::Shutdown()
{
	if ( m_hEvent )
	{
		CloseHandle( m_hEvent );
		m_hEvent = NULL;
	}
	CInputSystem::Shutdown();
}

void CInputSystemWin32::AttachToWindow( void* hWnd )
{
	CInputSystem::AttachToWindow( hWnd );

	m_ChainedWndProc = (WNDPROC)GetWindowLongPtrW( (HWND)hWnd, GWLP_WNDPROC );
	SetWindowLongPtrW( (HWND)hWnd, GWLP_WNDPROC, (LONG_PTR)InputSystemWindowProc );

	if ( m_bRawInputSupported )
	{
		RAWINPUTDEVICE Rid[1];
		Rid[0].usUsagePage = 0x01;
		Rid[0].usUsage = 0x02;
		Rid[0].dwFlags = RIDEV_INPUTSINK;
		Rid[0].hwndTarget = (HWND)m_hAttachedHWnd;

		if ( !pfnRegisterRawInputDevices( Rid, ARRAYSIZE( Rid ), sizeof( Rid[0] ) ) )
		{
			Warning( "Inputsystem failed to hook raw mouse input for window.\n" );
		}
	}
}

#ifdef BMS_WIN32_INPUT
#include "inputsystem_mouse.inl"
#endif

void CInputSystemWin32::DetachFromWindow()
{
	if ( !m_hAttachedHWnd )
		return;

	if ( m_ChainedWndProc )
	{
		SetWindowLongPtrW( (HWND)m_hAttachedHWnd, GWLP_WNDPROC, (LONG_PTR)m_ChainedWndProc );
		m_ChainedWndProc = NULL;
	}

	CInputSystem::DetachFromWindow();
}

void CInputSystemWin32::SleepUntilInput( int nMaxSleepTimeMS )
{
	if ( nMaxSleepTimeMS < 0 )
	{
		nMaxSleepTimeMS = INFINITE;
	}

	MsgWaitForMultipleObjects( 1, &m_hEvent, FALSE, nMaxSleepTimeMS, QS_ALLEVENTS );
}

void CInputSystemWin32::SetCursorPosition( int x, int y )
{
	if ( !m_hAttachedHWnd )
		return;

	POINT pt;
	pt.x = x; pt.y = y;
	ClientToScreen( (HWND)m_hAttachedHWnd, &pt );
	SetCursorPos( pt.x, pt.y );

	CInputSystem::SetCursorPosition( x, y );
}

void CInputSystemWin32::PollInputState_Platform()
{
	if ( m_bPumpEnabled )
	{
		MSG msg;
		while ( PeekMessage( &msg, NULL, 0, 0, PM_REMOVE ) )
		{
			if ( msg.message == WM_QUIT )
			{
				PostEvent( IE_Quit, m_nLastSampleTick );
				break;
			}

			TranslateMessage( &msg );
			DispatchMessage( &msg );
		}

		SetupFPUControlWord();
	}
}

inline LRESULT CInputSystemWin32::ChainWindowMessage( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	if ( m_ChainedWndProc )
		return CallWindowProc( m_ChainedWndProc, hwnd, uMsg, wParam, lParam );
	return 0;
}

LRESULT CInputSystemWin32::WindowProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	if ( !m_bEnabled )
		return ChainWindowMessage( hwnd, uMsg, wParam, lParam );

	if ( hwnd != m_hAttachedHWnd )
		return ChainWindowMessage( hwnd, uMsg, wParam, lParam );

	if ( uMsg != WM_MOUSEMOVE && uMsg != WM_INPUT )
	{
		bool bMouseMsg = ( uMsg >= WM_MOUSEFIRST && uMsg <= WM_MOUSELAST );
		bool bKeyMsg = ( uMsg >= WM_KEYFIRST && uMsg <= WM_KEYLAST );
		if ( bMouseMsg || bKeyMsg )
		{
			m_nLastInputSource = INPUT_SOURCE_KEYBOARD_MOUSE;
		}
	}

	InputState_t &state = m_InputState[ m_bIsPolling ];
	switch ( uMsg )
	{
	case WM_ACTIVATEAPP:
		if ( hwnd == m_hAttachedHWnd )
		{
			bool bActivated = ( wParam == 1 );
			if ( !bActivated )
			{
				ResetInputState();
			}
		}
		break;

	case WM_LBUTTONDOWN:
		{
			ETWMouseDown( 0, (short)LOWORD(lParam), (short)HIWORD(lParam) );
			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam, MOUSE_LEFT, true ) );
		}
		break;

	case WM_LBUTTONUP:
		{
			ETWMouseUp( 0, (short)LOWORD(lParam), (short)HIWORD(lParam) );
			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam, MOUSE_LEFT, false ) );
		}
		break;

	case WM_RBUTTONDOWN:
		{
			ETWMouseDown( 2, (short)LOWORD(lParam), (short)HIWORD(lParam) );
			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam, MOUSE_RIGHT, true ) );
		}
		break;

	case WM_RBUTTONUP:
		{
			ETWMouseUp( 2, (short)LOWORD(lParam), (short)HIWORD(lParam) );
			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam, MOUSE_RIGHT, false ) );
		}
		break;

	case WM_MBUTTONDOWN:
		{
			ETWMouseDown( 1, (short)LOWORD(lParam), (short)HIWORD(lParam) );
			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam, MOUSE_MIDDLE, true ) );
		}
		break;

	case WM_MBUTTONUP:
		{
			ETWMouseUp( 1, (short)LOWORD(lParam), (short)HIWORD(lParam) );
			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam, MOUSE_MIDDLE, false ) );
		}
		break;

	case WM_LBUTTONDBLCLK:
		{
			ETWMouseDown( 0, (short)LOWORD(lParam), (short)HIWORD(lParam) );
			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam, MOUSE_LEFT, true ), MOUSE_LEFT );
		}
		break;

	case WM_RBUTTONDBLCLK:
		{
			ETWMouseDown( 2, (short)LOWORD(lParam), (short)HIWORD(lParam) );
			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam, MOUSE_RIGHT, true ), MOUSE_RIGHT );
		}
		break;

	case WM_MBUTTONDBLCLK:
		{
			ETWMouseDown( 1, (short)LOWORD(lParam), (short)HIWORD(lParam) );
			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam, MOUSE_MIDDLE, true ), MOUSE_MIDDLE );
		}
		break;

	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
		{
			if ( !( lParam & ( 1<<30 ) ) )
			{
				ButtonCode_t virtualCode = ButtonCode_VirtualKeyToButtonCode( wParam );
				ButtonCode_t scanCode = ButtonCode_ScanCodeToButtonCode( lParam );
				PostButtonPressedEvent( IE_ButtonPressed, m_nLastSampleTick, scanCode, virtualCode );

				ETWKeyDown( scanCode, virtualCode, ButtonCodeToString( virtualCode ) );

				if ( scanCode == KEY_CAPSLOCK || scanCode == KEY_SCROLLLOCK || scanCode == KEY_NUMLOCK )
				{
					int nVirtualKey;
					ButtonCode_t toggleCode;
					switch( scanCode )
					{
					default: case KEY_CAPSLOCK: nVirtualKey = VK_CAPITAL; toggleCode = KEY_CAPSLOCKTOGGLE; break;
					case KEY_SCROLLLOCK: nVirtualKey = VK_SCROLL; toggleCode = KEY_SCROLLLOCKTOGGLE; break;
					case KEY_NUMLOCK: nVirtualKey = VK_NUMLOCK; toggleCode = KEY_NUMLOCKTOGGLE; break;
					};

					SHORT wState = GetKeyState( nVirtualKey );
					bool bToggleState = ( wState & 0x1 ) != 0;
					PostButtonPressedEvent( bToggleState ? IE_ButtonPressed : IE_ButtonReleased, m_nLastSampleTick, toggleCode, toggleCode );
				}
			}
		}
		break;

	case WM_KEYUP:
	case WM_SYSKEYUP:
		{
			ButtonCode_t virtualCode = ButtonCode_VirtualKeyToButtonCode( wParam );
			ButtonCode_t scanCode = ButtonCode_ScanCodeToButtonCode( lParam );
			PostButtonReleasedEvent( IE_ButtonReleased, m_nLastSampleTick, scanCode, virtualCode );
		}
		break;

	case WM_MOUSEWHEEL:
		{
			ButtonCode_t code = (short)HIWORD( wParam ) > 0 ? MOUSE_WHEEL_UP : MOUSE_WHEEL_DOWN;
			state.m_ButtonPressedTick[ code ] = state.m_ButtonReleasedTick[ code ] = m_nLastSampleTick;
			PostEvent( IE_ButtonPressed, m_nLastSampleTick, code, code );
			PostEvent( IE_ButtonReleased, m_nLastSampleTick, code, code );

			state.m_pAnalogDelta[ MOUSE_WHEEL ] = ( (short)HIWORD(wParam) ) / WHEEL_DELTA;
			state.m_pAnalogValue[ MOUSE_WHEEL ] += state.m_pAnalogDelta[ MOUSE_WHEEL ];
			PostEvent( IE_AnalogValueChanged, m_nLastSampleTick, MOUSE_WHEEL, state.m_pAnalogValue[ MOUSE_WHEEL ], state.m_pAnalogDelta[ MOUSE_WHEEL ] );
		}
		break;

	case WM_INPUT:
		{
			if ( m_bRawInputSupported )
			{
				UINT dwSize = 40;
				static BYTE lpb[40];

				pfnGetRawInputData((HRAWINPUT)lParam, RID_INPUT, lpb, &dwSize, sizeof(RAWINPUTHEADER));

				RAWINPUT* raw = (RAWINPUT*)lpb;
				if (raw->header.dwType == RIM_TYPEMOUSE)
				{
					m_mouseRawAccumX += raw->data.mouse.lLastX;
					m_mouseRawAccumY += raw->data.mouse.lLastY;
				}
			}
		}
		break;

	case WM_MOUSEMOVE:
		{
			UpdateMousePositionState( state, (short)LOWORD(lParam), (short)HIWORD(lParam) );

			UpdateMouseButtonState( ButtonMaskFromMouseWParam( wParam ) );
		}
		break;
	}

	if ( uMsg == m_uiMouseWheel )
	{
		m_nLastInputSource = INPUT_SOURCE_KEYBOARD_MOUSE;
		ButtonCode_t code = ( ( int )wParam ) > 0 ? MOUSE_WHEEL_UP : MOUSE_WHEEL_DOWN;
		state.m_ButtonPressedTick[ code ] = state.m_ButtonReleasedTick[ code ] = m_nLastSampleTick;
		PostEvent( IE_ButtonPressed, m_nLastSampleTick, code, code );
		PostEvent( IE_ButtonReleased, m_nLastSampleTick, code, code );

		state.m_pAnalogDelta[ MOUSE_WHEEL ] = ( ( int )wParam ) / WHEEL_DELTA;
		state.m_pAnalogValue[ MOUSE_WHEEL ] += state.m_pAnalogDelta[ MOUSE_WHEEL ];
		PostEvent( IE_AnalogValueChanged, m_nLastSampleTick, MOUSE_WHEEL, state.m_pAnalogValue[ MOUSE_WHEEL ], state.m_pAnalogDelta[ MOUSE_WHEEL ] );
	}

	return ChainWindowMessage( hwnd, uMsg, wParam, lParam );
}

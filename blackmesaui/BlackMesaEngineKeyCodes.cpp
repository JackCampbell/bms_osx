//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Translation between engine button codes and Qt key codes
//
//===========================================================================//

#include "BlackMesaEngineKeyCodes.h"
#include "BlackMesaUIEngineClient.h"

#include <QMap>

static QMap<int, int> s_sourceEngineKeyCodesMapping;

Qt::KeyboardModifier translateQtKeyToKeyboardModifier( int qtKey )
{
#if defined( _WIN32 ) && defined( _M_IX86 )
	Qt::KeyboardModifier modifier = Qt::NoModifier;
	switch ( qtKey )
	{
	case Qt::Key_Shift:
		modifier = Qt::ShiftModifier;
		break;
	case Qt::Key_Control:
		modifier = Qt::ControlModifier;
		break;
	case Qt::Key_Alt:
		modifier = Qt::AltModifier;
		break;
	case Qt::Key_Meta:
		modifier = Qt::MetaModifier;
		break;
	}
	return modifier;
#else
	switch ( qtKey )
	{
	case Qt::Key_Shift:
		return Qt::ShiftModifier;
	case Qt::Key_Control:
		return Qt::ControlModifier;
	case Qt::Key_Meta:
		return Qt::MetaModifier;
	case Qt::Key_Alt:
		return Qt::AltModifier;
	default:
		return Qt::NoModifier;
	}
#endif
}

// What QML Keys handlers receive. Points that surprise theme authors:
//   Enter is Key_Enter, never Key_Return, so Keys.onReturnPressed doesn't fire.
//   The ` key is Key_AsciiTilde. Keypad digits are the same as the number row.
//   Controller buttons arrive as keys: A Enter, B Backspace, X X, Y Y, bumpers A and D, Back R, stick clicks F (left)
//   and C (right), pad directions as arrows. Start, triggers and sticks aren't mapped and arrive as Key_unknown.
void initializeSourceEngineKeyCodesMapping()
{
	if ( !s_sourceEngineKeyCodesMapping.isEmpty() )
		return;

	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_0] = Qt::Key_0;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_1] = Qt::Key_1;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_2] = Qt::Key_2;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_3] = Qt::Key_3;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_4] = Qt::Key_4;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_5] = Qt::Key_5;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_6] = Qt::Key_6;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_7] = Qt::Key_7;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_8] = Qt::Key_8;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_9] = Qt::Key_9;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_A] = Qt::Key_A;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_B] = Qt::Key_B;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_C] = Qt::Key_C;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_D] = Qt::Key_D;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_E] = Qt::Key_E;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F] = Qt::Key_F;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_G] = Qt::Key_G;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_H] = Qt::Key_H;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_I] = Qt::Key_I;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_J] = Qt::Key_J;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_K] = Qt::Key_K;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_L] = Qt::Key_L;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_M] = Qt::Key_M;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_N] = Qt::Key_N;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_O] = Qt::Key_O;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_P] = Qt::Key_P;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_Q] = Qt::Key_Q;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_R] = Qt::Key_R;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_S] = Qt::Key_S;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_T] = Qt::Key_T;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_U] = Qt::Key_U;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_V] = Qt::Key_V;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_W] = Qt::Key_W;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_X] = Qt::Key_X;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_Y] = Qt::Key_Y;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_Z] = Qt::Key_Z;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_0] = Qt::Key_0;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_1] = Qt::Key_1;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_2] = Qt::Key_2;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_3] = Qt::Key_3;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_4] = Qt::Key_4;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_5] = Qt::Key_5;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_6] = Qt::Key_6;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_7] = Qt::Key_7;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_8] = Qt::Key_8;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_9] = Qt::Key_9;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_DIVIDE] = Qt::Key_Slash;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_MULTIPLY] = Qt::Key_Asterisk;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_MINUS] = Qt::Key_Minus;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_PLUS] = Qt::Key_Plus;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_ENTER] = Qt::Key_Enter;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAD_DECIMAL] = Qt::Key_Period;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_LBRACKET] = Qt::Key_BracketLeft;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_RBRACKET] = Qt::Key_BracketRight;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_SEMICOLON] = Qt::Key_Semicolon;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_APOSTROPHE] = Qt::Key_Apostrophe;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_BACKQUOTE] = Qt::Key_AsciiTilde;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_COMMA] = Qt::Key_Comma;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PERIOD] = Qt::Key_Period;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_SLASH] = Qt::Key_Slash;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_BACKSLASH] = Qt::Key_Backslash;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_MINUS] = Qt::Key_Minus;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_EQUAL] = Qt::Key_Equal;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_ENTER] = Qt::Key_Enter;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_SPACE] = Qt::Key_Space;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_BACKSPACE] = Qt::Key_Backspace;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_TAB] = Qt::Key_Tab;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_CAPSLOCK] = Qt::Key_CapsLock;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_NUMLOCK] = Qt::Key_NumLock;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_ESCAPE] = Qt::Key_Escape;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_SCROLLLOCK] = Qt::Key_ScrollLock;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_INSERT] = Qt::Key_Insert;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_DELETE] = Qt::Key_Delete;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_HOME] = Qt::Key_Home;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_END] = Qt::Key_End;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAGEUP] = Qt::Key_PageUp;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_PAGEDOWN] = Qt::Key_PageDown;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_BREAK] = Qt::Key_Pause;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_LSHIFT] = Qt::Key_Shift;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_RSHIFT] = Qt::Key_Shift;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_LALT] = Qt::Key_Alt;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_RALT] = Qt::Key_Alt;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_LCONTROL] = Qt::Key_Control;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_RCONTROL] = Qt::Key_Control;
#ifdef Q_OS_MAC
	// Qt on macOS reads the Command key as Qt::Key_Control / Qt::ControlModifier: its standard shortcuts
	// (QKeySequence::Copy, Paste, Cut, SelectAll, Undo, ...) are ControlModifier there, so Command must arrive
	// that way or Cmd+C / Cmd+V do nothing in the QML console and text fields. The Control key stays
	// Key_Control as on Linux, so Ctrl+C / Ctrl+V keep working too.
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_LWIN] = Qt::Key_Control;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_RWIN] = Qt::Key_Control;
#else
#line 120
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_LWIN] = Qt::Key_Meta;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_RWIN] = Qt::Key_Meta;
#endif
#line 122
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_APP] = Qt::Key_Menu;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_UP] = Qt::Key_Up;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_LEFT] = Qt::Key_Left;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_DOWN] = Qt::Key_Down;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_RIGHT] = Qt::Key_Right;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F1] = Qt::Key_F1;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F2] = Qt::Key_F2;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F3] = Qt::Key_F3;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F4] = Qt::Key_F4;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F5] = Qt::Key_F5;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F6] = Qt::Key_F6;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F7] = Qt::Key_F7;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F8] = Qt::Key_F8;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F9] = Qt::Key_F9;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F10] = Qt::Key_F10;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F11] = Qt::Key_F11;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_F12] = Qt::Key_F12;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::MOUSE_LEFT] = Qt::LeftButton;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::MOUSE_RIGHT] = Qt::RightButton;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::MOUSE_MIDDLE] = Qt::MidButton;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::MOUSE_4] = Qt::BackButton;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::MOUSE_5] = Qt::ForwardButton;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::JOYSTICK_FIRST_POV_BUTTON] = Qt::Key_Up;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::JOYSTICK_LAST_POV_BUTTON] = Qt::Key_Left;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_DOWN] = Qt::Key_Down;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_RIGHT] = Qt::Key_Right;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::JOYSTICK_FIRST_BUTTON] = Qt::Key_Enter;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_B] = Qt::Key_Backspace;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_X] = Qt::Key_X;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_Y] = Qt::Key_Y;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_LEFT_SHOULDER] = Qt::Key_A;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_RIGHT_SHOULDER] = Qt::Key_D;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_BACK] = Qt::Key_R;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_STICK2] = Qt::Key_C;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::KEY_XBUTTON_STICK1] = Qt::Key_F;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_DPAD_UP] = Qt::Key_Up;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_DPAD_DOWN] = Qt::Key_Down;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_DPAD_LEFT] = Qt::Key_Left;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_DPAD_RIGHT] = Qt::Key_Right;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_FIRST_BUTTON] = Qt::Key_Enter;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_B] = Qt::Key_Backspace;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_X] = Qt::Key_X;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_Y] = Qt::Key_Y;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_F1] = Qt::Key_A;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_F2] = Qt::Key_D;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_SELECT] = Qt::Key_R;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_F3] = Qt::Key_C;
	s_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::STEAMCONTROLLER_F4] = Qt::Key_F;
}

int translateSourceEngineKeyCode( int sourceEngineKeyCode )
{
	initializeSourceEngineKeyCodesMapping();
	if ( !s_sourceEngineKeyCodesMapping.contains( sourceEngineKeyCode ) )
		return Qt::Key_unknown;

	return s_sourceEngineKeyCodesMapping[sourceEngineKeyCode];
}

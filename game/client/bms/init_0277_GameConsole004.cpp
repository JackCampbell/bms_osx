//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: IGameConsole for the engine; the console itself is a QML page (component-devconsole.qml in the theme).
//
//=============================================================================//

#include "cbase.h"
#include "GameUI/IGameConsole.h"
#include "bms_proxyui.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class ProxyGameConsole : public IGameConsole
{
public:
	ProxyGameConsole();
	virtual ~ProxyGameConsole();

	virtual void Activate();
	virtual void Initialize() {}
	virtual void Hide();
	virtual void Clear();
	virtual bool IsConsoleVisible() { return m_pState->m_bVisible; }
	virtual void SetParent( intp parent ) {}

private:
	struct ConsoleState_t
	{
		ConsoleState_t( ProxyGameConsole *pOwner );

		bool			m_bVisible;
		ProxyGameConsole	*m_pOwner;
	};

	ConsoleState_t *m_pState;
};

static ProxyGameConsole g_GameConsole;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( ProxyGameConsole, IGameConsole, GAMECONSOLE_INTERFACE_VERSION, g_GameConsole );

ProxyGameConsole::~ProxyGameConsole()
{
	delete m_pState;
}

void ProxyGameConsole::Activate()
{
	BMSGameUI()->ShowConsole();
	m_pState->m_bVisible = true;
}

void ProxyGameConsole::Hide()
{
	BMSGameUI()->HideConsole();
	m_pState->m_bVisible = false;
}

void ProxyGameConsole::Clear()
{
	BMSGameUI()->ClearConsole();
}

ProxyGameConsole &GameConsole()
{
	return g_GameConsole;
}

ProxyGameConsole::ConsoleState_t::ConsoleState_t( ProxyGameConsole *pOwner ) : m_bVisible( false ), m_pOwner( pOwner )
{
}

ProxyGameConsole::ProxyGameConsole()
{
	m_pState = new ConsoleState_t( this );
}

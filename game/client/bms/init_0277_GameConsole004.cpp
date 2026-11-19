//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: IGameConsole for the engine; the console itself lives in Black Mesa's UI.
//
//=============================================================================//

#include "cbase.h"
#include "GameUI/IGameConsole.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Black Mesa UI singleton (client link slot 278); only what this file uses.
class CBMSGameUI
{
public:
	void ShowConsole();
	void HideConsole();
	void ClearConsole();
};

extern CBMSGameUI *BMSGameUI();

class CGameConsole : public IGameConsole
{
public:
	CGameConsole();
	virtual ~CGameConsole();

	virtual void Activate();
	virtual void Initialize() {}
	virtual void Hide();
	virtual void Clear();
	virtual bool IsConsoleVisible() { return m_pState->m_bVisible; }
	virtual void SetParent( int parent ) {}

private:
	struct ConsoleState_t
	{
		ConsoleState_t( CGameConsole *pOwner );

		bool			m_bVisible;
		CGameConsole	*m_pOwner;
	};

	ConsoleState_t *m_pState;
};

static CGameConsole g_GameConsole;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CGameConsole, IGameConsole, GAMECONSOLE_INTERFACE_VERSION, g_GameConsole );

CGameConsole::~CGameConsole()
{
	delete m_pState;
}

void CGameConsole::Activate()
{
	BMSGameUI()->ShowConsole();
	m_pState->m_bVisible = true;
}

void CGameConsole::Hide()
{
	BMSGameUI()->HideConsole();
	m_pState->m_bVisible = false;
}

void CGameConsole::Clear()
{
	BMSGameUI()->ClearConsole();
}

CGameConsole &GameConsole()
{
	return g_GameConsole;
}

CGameConsole::ConsoleState_t::ConsoleState_t( CGameConsole *pOwner ) : m_bVisible( false ), m_pOwner( pOwner )
{
}

CGameConsole::CGameConsole()
{
	m_pState = new ConsoleState_t( this );
}

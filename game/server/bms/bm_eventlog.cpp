//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa game event log. Switched off: PrintEvent never writes anything.
//
//=============================================================================//

#include "cbase.h"
#include "../EventLog.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CBlackMesaEventLog : public CEventLog
{
private:
	typedef CEventLog BaseClass;

public:
	bool PrintEvent( IGameEvent * event )	// override virtual function
	{
		return false;
	}
};

CBlackMesaEventLog g_BlackMesaEventLog;

//-----------------------------------------------------------------------------
// Singleton access
//-----------------------------------------------------------------------------
IGameSystem* GameLogSystem()
{
	return &g_BlackMesaEventLog;
}

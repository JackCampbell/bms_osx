//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: game_round_start: fires OnRoundStart 0.5 s after a multiplayer round starts
//
//=============================================================================//

#include "cbase.h"
#include "GameEventListener.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CRoundStart : public CPointEntity, IGameEventListener2
{
public:
	DECLARE_CLASS( CRoundStart, CPointEntity );
	DECLARE_DATADESC();

	CRoundStart();
	virtual ~CRoundStart();

	virtual void FireGameEvent( IGameEvent *event );

private:
	COutputEvent m_outputOnRoundStart;
};

BEGIN_DATADESC( CRoundStart )
	DEFINE_OUTPUT( m_outputOnRoundStart, "OnRoundStart" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( game_round_start, CRoundStart );

CRoundStart::~CRoundStart()
{
	gameeventmanager->RemoveListener( this );
}

void CRoundStart::FireGameEvent( IGameEvent *event )
{
	m_outputOnRoundStart.FireOutput( this, this, 0.5f );
}

CRoundStart::CRoundStart()
{
	gameeventmanager->AddListener( this, "round_start", true );
}

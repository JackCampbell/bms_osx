//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "ai_basemarine.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_human_commander_health( "sk_human_commander_health", "0", 0 );

class CNPC_Human_Commander : public CAI_BaseMarine
{
public:
	DECLARE_CLASS( CNPC_Human_Commander, CAI_BaseMarine );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual bool IsCommander();
	virtual bool IsGrenadier();

	DEFINE_CUSTOM_AI;

private:
	#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad[5288 - sizeof( CAI_BaseMarine ) - 1];
#endif
	// sizeof 5288 (0x14a8)
};

void CNPC_Human_Commander::Spawn()
{
	BaseClass::Spawn();

	SetHealth( sk_human_commander_health.GetInt() );
	SetMaxHealth( sk_human_commander_health.GetInt() );
}

bool CNPC_Human_Commander::IsCommander()
{
	return true;
}

bool CNPC_Human_Commander::IsGrenadier()
{
	return true;
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_human_commander, CNPC_Human_Commander )
AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Human_Commander )	// base CAI_BaseMarine
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_human_commander, CNPC_Human_Commander );	// sizeof 5288



//========= Copyright Valve Corporation, All rights reserved. ============//

// npc_human_grunt: the ordinary marine. All the fighting code is in ai_basemarine.cpp; this file only sets the
// health (sk_human_grunt_health, 60 shipped, skill.cfg) and the head of shotgun marines.
#include "cbase.h"
#include "ai_basemarine.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_human_grunt_health( "sk_human_grunt_health", "0", 0 );

class CNPC_Human_Grunt : public CAI_BaseMarine
{
public:
	DECLARE_CLASS( CNPC_Human_Grunt, CAI_BaseMarine );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void PostNPCInit();

	DEFINE_CUSTOM_AI;

private:
	#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad[5288 - sizeof( CAI_BaseMarine ) - 1];
#endif
	// sizeof 5288 (0x14a8)
};

void CNPC_Human_Grunt::Spawn()
{
	BaseClass::Spawn();

	SetHealth( sk_human_grunt_health.GetInt() );
	SetMaxHealth( sk_human_grunt_health.GetInt() );
}

void CNPC_Human_Grunt::PostNPCInit()
{
	if ( GetActiveWeapon() && GetActiveWeapon()->ClassMatches( "weapon_shotgun" ) )
	{
		// Marines with a shotgun always get head 2.
		int iHead = FindBodygroupByName( "head" );
		if ( iHead >= 0 )
		{
			SetBodygroup( iHead, 2 );
		}
	}

	BaseClass::PostNPCInit();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_human_grunt, CNPC_Human_Grunt )
AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Human_Grunt )	// base CAI_BaseMarine
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_human_grunt, CNPC_Human_Grunt );	// sizeof 5288



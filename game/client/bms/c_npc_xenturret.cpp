//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Xen turret: tesla arcs queued from server messages.
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "fx.h"
#include "utllinkedlist.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Not used by the game: the server turret (npc_xenturret.cpp) has no network class of its own, so this class is never
// created and these cvars change nothing.

ConVar sk_xenturret_tesla_minBeam_count( "sk_xenturret_tesla_minBeam_count", "2", FCVAR_CHEAT );
ConVar sk_xenturret_tesla_maxBeam_count( "sk_xenturret_tesla_maxBeam_count", "9", FCVAR_CHEAT );
ConVar sk_xenturret_tesla_beamwidth_min( "sk_xenturret_tesla_beamwidth_min", "2", FCVAR_CHEAT );
ConVar sk_xenturret_tesla_beamwidth_max( "sk_xenturret_tesla_beamwidth_max", "4", FCVAR_CHEAT );
ConVar sk_xenturret_tesla_timeVisible( "sk_xenturret_tesla_timeVisible", "9", FCVAR_CHEAT );

#define XENTURRET_TESLA_SOUND	"bms_object/sparks/electrical_arc1.wav"
#define XENTURRET_TESLA_SPRITE	"sprites/physbeam.vmt"

class C_NPC_XenTurret : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_XenTurret, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	C_NPC_XenTurret();

	virtual void	Precache( void );
	virtual void	ClientThink( void );
	virtual void	ReceiveMessage( int classID, bf_read &msg );

private:
	CUtlLinkedList<CTeslaInfo, int> m_QueuedCommands;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_XenTurret, DT_NPC_XenTurret, CNPC_XenTurret )
END_RECV_TABLE()

C_NPC_XenTurret::C_NPC_XenTurret()
{
}

void C_NPC_XenTurret::Precache( void )
{
	PrecacheSound( XENTURRET_TESLA_SOUND );
	PrecacheMaterial( XENTURRET_TESLA_SPRITE );
}

void C_NPC_XenTurret::ClientThink( void )
{
	FOR_EACH_LL( m_QueuedCommands, i )
	{
		FX_Tesla( m_QueuedCommands[i] );
	}
	m_QueuedCommands.Purge();
	SetNextClientThink( CLIENT_THINK_NEVER );
}

void C_NPC_XenTurret::ReceiveMessage( int classID, bf_read &msg )
{
	CTeslaInfo teslaInfo;

	msg.ReadBitVec3Coord( teslaInfo.m_vPos );
	teslaInfo.m_vAngles.Init();

	teslaInfo.m_nEntIndex = msg.ReadShort();
	teslaInfo.m_flRadius = msg.ReadFloat();

	teslaInfo.m_vColor.x = ((unsigned char)msg.ReadChar()) / 255.0f;
	teslaInfo.m_vColor.y = ((unsigned char)msg.ReadChar()) / 255.0f;
	teslaInfo.m_vColor.z = ((unsigned char)msg.ReadChar()) / 255.0f;
	
	float flAlpha = 0;
	flAlpha = ((unsigned char)msg.ReadChar()) / 255.0f;

	teslaInfo.m_nBeams = RandomInt( sk_xenturret_tesla_minBeam_count.GetInt(), sk_xenturret_tesla_maxBeam_count.GetInt() );
	teslaInfo.m_flBeamWidth = RandomInt( sk_xenturret_tesla_beamwidth_min.GetInt(), sk_xenturret_tesla_beamwidth_max.GetInt() );
	teslaInfo.m_flTimeVisible = sk_xenturret_tesla_timeVisible.GetFloat();
	teslaInfo.m_pszSpriteName = XENTURRET_TESLA_SPRITE;

	EmitSound( XENTURRET_TESLA_SOUND );

	m_QueuedCommands.AddToTail( teslaInfo );
	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

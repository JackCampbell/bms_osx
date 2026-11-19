//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the female assassin (cloak fade).
//
//=============================================================================//

#include "cbase.h"
#include "c_npc_human_assassin.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_human_assassin_max_cloak_accumulative( "sk_human_assassin_max_cloak_accumulative", "8", FCVAR_REPLICATED | FCVAR_CHEAT );

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Human_Assassin, DT_NPC_Human_Assassin, CNPC_Human_Assassin )
END_RECV_TABLE()

void C_NPC_Human_Assassin::ClientThink( void )
{
	if ( m_flCloakTime > 0.0f )
	{
		m_flCloakTime = MAX( m_flCloakTime - 1000.0f * gpGlobals->frametime, 0.0f );
	}
}

void C_NPC_Human_Assassin::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

void C_NPC_Human_Assassin::ReceiveMessage( int classID, bf_read &msg )
{
	if ( classID != GetClientClass()->m_ClassID )
	{
		BaseClass::ReceiveMessage( classID, msg );
		return;
	}

	bool bAccumulate = msg.ReadByte() != 0;
	float flCloakTime = msg.ReadFloat();
	if ( bAccumulate )
	{
		m_flCloakTime = MIN( m_flCloakTime + sk_human_assassin_max_cloak_accumulative.GetFloat(), flCloakTime );
	}
	else
	{
		m_flCloakTime = flCloakTime;
	}

	m_CloakBlend.Init( 0.0f, 0.99f, m_flCloakTime, INTERP_SPLINE );
}

float C_NPC_Human_Assassin::GetCloakBlend( void )
{
	return m_CloakBlend.Interp( gpGlobals->curtime );
}

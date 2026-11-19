//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: The G-Man, misunderstood servant of the people
//
// $NoKeywords: $
//
//=============================================================================//

#include "cbase.h"
#include "npc_playercompanion.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: Scripted-sequence G-Man; can't be hurt and doesn't care about anyone.
//-----------------------------------------------------------------------------
class CNPC_GMan : public CNPC_PlayerCompanion
{
public:
	DECLARE_CLASS( CNPC_GMan, CNPC_PlayerCompanion );
	DECLARE_DATADESC();

	virtual void SelectModel()
	{
		SetModelName( AllocPooledString( "models/gman.mdl" ) );
	}

	virtual void Spawn()
	{
		BaseClass::Spawn();

		m_iHealth = 1;
		NPCInit();
		m_takedamage = DAMAGE_NO;
	}

	virtual Class_T Classify() { return CLASS_PLAYER_ALLY_VITAL; }
	virtual Disposition_t IRelationType( CBaseEntity *pTarget ) { return D_NU; }
	virtual int GetSoundInterests() { return NULL; }

	virtual void TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
	{
		m_fNoDamageDecal = true;
	}
};

BEGIN_DATADESC( CNPC_GMan )
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_gman, CNPC_GMan );

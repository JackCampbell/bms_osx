//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Snark nest thrown by grunts (npc_alien_grunt_elite); bursts into 5 snarks at the first thing it hits, or
//			when shot (1 health). The snarks treat the grunt that threw it as a friend.
//
//=============================================================================//

#include "cbase.h"
#include "ai_basenpc.h"
#include "particle_parse.h"
#include "hl2_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SNARK_NEST_MODEL		"models/xenians/snarknest.mdl"
#define SNARK_NEST_SNARK_COUNT	5

class CItem_SnarkGrenade : public CBaseAnimating
{
public:
	DECLARE_CLASS( CItem_SnarkGrenade, CBaseAnimating );

	CItem_SnarkGrenade()
	{
		m_bReleasedSnarks = false;
	}

	virtual void Precache()
	{
		PrecacheParticleSystem( "snark_hive_explode" );
		PrecacheParticleSystem( "snark_hive_explode_trail" );
		PrecacheModel( SNARK_NEST_MODEL );
		UTIL_PrecacheOther( "npc_snark" );

		BaseClass::Precache();
	}

	virtual void Spawn()
	{
		Precache();

		BaseClass::Spawn();

		m_takedamage = DAMAGE_YES;
		m_iHealth = 1;

		SetModel( SNARK_NEST_MODEL );
		UTIL_SetSize( this, Vector( -2, -2, -2 ), Vector( 2, 2, 2 ) );
		SetCollisionGroup( 25 );	// BMSCOLLISION_GROUP_GRENADE
		VPhysicsInitNormal( SOLID_BBOX, 0, false );
	}

	virtual int BloodColor() { return BLOOD_COLOR_YELLOW; }

	virtual void Event_Killed( const CTakeDamageInfo &info )
	{
		DispatchParticleEffect( "snark_hive_explode", GetAbsOrigin(), GetAbsAngles() );
		ReleaseSnarks();
		BaseClass::Event_Killed( info );
	}

	virtual void VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
	{
		DispatchParticleEffect( "snark_hive_explode", GetAbsOrigin(), GetAbsAngles() );
		ReleaseSnarks();
		Remove();
	}

	// Index into the ammo names of bms_shareddefs.cpp
	virtual int GetAmmoID() const { return 12; }	// 12 = "snark"; nothing calls this

private:
	void ReleaseSnarks()
	{
		if ( m_bReleasedSnarks )
			return;
		m_bReleasedSnarks = true;

		for ( int i = 0; i < SNARK_NEST_SNARK_COUNT; i++ )
		{
			Vector vecOffset;
			vecOffset.x = RandomFloat( -10.0f, 10.0f );
			vecOffset.y = RandomFloat( -10.0f, 10.0f );
			vecOffset.z = 10.0f;
			CBaseEntity *pSnark = CBaseEntity::Create( "npc_snark", GetAbsOrigin() + vecOffset, GetAbsAngles(), this );
			if ( !pSnark )
				continue;

			Vector vecVelocity;
			vecVelocity.Random( -1.0f, 1.0f );
			vecVelocity.z = 1.0f;
			VectorNormalize( vecVelocity );
			pSnark->ApplyLocalVelocityImpulse( vecVelocity * 250.0f );
			pSnark->ApplyLocalAngularVelocityImpulse( Vector( 250, 0, 200 ) );
			pSnark->SetGravity( UTIL_ScaleForGravity( 600.0f ) );

			CAI_BaseNPC *pNPC = dynamic_cast<CAI_BaseNPC *>( pSnark );
			if ( pNPC )
			{
				pNPC->AddEntityRelationship( GetOwnerEntity(), D_LI, 99 );
			}

			DispatchParticleEffect( "snark_hive_explode_trail", PATTACH_ABSORIGIN_FOLLOW, pSnark );
		}
	}

	bool m_bReleasedSnarks;
};

LINK_ENTITY_TO_CLASS( item_snark_grenade, CItem_SnarkGrenade );

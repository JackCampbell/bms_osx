//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The bolt of the crossbow in single player: a fast visible bullet that never drops, adapted from HL2's
//			sniper bullet.
//
//=============================================================================//

#include "cbase.h"
#include "bms_tracerbullet.h"
#include "ammodef.h"
#include "player_pickup.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DATADESC( CTracerBullet )
	DEFINE_FIELD( m_SoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_AmmoType, FIELD_INTEGER ),
	DEFINE_FIELD( m_PenetratedAmmoType, FIELD_INTEGER ),
	DEFINE_FIELD( m_fActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iImpacts, FIELD_INTEGER ),
	DEFINE_FIELD( m_vecOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecDir, FIELD_VECTOR ),
	DEFINE_FIELD( m_flLastThink, FIELD_TIME ),
	DEFINE_FIELD( m_Speed, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecStart, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecEnd, FIELD_VECTOR ),

	// Function Pointers
	DEFINE_FUNCTION( BulletThink ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( tracerbullet, CTracerBullet );

//---------------------------------------------------------
//---------------------------------------------------------
void CTracerBullet::Spawn()
{
	BaseClass::Spawn();

	Precache();
}

//---------------------------------------------------------
//---------------------------------------------------------
void CTracerBullet::Precache()
{
	PrecacheScriptSound( "NPC_Sniper.SonicBoom" );
}

//---------------------------------------------------------
//---------------------------------------------------------
void CTracerBullet::BulletThink( void )
{
	// Set the bullet up to think again.
	SetNextThink( gpGlobals->curtime + 0.05 );

	if( !GetOwnerEntity() )
	{
		// Owner died!
		Stop();
		return;
	}

	if( gpGlobals->curtime >= m_SoundTime )
	{
		// See if it's time to make the sonic boom.
		CPASAttenuationFilter filter( this, ATTN_NONE );
		EmitSound( filter, entindex(), "NPC_Sniper.SonicBoom" );

		// No way the bullet will live this long.
		m_SoundTime = 1e9;
	}

	// Trace this timeslice of the bullet.
	Vector vecStart;
	Vector vecEnd;
	float flInterval;

	flInterval = gpGlobals->curtime - GetLastThink();
	vecStart = GetAbsOrigin();
	vecEnd = vecStart + ( m_vecDir * (m_Speed * flInterval) );
	float flDist = (vecStart - vecEnd).Length();

	trace_t tr;
	UTIL_TraceLine( vecStart, vecEnd, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

	if( tr.fraction != 1.0 )
	{
		// This slice of bullet will hit something.
		// This also does damage: one SniperRound (shipped: 20, skill.cfg) on top of the bolt damage below
		GetOwnerEntity()->FireBullets( 1, vecStart, m_vecDir, vec3_origin, flDist, m_AmmoType, 0 );
		m_iImpacts++;

		if( tr.m_pEnt && tr.m_pEnt->VPhysicsGetObject() )
		{
			if( tr.m_pEnt->VPhysicsGetObject()->GetGameFlags() & FVPHYSICS_PLAYER_HELD )
			{
				Pickup_ForcePlayerToDropThisObject( tr.m_pEnt );
			}
		}

		if( tr.m_pEnt )
		{
			ClearMultiDamage();
			CTakeDamageInfo info( this, GetOwnerEntity(), m_flDamage, DMG_BULLET );
			CalculateMeleeDamageForce( &info, m_vecDir * m_Speed, tr.endpos, RandomFloat( 0.125f, 0.375f ) );
			tr.m_pEnt->DispatchTraceAttack( info, m_vecDir, &tr );
			ApplyMultiDamage();

			if( !tr.m_pEnt->IsWorld() )
			{
				UTIL_Remove( m_pBolt );
				m_pBolt = NULL;
			}
		}

		Stop();

		SetAbsOrigin( tr.endpos );
		if( m_pBolt )
		{
			m_pBolt->SetAbsOrigin( tr.endpos );
		}
		return;
	}

	SetAbsOrigin( vecEnd );
	if( m_pBolt )
	{
		m_pBolt->SetAbsOrigin( vecEnd );
	}
}

//=========================================================
//=========================================================
bool CTracerBullet::Start( const Vector &vecOrigin, const Vector &vecTarget, CBaseEntity *pOwner, float flSpeed, float flDamage )
{
	m_flLastThink = gpGlobals->curtime;
	m_flDamage = flDamage;

	if( m_AmmoType == -1 )
	{
		// This guy doesn't have a REAL weapon, per say, but he does fire
		// sniper rounds. Since there's no weapon to index the ammo type,
		// do it manually here.
		m_AmmoType = GetAmmoDef()->Index("SniperRound"); 

		// This is the bullet that is used for all subsequent FireBullets() calls after the first
		// call penetrates a surface and keeps going.
		// Never used: bolts do not go through things
		m_PenetratedAmmoType = GetAmmoDef()->Index("SniperPenetratedRound");
	}
	
	if( m_fActive )
	{
		return false;
	}

	SetOwnerEntity( pOwner );

	UTIL_SetOrigin( this, vecOrigin );

	m_vecDir = vecTarget - vecOrigin;
	VectorNormalize( m_vecDir );

	// Set speed;
	m_Speed = flSpeed;

	// Start the tracer here, and tell it to end at the end of the last trace
	// the trace comes from the loop above that does penetration.
	trace_t tr;
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + m_vecDir * MAX_TRACE_LENGTH, MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );
	UTIL_Tracer( vecOrigin, tr.endpos, 0, TRACER_DONT_USE_ATTACHMENT, m_Speed, true );

	// The bolt you see. It stays in the wall for 30 s, or disappears at once if it hit an entity.
	m_pBolt = CreateEntityByName( "prop_dynamic" );
	m_pBolt->SetModel( "models/weapons/crossbow_bolt.mdl" );
	m_pBolt->SetAbsOrigin( GetAbsOrigin() );
	m_pBolt->SetSolid( SOLID_NONE );

	QAngle angBolt;
	VectorAngles( m_vecDir, angBolt );
	m_pBolt->SetAbsAngles( angBolt );

	float flElapsedTime = ( (tr.startpos - tr.endpos).Length() / m_Speed );
	m_SoundTime = gpGlobals->curtime + flElapsedTime * 0.5;
	
	SetThink( &CTracerBullet::BulletThink );
	SetNextThink( gpGlobals->curtime );
	m_fActive = true;
	return true;
}

//---------------------------------------------------------
//---------------------------------------------------------
void CTracerBullet::Stop( void )
{
	// The bullet doesn't retire immediately because it still has a sound
	// in the world that is relying on the bullet's position as a react origin.
	// So stick around for another second or so.
	SetThink( &CBaseEntity::SUB_Remove );
	SetNextThink( gpGlobals->curtime + 1.0 );

	if( m_pBolt )
	{
		m_pBolt->SetThink( &CBaseEntity::SUB_Remove );
		m_pBolt->SetNextThink( gpGlobals->curtime + 30.0f );
	}
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: prop_ragdoll and physics_prop_ragdoll: ragdolls that live on the server. They come from maps and
//			from CreateServerRagdoll(). Normal NPC corpses are client ragdolls instead, see
//			bms/c_bms_clientragdoll.cpp.
//			100 health unless the map sets "health". Any damage wears it down, but only the types in
//			CanTakeDamage() can finish it off.
//
//=============================================================================//

#include "cbase.h"
#include "prop_breakable_ragdoll.h"
#include "props.h"
#include "props_shared.h"
#include "physics_collisionevent.h"
#include "bms_hitgroup_special.h"
#include "bms_player.h"
#include "particle_parse.h"
#include "vphysics/constraints.h"
#include "tier1/callqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern CBaseEntity *BreakModelCreateSingle( CBaseEntity *pOwner, breakmodel_t *pModel, const Vector &position,
	const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, int nSkin, const breakablepropparams_t &params, bool bNoGibManager );

// Chance from 0 to 1 that a blast or energy beam hit that would destroy the ragdoll really does. Rolled per hit.
ConVar gib_ragdoll_blast_chance( "gib_ragdoll_blast_chance", "0.75", FCVAR_ARCHIVE );
ConVar gib_ragdoll_energy_chance( "gib_ragdoll_energy_chance", "0.075", FCVAR_ARCHIVE );

#define RAGDOLL_COORD_MAX	16383.9375f

static inline void ClampCoordAxis( float &flVal )
{
	if ( !IsFinite( flVal ) )
	{
		flVal = -RAGDOLL_COORD_MAX;
		return;
	}
#ifdef _MSC_VER
	flVal = Clamp( flVal, -RAGDOLL_COORD_MAX, RAGDOLL_COORD_MAX );
#else
	flVal = Max( Min( flVal, RAGDOLL_COORD_MAX ), -RAGDOLL_COORD_MAX );
#endif
}

static inline Vector ClampRagdollCoord( const Vector &vecIn )
{
	Vector vecOut = vecIn;
	for ( int i = 0; i < 3; i++ )
	{
		ClampCoordAxis( vecOut[i] );
	}
	return vecOut;
}

#ifndef _MSC_VER
static inline Vector ClampGibForce( const Vector &vecForce )
{
	if ( !vecForce.IsValid() )
		return vec3_origin;
	if ( vecForce.Length() > 0.0f )
		return vecForce.Normalized() * MIN( vecForce.Length(), 65536.0f );
	return vec3_origin;
}

static inline void ApplyRagdollGibForce( IPhysicsObject *pPhys, const CTakeDamageInfo &info );
#endif


BEGIN_DATADESC( CPropBreakableRagdoll )
	DEFINE_FIELD( m_bPropGib, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iBloodColor, FIELD_INTEGER ),
	DEFINE_FIELD( m_iObjectCaps, FIELD_INTEGER ),
	DEFINE_FIELD( m_bCanCreateBloodPool, FIELD_BOOLEAN ),

	// Lets the ragdoll leave one blood pool. It also means the ragdoll can never gib again.
	DEFINE_INPUTFUNC( FIELD_VOID, "AllowBloodPool", InputAllowBloodPool ),

	DEFINE_THINKFUNC( BloodPoolThink ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( physics_prop_ragdoll, CPropBreakableRagdoll );
LINK_ENTITY_TO_CLASS( prop_ragdoll, CPropBreakableRagdoll );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPropBreakableRagdoll::ObjectCaps( void )
{
	return m_iObjectCaps | 0x00000800;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropBreakableRagdoll::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = ToBasePlayer( pActivator );
	if ( pPlayer )
	{
		pPlayer->PickupObject( this );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPropBreakableRagdoll::BloodColor( void )
{
	return m_iBloodColor;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Only asked about a hit that would destroy the ragdoll. To let every weapon gib map ragdolls, return true
// here once m_bPropGib has been checked.
bool CPropBreakableRagdoll::CanTakeDamage( const CTakeDamageInfo &info )
{
	if ( !m_bPropGib )
		return false;

	if ( info.GetDamageType() & ( DMG_ALWAYSGIB | DMG_DISSOLVE ) )
		return true;

	if ( info.GetDamageType() & DMG_BLAST )
	{
		// Blasts not caused by a player or NPC (env_explosion and so on) always work
		if ( info.GetInflictor() && !info.GetAttacker()->IsPlayer() && !info.GetAttacker()->IsNPC() )
			return true;

		return RandomFloat( 0.0f, 1.0f ) < gib_ragdoll_blast_chance.GetFloat();
	}

	if ( info.GetDamageType() & DMG_ENERGYBEAM )
		return RandomFloat( 0.0f, 1.0f ) < gib_ragdoll_energy_chance.GetFloat();

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropBreakableRagdoll::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	CTakeDamageInfo subInfo = info;

	int iHitGroup = HitGroupFromPhysicsBone( ptr->physicsbone );
	ptr->hitgroup = iHitGroup;
	bool bSpecialHitGroup = ( iHitGroup & HITGROUP_SPECIAL_FLAG ) != 0;
	if ( iHitGroup > HITGROUP_GEAR )
	{
		DoHitBoxGroupSpecial( this, &subInfo, vecDir, ptr );
	}

	AddMultiDamage( subInfo, this );

	if ( m_iBloodColor != DONT_BLEED && !bSpecialHitGroup )
	{
		SpawnBlood( ptr->endpos, vecDir, m_iBloodColor, subInfo.GetDamage() );
		TraceBleed( m_iBloodColor, vecDir, ptr, subInfo.GetDamageType() );
	}

	SetupBloodPool();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Waits until the ragdoll lies still. If the ground isn't level it gives up until the next hit.
void CPropBreakableRagdoll::BloodPoolThink( void )
{
	trace_t tr;
	SetNextThink( gpGlobals->curtime + 1.0f );

	if ( GetAbsVelocity().LengthSqr() >= 1.0f )
		return;

	if ( UTIL_IsGroundLevel( 32.0f, GetAbsOrigin(), 32.0f, MASK_SOLID_BRUSHONLY, this, false ) )
	{
		QAngle angles;
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() - Vector( 0, 0, 32 ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_DEBRIS, &tr );

		if ( !tr.startsolid && tr.fraction != 1.0f && tr.DidHitWorld() )
		{
			VectorAngles( tr.plane.normal, angles );
			Vector vecOrigin = tr.endpos;

			switch ( BloodColor() )
			{
			// Yellow blood uses the green pool and the other way round
			case BLOOD_COLOR_YELLOW:
				DispatchParticleEffect( "corpse_bleedout_green", vecOrigin, angles, this );
				break;
			case BLOOD_COLOR_GREEN:
				DispatchParticleEffect( "corpse_bleedout_yellow", vecOrigin, angles, this );
				break;
			default:
				DispatchParticleEffect( "corpse_bleedout_red", vecOrigin, angles, this );
				break;
			}

			SetThink( NULL );
			m_bCanCreateBloodPool = false;
			return;
		}
	}

	SetThink( NULL );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropBreakableRagdoll::InputAllowBloodPool( inputdata_t &inputdata )
{
	if ( BloodColor() != DONT_BLEED )
	{
		m_bCanCreateBloodPool = true;
		SetupBloodPool();
	}

	m_bPropGib = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPropBreakableRagdoll::HitGroupFromPhysicsBone( int iPhysicsBone )
{
	int i = m_HitGroupMap.Find( iPhysicsBone );
	if ( i != m_HitGroupMap.InvalidIndex() )
		return m_HitGroupMap[i];

	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropBreakableRagdoll::SetupBloodPool( void )
{
	if ( m_bCanCreateBloodPool && !m_pfnThink )
	{
		SetThink( &CPropBreakableRagdoll::BloodPoolThink );
		SetNextThink( gpGlobals->curtime + 1.0f );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPropBreakableRagdoll::ContainsHitGroup( CBaseAnimating *pAnimating, int iHitGroup )
{
	CStudioHdr *pStudioHdr = pAnimating->GetModelPtr();
	if ( !pStudioHdr )
		return false;

	mstudiohitboxset_t *set = pStudioHdr->pHitboxSet( pAnimating->m_nHitboxSet );
	if ( !set )
		return false;

	for ( int i = 0; i < set->numhitboxes; i++ )
	{
		if ( set->pHitbox( i )->group == iHitGroup )
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPropBreakableRagdoll::BloodColorFromRagdoll( ragdoll_t *pRagdoll )
{
	if ( pRagdoll && pRagdoll->listCount && pRagdoll->list[0].pObject )
	{
		int iMaterial = pRagdoll->list[0].pObject->GetMaterialIndex();
		if ( physprops->GetSurfaceIndex( "flesh" ) == iMaterial )
			return BLOOD_COLOR_RED;
		if ( physprops->GetSurfaceIndex( "zombieflesh" ) == iMaterial )
			return BLOOD_COLOR_YELLOW;
		if ( physprops->GetSurfaceIndex( "alienflesh" ) == iMaterial )
			return BLOOD_COLOR_GREEN;
	}

	return DONT_BLEED;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Nothing calls this
float CPropBreakableRagdoll::VPhysicsGetTotalMass( CBaseEntity *pEntity )
{
	IPhysicsObject *pList[VPHYSICS_MAX_OBJECT_LIST_COUNT];
	int count = pEntity->VPhysicsGetObjectList( pList, ARRAYSIZE( pList ) );

	float flMass = 0.001953125f;
	for ( int i = count - 1; i >= 0; i-- )
	{
		flMass += pList[i]->GetMass();
	}

	return flMass;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPropBreakableRagdoll::CPropBreakableRagdoll() : m_HitGroupMap( DefLessFunc( int ) )
{
	m_bCanCreateBloodPool = false;
	m_iHealth = 100;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Spawns the model's "break" pieces and pushes each away from the hit: 32 x damage for a blast, 128 x for
// anything else, twice to four times that for buckshot, and always at least 1024 to 2048
void CPropBreakableRagdoll::RagdollBreakNormal( const CTakeDamageInfo &info, const trace_t &tr )
{
	CUtlVector<breakmodel_t> list;
	CDmgAccumulator accumulator;

	BreakModelList( list, GetModelIndex(), 0.0f, COLLISION_GROUP_DEBRIS );
	if ( !list.Count() )
		return;

	AngularImpulse angVelocity = RandomAngularImpulse( -90, 90 );
	breakablepropparams_t params( WorldSpaceCenter(), GetAbsAngles(), GetAbsVelocity(), angVelocity );

	for ( int i = 0; i < list.Count(); i++ )
	{
		AngularImpulse angRandom = RandomAngularImpulse( -22.5f, 22.5f );
		CBaseEntity *pBreakable = BreakModelCreateSingle( this, &list[i], WorldSpaceCenter(), GetAbsAngles(), GetAbsVelocity(), angRandom, m_nSkin, params, false );
		if ( !pBreakable )
			continue;

		if ( tr.hitgroup )
		{
			CPropBreakableRagdoll *pRagdoll = dynamic_cast<CPropBreakableRagdoll *>( pBreakable );
			if ( pRagdoll )
			if ( ContainsHitGroup( pRagdoll, tr.hitgroup ) )
			{
				// A piece that contains the hit body part takes the same hit again instead of the push
				g_PostSimulationQueue.QueueCall( pRagdoll, &CPropBreakableRagdoll::TraceAttack, info, vec3_origin, (trace_t *)&tr, &accumulator );
				continue;
			}
		}

		IPhysicsObject *pPhys = pBreakable->VPhysicsGetObject();
		if ( pPhys )
		{
#ifdef _MSC_VER
			Vector vecDamagePos = ClampRagdollCoord( info.GetDamagePosition() );

			Vector vecPos;
			pPhys->GetPosition( &vecPos, NULL );
			vecPos = ClampRagdollCoord( vecPos );

			float flDamage = info.GetDamage();
			Vector vecForce = vecPos - vecDamagePos;

			bool bBlast = ( info.GetDamageType() & DMG_BLAST ) != 0;
			bool bBuckshot = ( info.GetDamageType() & DMG_BUCKSHOT ) != 0;
			float flMinForce = RandomFloat( 1024, 2048 );
			float flScale = bBlast ? 32.0f : 128.0f;
			float flMultiplier = bBuckshot ? RandomFloat( 2, 4 ) : 1.0f;
			float flForce = Max( flMinForce, flScale * flDamage * flMultiplier );

			vecForce = ClampVectorLength( vecForce.Normalized() * flForce, 65536.0f );
			pPhys->ApplyForceOffset( vecForce, vecPos );
#else
			ApplyRagdollGibForce( pPhys, info );
#endif
		}
	}

	if ( m_iBloodColor != DONT_BLEED )
	{
		EmitSound( "Flesh.Break" );
	}
}

#ifndef _MSC_VER
static inline void ApplyRagdollGibForce( IPhysicsObject *pPhys, const CTakeDamageInfo &info )
{
	Vector vecDamagePos = ClampRagdollCoord( info.GetDamagePosition() );

	Vector vecPos;
	pPhys->GetPosition( &vecPos, NULL );
	vecPos = ClampRagdollCoord( vecPos );

	Vector vecForce = vecPos - vecDamagePos;

	bool bBlast = ( info.GetDamageType() & DMG_BLAST ) != 0;
	float flDamage = info.GetDamage();
	bool bBuckshot = ( info.GetDamageType() & DMG_BUCKSHOT ) != 0;
	float flMinForce = RandomFloat( 1024, 2048 );
	float flForce = ( bBlast ? 32.0f : 128.0f ) * flDamage;
	float flMultiplier = bBuckshot ? RandomFloat( 2, 4 ) : 1.0f;
	flForce = fpmax( flMultiplier * flForce, flMinForce );

	VectorNormalize( vecForce );
	vecForce *= flForce;
	vecForce = ClampGibForce( vecForce );
	pPhys->ApplyForceOffset( vecForce, vecPos );
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropBreakableRagdoll::Event_Killed( const CTakeDamageInfo &info )
{
	trace_t tr;
	UTIL_TraceLine( info.GetDamagePosition(), info.GetDamagePosition(), MASK_SHOT, info.GetAttacker(), COLLISION_GROUP_NONE, &tr );

	if ( this == tr.m_pEnt )
	{
		tr.hitgroup = HitGroupFromPhysicsBone( tr.physicsbone );
	}

	if ( m_bPropGib )
	{
		RagdollBreakNormal( info, tr );
	}

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropBreakableRagdoll::Precache( void )
{
	BaseClass::Precache();

	m_bPropGib = PropBreakablePrecacheAll( GetModelName() ) > 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropBreakableRagdoll::InitRagdoll( const Vector &forceVector, int forceBone, const Vector &forcePos, matrix3x4_t *pPrevBones, matrix3x4_t *pBoneToWorld, float dt, int collisionGroup, bool activateRagdoll, bool bWakeRagdoll )
{
	BaseClass::InitRagdoll( forceVector, forceBone, forcePos, pPrevBones, pBoneToWorld, dt, collisionGroup, activateRagdoll, bWakeRagdoll );

	// The player can carry ragdolls up to 35 kg and 128 units long. Checked once, when it is created.
	m_iObjectCaps = CBlackMesaPlayer::CanPickupObject( this, 35.0f, 128.0f ) ? FCAP_IMPULSE_USE : 0;
	m_iBloodColor = BloodColorFromRagdoll( &m_ragdoll );

	CStudioHdr *pStudioHdr = GetModelPtr();
	if ( !pStudioHdr )
		return;

	mstudiohitboxset_t *set = pStudioHdr->pHitboxSet( m_nHitboxSet );
	for ( int i = 0; i < set->numhitboxes; i++ )
	{
		int iPhysicsBone = pStudioHdr->pBone( set->pHitbox( i )->bone )->physicsbone;
		int iHitGroup = set->pHitbox( i )->group;
		m_HitGroupMap.InsertOrReplace( iPhysicsBone, iHitGroup );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPropBreakableRagdoll::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( m_takedamage == DAMAGE_EVENTS_ONLY )
	{
		m_takedamage = DAMAGE_YES;
	}

	if ( info.GetDamageType() & DMG_SHOCK )
	{
		if ( info.GetDamageType() & DMG_ENERGYBEAM )
		{
			DispatchParticleEffect( "electrical_zap", PATTACH_ABSORIGIN_FOLLOW, this, -1, true );
		}
		else if ( info.GetAttacker()->IsNPC() )
		{
			DispatchParticleEffect( "vortigaunt_zap", PATTACH_ABSORIGIN_FOLLOW, this, -1, true );
		}
	}

	CTakeDamageInfo subInfo = info;
	// Refused killing hits leave it at 1 health, so from then on every hit gets its own chance
	if ( m_iHealth - subInfo.GetDamage() <= 0.0f )
	if ( !CanTakeDamage( subInfo ) )
	{
		m_iHealth = 1;
		subInfo.SetDamage( 0 );
		subInfo.SetDamageCustom( 0 );
	}

	return BaseClass::OnTakeDamage( subInfo );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropBreakableRagdoll::OnRestore( void )
{
	BaseClass::OnRestore();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropBreakableRagdoll::VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
{
	CBaseEntity *pHitEntity = pEvent->pEntities[!index];

	if ( pHitEntity && pHitEntity != this && m_iBloodColor != DONT_BLEED )
	{
		// Bumps faster than 85 units per second leave blood
		if ( pEvent->collisionSpeed > 85.0f )
		{
			Vector vecPos;
			pEvent->pObjects[index]->GetPosition( &vecPos, NULL );

			trace_t tr;
			UTIL_TraceLine( vecPos, vecPos + pEvent->preVelocity[index] * 1.5f, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

			Vector vecNormal;
			pEvent->pInternalData->GetSurfaceNormal( vecNormal );
			pEvent->pInternalData->GetContactPoint( vecPos );

			UTIL_BloodDecalTrace( &tr, m_iBloodColor );
			UTIL_BloodImpact( vecPos, vecNormal, m_iBloodColor, (int)pEvent->collisionSpeed );
		}

		if ( pHitEntity->BloodColor() != DONT_BLEED )
		if ( pHitEntity->GetBaseAnimating() && pHitEntity->GetBaseAnimating()->IsRagdoll() )
		{
			CBaseEntity::VPhysicsCollision( index, pEvent );
			return;
		}
	}

	BaseClass::VPhysicsCollision( index, pEvent );
}

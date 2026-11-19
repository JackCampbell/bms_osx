//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Ragdolls that bleed, leave blood pools and gib when killed
//
//=============================================================================//

#include "cbase.h"
#include "physics_prop_ragdoll.h"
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

ConVar gib_ragdoll_blast_chance( "gib_ragdoll_blast_chance", "0.75", FCVAR_ARCHIVE );
ConVar gib_ragdoll_energy_chance( "gib_ragdoll_energy_chance", "0.075", FCVAR_ARCHIVE );

#define RAGDOLL_COORD_MAX	16383.9375f

static FORCEINLINE float ClampRagdollCoord( float flValue )
{
	if ( !IsFinite( flValue ) )
		return -RAGDOLL_COORD_MAX;

	return fpmax( fpmin( flValue, RAGDOLL_COORD_MAX ), -RAGDOLL_COORD_MAX );
}

static FORCEINLINE Vector ClampRagdollCoord( const Vector &vecIn )
{
	Vector vecOut = vecIn;
	for ( int i = 0; i < 3; i++ )
	{
		vecOut[i] = ClampRagdollCoord( vecOut[i] );
	}
	return vecOut;
}

static FORCEINLINE void ClampGibForce( Vector &vecForce )
{
	bool bValid = vecForce.IsValid();
	if ( ( vecForce.x == FLT_MAX && vecForce.y == FLT_MAX && vecForce.z == FLT_MAX ) || !bValid )
	{
		vecForce = vec3_origin;
		return;
	}

	float flLength = vecForce.Length();
	if ( flLength <= 0.0f )
	{
		vecForce = vec3_origin;
		return;
	}

	flLength = fpmin( flLength, 65536.0f );
	VectorNormalize( vecForce );
	vecForce *= flLength;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CPropBreakableRagdoll : public CRagdollProp
{
	DECLARE_CLASS( CPropBreakableRagdoll, CRagdollProp );
	DECLARE_DATADESC();

public:
	CPropBreakableRagdoll();

	virtual void	Precache( void );
	virtual int		ObjectCaps( void );
	virtual void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual int		BloodColor( void );
	virtual void	OnRestore( void );

	virtual void	TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	VPhysicsCollision( int index, gamevcollisionevent_t *pEvent );
	virtual void	InitRagdoll( const Vector &forceVector, int forceBone, const Vector &forcePos, matrix3x4_t *pPrevBones, matrix3x4_t *pBoneToWorld, float dt, int collisionGroup, bool activateRagdoll, bool bWakeRagdoll = true );

	virtual bool	CanTakeDamage( const CTakeDamageInfo &info );

	void			BloodPoolThink( void );
	void			InputAllowBloodPool( inputdata_t &inputdata );

	int				HitGroupFromPhysicsBone( int iPhysicsBone );
	void			SetupBloodPool( void );
	void			RagdollBreakNormal( const CTakeDamageInfo &info, const trace_t &tr );

	static bool		ContainsHitGroup( CBaseAnimating *pAnimating, int iHitGroup );
	static int		BloodColorFromRagdoll( ragdoll_t *pRagdoll );
	static float	VPhysicsGetTotalMass( CBaseEntity *pEntity );

private:
	bool			m_bPropGib;
	int				m_iBloodColor;
	int				m_iObjectCaps;
	bool			m_bCanCreateBloodPool;
	CUtlMap<int, int> m_HitGroupMap;
};

BEGIN_DATADESC( CPropBreakableRagdoll )
	DEFINE_FIELD( m_bPropGib, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iBloodColor, FIELD_INTEGER ),
	DEFINE_FIELD( m_iObjectCaps, FIELD_INTEGER ),
	DEFINE_FIELD( m_bCanCreateBloodPool, FIELD_BOOLEAN ),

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
bool CPropBreakableRagdoll::CanTakeDamage( const CTakeDamageInfo &info )
{
	if ( !m_bPropGib )
		return false;

	if ( info.GetDamageType() & ( DMG_ALWAYSGIB | DMG_DISSOLVE ) )
		return true;

	if ( info.GetDamageType() & DMG_BLAST )
	{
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
void CPropBreakableRagdoll::BloodPoolThink( void )
{
	SetNextThink( gpGlobals->curtime + 1.0f );

	if ( GetAbsVelocity().LengthSqr() >= 1.0f )
		return;

	if ( UTIL_IsGroundLevel( 32.0f, GetAbsOrigin(), 32.0f, MASK_SOLID_BRUSHONLY, this, false ) )
	{
		trace_t tr;
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() - Vector( 0, 0, 32 ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_DEBRIS, &tr );

		if ( !tr.startsolid && tr.fraction != 1.0f && tr.DidHitWorld() )
		{
			QAngle angles;
			VectorAngles( tr.plane.normal, angles );
			Vector vecOrigin = tr.endpos;

			switch ( BloodColor() )
			{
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
	unsigned short i = m_HitGroupMap.Find( iPhysicsBone );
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
	if ( !pRagdoll || !pRagdoll->listCount || !pRagdoll->list[0].pObject )
		return DONT_BLEED;

	int iMaterial = pRagdoll->list[0].pObject->GetMaterialIndex();
	if ( iMaterial == physprops->GetSurfaceIndex( "flesh" ) )
		return BLOOD_COLOR_RED;
	if ( iMaterial == physprops->GetSurfaceIndex( "zombieflesh" ) )
		return BLOOD_COLOR_YELLOW;
	if ( iMaterial == physprops->GetSurfaceIndex( "alienflesh" ) )
		return BLOOD_COLOR_GREEN;

	return DONT_BLEED;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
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
			if ( pRagdoll && ContainsHitGroup( pRagdoll, tr.hitgroup ) )
			{
				g_PostSimulationQueue.QueueCall( pRagdoll, &CPropBreakableRagdoll::TraceAttack, info, vec3_origin, (trace_t *)&tr, &accumulator );
				continue;
			}
		}

		IPhysicsObject *pPhys = pBreakable->VPhysicsGetObject();
		if ( pPhys )
		{
			Vector vecDamagePos( ClampRagdollCoord( info.GetDamagePosition().x ), ClampRagdollCoord( info.GetDamagePosition().y ), ClampRagdollCoord( info.GetDamagePosition().z ) );

			Vector vecPos;
			pPhys->GetPosition( &vecPos, NULL );
			vecPos = ClampRagdollCoord( vecPos );

			Vector vecForce = vecPos - vecDamagePos;

			float flDamage = info.GetDamage();
			bool bBlast = ( info.GetDamageType() & DMG_BLAST ) != 0;
			bool bBuckshot = ( info.GetDamageType() & DMG_BUCKSHOT ) != 0;
			float flMinForce = RandomFloat( 1024, 2048 );
			float flForce = ( bBlast ? 32.0f : 128.0f ) * flDamage;
			float flMultiplier = bBuckshot ? RandomFloat( 2, 4 ) : 1.0f;
			flForce = fpmax( flMultiplier * flForce, flMinForce );

			VectorNormalize( vecForce );
			vecForce *= flForce;
			ClampGibForce( vecForce );
			pPhys->ApplyForceOffset( vecForce, vecPos );
		}
	}

	if ( m_iBloodColor != DONT_BLEED )
	{
		EmitSound( "Flesh.Break" );
	}
}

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

	m_iObjectCaps = CBlackMesaPlayer::CanPickupObject( this, 35.0f, 128.0f ) ? FCAP_IMPULSE_USE : 0;
	m_iBloodColor = BloodColorFromRagdoll( &m_ragdoll );

	CStudioHdr *pStudioHdr = GetModelPtr();
	if ( !pStudioHdr )
		return;

	mstudiohitboxset_t *set = pStudioHdr->pHitboxSet( m_nHitboxSet );
	for ( int i = 0; i < set->numhitboxes; i++ )
	{
		mstudiobbox_t *pBox = set->pHitbox( i );
		int iPhysicsBone = pStudioHdr->pBone( pBox->bone )->physicsbone;
		int iHitGroup = pBox->group;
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
	if ( m_iHealth - subInfo.GetDamage() <= 0.0f && !CanTakeDamage( subInfo ) )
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

		if ( pHitEntity->BloodColor() != DONT_BLEED && pHitEntity->GetBaseAnimating() && pHitEntity->GetBaseAnimating()->IsRagdoll() )
		{
			CBaseEntity::VPhysicsCollision( index, pEvent );
			return;
		}
	}

	BaseClass::VPhysicsCollision( index, pEvent );
}

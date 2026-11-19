//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa client-side ragdolls (gibbing, dissolving, blood pools)
//
//=============================================================================//

#include "cbase.h"
#include "c_baseanimating.h"
#include "props_shared.h"
#include "c_entitydissolve.h"
#include "bms_gib_manager_client.h"
#include "ragdoll_shared.h"
#include "vphysics/object_hash.h"
#include "tier2/resourceprecacher.h"
#include "tier0/vprof.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define RAGDOLL_MAX_COORD	16383.9375f

ConVar cl_ragdoll_bloodpool_chance( "cl_ragdoll_bloodpool_chance", "5", 0, "On average, the amount of times a ragdoll is created and does not trigger a blood pool before one of them creates a blood pool by chance." );

extern ConVar cl_gib_force_scale;
extern ConVar cl_clientragdoll_normalize_impact;

C_EntityDissolve *DissolveEffect( C_BaseEntity *pTarget, float flTime );

class C_BlackMesaClientRagdoll : public C_ClientRagdoll
{
public:
	DECLARE_CLASS( C_BlackMesaClientRagdoll, C_ClientRagdoll );
	DECLARE_DATADESC();

	C_BlackMesaClientRagdoll( bool bRestoring = true, bool fullInit = true );

	virtual bool SetClientRagdollParams( const SClientRagdollParams &params );
	virtual int Save( ISave &save );
	virtual int Restore( IRestore &restore );
	virtual void OnRestore( void );
	virtual CStudioHdr *OnNewModel( void );
	virtual void ImpactTrace( trace_t *pTrace, float flDamage, int iDamageType, const char *pCustomImpactName );
	virtual void ClientThink( void );

	void BuildGibs( void );
	bool CanGib( void );
	void ResetBloodPoolThink( void );
	void BloodPoolThink( void );
	bool GibRagdoll( const Vector &vecOrigin, const Vector &vecForce, int iDeathFlags );

private:
	CUtlVector< breakmodel_t > m_GibList;
	float m_health;
	bool m_bCanCreateBloodPool;
	float m_fNextBloodThink;
};

PRECACHE_REGISTER_BEGIN( GLOBAL, PrecacheABlackMesaClientRagdoll )
	PRECACHE( PARTICLE_SYSTEM, "gluon_enttrail" )
PRECACHE_REGISTER_END()

bool C_BlackMesaClientRagdoll::SetClientRagdollParams( const SClientRagdollParams &params )
{
	m_gibParams = params;
	return true;
}

int C_BlackMesaClientRagdoll::Save( ISave &save )
{
	return BaseClass::Save( save );
}

int C_BlackMesaClientRagdoll::Restore( IRestore &restore )
{
	return BaseClass::Restore( restore );
}

static inline bool IsReasonableVector( const Vector &vec )
{
	return vec.IsValid() & ( vec != Vector( FLT_MAX, FLT_MAX, FLT_MAX ) );
}

static inline float ClampCoord( float flValue )
{
	if ( !IsFinite( flValue ) )
		return -RAGDOLL_MAX_COORD;

	return clamp( flValue, -RAGDOLL_MAX_COORD, RAGDOLL_MAX_COORD );
}

static inline Vector ClampVectorLength( const Vector &vec, float flMaxLength )
{
	if ( IsReasonableVector( vec ) )
	{
		float flLength = vec.Length();
		if ( flLength > 0.0f )
		{
			Vector vecDir = vec;
			VectorNormalize( vecDir );
			return vecDir * MIN( flLength, flMaxLength );
		}
	}

	return vec3_origin;
}

void C_BlackMesaClientRagdoll::OnRestore( void )
{
	if ( !m_pRagdoll )
	{
		DevWarning( "%s: Invalid ragdoll detected. Removing. [classname: %s]\n", __FUNCTION__, GetClassname() );
		ClientEntityList().AddToDeleteList( this );
		return;
	}

	ragdoll_t *pRagdollT = m_pRagdoll->GetRagdoll();
	IPhysicsObject *pRoot = pRagdollT->list[0].pObject;
	if ( !pRoot )
	{
		DevWarning( "%s: Invalid ragdoll data or missing root physics object. Removing. [classname: %s]\n", __FUNCTION__, GetClassname() );
		ClientEntityList().AddToDeleteList( this );
		return;
	}

	Vector vecPosition;
	pRoot->GetPosition( &vecPosition, NULL );

	Vector vecReasonable = vecPosition;
	for ( int i = 0; i < 3; i++ )
	{
		vecReasonable[i] = ClampCoord( vecReasonable[i] );
	}

	if ( vecReasonable != vecPosition )
	{
		DevWarning( "%s: Unreasonable position for root physics object. Removing. Original Position (%f, %f, %f) vs. Reasonable (%f, %f, %f). [classname: %s, name: %s]\n",
			__FUNCTION__, vecPosition.x, vecPosition.y, vecPosition.z, vecReasonable.x, vecReasonable.y, vecReasonable.z, GetClassname(), pRoot->GetName() );
		ClientEntityList().AddToDeleteList( this );
		return;
	}

	BaseClass::OnRestore();

	if ( GetSequence() == -1 )
	{
		int iSequence = SelectWeightedSequence( ACT_DIERAGDOLL );
		if ( iSequence == -1 )
			iSequence = 0;
		SetSequence( iSequence );
	}
}

CStudioHdr *C_BlackMesaClientRagdoll::OnNewModel( void )
{
	CStudioHdr *hdr = BaseClass::OnNewModel();
	BuildGibs();
	return hdr;
}

BEGIN_DATADESC( C_BlackMesaClientRagdoll )
	DEFINE_FIELD( m_health, FIELD_FLOAT ),
	DEFINE_FIELD( m_bCanCreateBloodPool, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fNextBloodThink, FIELD_TIME ),
END_DATADESC()

int GetRagdollBloodType( ragdoll_t *pRagdoll )
{
	if ( !pRagdoll || !pRagdoll->listCount || !pRagdoll->list[0].pObject )
		return -1;

	int nMaterial = pRagdoll->list[0].pObject->GetMaterialIndex();
	if ( nMaterial == physprops->GetSurfaceIndex( "flesh" ) )
		return 0;
	if ( nMaterial == physprops->GetSurfaceIndex( "zombieflesh" ) )
		return 1;
	if ( nMaterial == physprops->GetSurfaceIndex( "alienflesh" ) )
		return 2;
	return -1;
}

void C_BlackMesaClientRagdoll::BuildGibs( void )
{
	m_GibList.Purge();
	BuildGibList( m_GibList, GetModelIndex(), 1.0f, COLLISION_GROUP_NONE );
}

bool C_BlackMesaClientRagdoll::CanGib( void )
{
	if ( m_gibParams.health > 0.0f )
		return m_GibList.Count() != 0;

	return false;
}

void C_BlackMesaClientRagdoll::ResetBloodPoolThink( void )
{
	if ( m_bCanCreateBloodPool )
		m_fNextBloodThink = gpGlobals->curtime + 1.0f;
}

void C_BlackMesaClientRagdoll::BloodPoolThink( void )
{
	m_fNextBloodThink = gpGlobals->curtime + 1.0f;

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
			Vector vecPosition = tr.endpos;

			int nBloodType = GetRagdollBloodType( m_pRagdoll->GetRagdoll() );
			if ( nBloodType == 1 )
			{
				DispatchParticleEffect( "corpse_bleedout_green", vecPosition, angles, this );
			}
			else if ( nBloodType == 2 )
			{
				DispatchParticleEffect( "corpse_bleedout_yellow", vecPosition, angles, this );
			}
			else
			{
				DispatchParticleEffect( "corpse_bleedout_red", vecPosition, angles, this );
			}

			m_fNextBloodThink = -1.0f;
			m_bCanCreateBloodPool = false;
			return;
		}
	}

	m_fNextBloodThink = -1.0f;
}

void DissolveRagdoll( C_BaseEntity *pEntity, int nDissolveType )
{
	C_EntityDissolve *pDissolve = DissolveEffect( pEntity, gpGlobals->curtime );
	if ( pDissolve )
	{
		pDissolve->m_nDissolveType = nDissolveType;
	}
}

C_BlackMesaClientRagdoll::C_BlackMesaClientRagdoll( bool bRestoring, bool fullInit ) : BaseClass( bRestoring, fullInit )
{
	m_health = 0.0f;
	m_bCanCreateBloodPool = true;
	m_fNextBloodThink = -1.0f;

	if ( RandomInt( 0, cl_ragdoll_bloodpool_chance.GetInt() - 1 ) == 0 )
	{
		ResetBloodPoolThink();
	}

	SetClassname( "client_ragdoll" );
}

LINK_ENTITY_TO_CLASS_CLIENTONLY( client_ragdoll, C_BlackMesaClientRagdoll );

bool C_BlackMesaClientRagdoll::GibRagdoll( const Vector &vecOrigin, const Vector &vecForce, int iDeathFlags )
{
	if ( !IsReasonableVector( vecOrigin ) || !m_GibList.Count() )
		return false;

	int nModelIndex = GetModelIndex();
	Vector vecVelocity = ClampVectorLength( vecForce, RandomFloat( 768.0f, 1536.0f ) );

	breakablepropparams_t params( vecOrigin, GetRenderAngles(), vecVelocity, RandomAngularImpulse( -22.5f, 22.5f ) );
	params.impactEnergyScale = 1.0f;
	params.defBurstScale = cl_gib_force_scale.GetFloat();
	params.defCollisionGroup = COLLISION_GROUP_NONE;
	params.bUseGibType = true;
	params.nGibType = m_gibParams.gibType;

	CUtlVector< EHANDLE > gibs;
	CreateGibsFromList( m_GibList, nModelIndex, NULL, params, this, -1, false, true, &gibs, false );

	if ( iDeathFlags & 2 )
	{
		const QAngle &angles = GetAbsAngles();
		float flHeight = CollisionProp()->OBBSize().z;
		Vector vecPosition( GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z + flHeight );
		DispatchParticleEffect( "gloun_entburst", vecPosition, angles );

		for ( int i = 0; i < gibs.Count(); i++ )
		{
			DissolveRagdoll( gibs[i], 6 );
		}
	}

	m_GibList.Purge();
	return true;
}

void C_BlackMesaClientRagdoll::ImpactTrace( trace_t *pTrace, float flDamage, int iDamageType, const char *pCustomImpactName )
{
	VPROF( "C_BlackMesaClientRagdoll::ImpactTrace" );

	IPhysicsObject *pPhysicsObject = VPhysicsGetObject();
	if ( !pPhysicsObject )
		return;

	Vector dir, hitpos;
	if ( !cl_clientragdoll_normalize_impact.GetBool() )
	{
		dir = pTrace->endpos - pTrace->startpos;
		hitpos = pTrace->endpos;

		if ( iDamageType == DMG_BLAST )
		{
			dir *= 500;  // adjust impact strenght

			// apply force at object mass center
			pPhysicsObject->ApplyForceCenter( dir );
		}
		else
		{
			VectorMA( pTrace->startpos, pTrace->fraction, dir, hitpos );
			VectorNormalize( dir );

			dir *= 4000;  // adjust impact strenght

			// apply force where we hit it
			pPhysicsObject->ApplyForceOffset( dir, hitpos );
		}

		m_pRagdoll->ResetRagdollSleepAfterTime();

		if ( CanGib() )
		{
			SBlackMesaGibCriteria criteria;
			criteria.m_pEntity = this;
			criteria.m_flDamage = flDamage;
			criteria.m_flHealth = m_health - flDamage;
			criteria.m_bitsDamageType = iDamageType;

			float flHealth = MAX( 0.0f, criteria.m_flHealth );
			if ( fabs( flHealth - m_health ) > FLT_EPSILON )
			{
				m_health = flHealth;
			}

			if ( BlackMesaGibManager()->ShouldGib( criteria ) && GibRagdoll( hitpos, dir, 0 ) )
			{
				SUB_Remove();
				return;
			}
		}

		ResetBloodPoolThink();
	}
	else
	{
		if ( !IsReasonableVector( pTrace->startpos ) || !IsReasonableVector( pTrace->endpos ) )
			return;

		Vector vecStart = pTrace->startpos;
		for ( int i = 0; i < 3; i++ )
		{
			vecStart[i] = ClampCoord( vecStart[i] );
		}

		Vector vecEnd = pTrace->endpos;
		for ( int i = 0; i < 3; i++ )
		{
			vecEnd[i] = ClampCoord( vecEnd[i] );
		}

		dir = vecEnd - vecStart;

		if ( iDamageType & DMG_BLAST )
		{
			hitpos = vecStart;
		}
		else
		{
			VectorMA( vecStart, pTrace->fraction, dir, hitpos );
			hitpos.x = ClampCoord( hitpos.x );
			hitpos.y = ClampCoord( hitpos.y );
			hitpos.z = ClampCoord( hitpos.z );
		}

		float flMinForce = RandomFloat( 1024.0f, 2048.0f );
		float flForce = ( ( iDamageType & DMG_BLAST ) ? 32.0f : 128.0f ) * flDamage * ( ( iDamageType & DMG_BUCKSHOT ) ? 2.0f : 1.0f );
		flForce = MAX( flForce, flMinForce );

		VectorNormalize( dir );
		dir = ClampVectorLength( dir * flForce, 65536.0f );

		pPhysicsObject->ApplyForceOffset( dir, hitpos );

		m_pRagdoll->ResetRagdollSleepAfterTime();

		if ( CanGib() )
		{
			SBlackMesaGibCriteria criteria;
			criteria.m_pEntity = this;
			criteria.m_flDamage = flDamage;
			criteria.m_flHealth = m_health - flDamage;
			criteria.m_bitsDamageType = iDamageType;

			float flHealth = MAX( 0.0f, criteria.m_flHealth );
			if ( fabs( flHealth - m_health ) > FLT_EPSILON )
			{
				m_health = flHealth;
			}

			if ( BlackMesaGibManager()->ShouldGib( criteria ) && GibRagdoll( hitpos, dir, 0 ) )
			{
				SUB_Remove();
				return;
			}
		}

		ResetBloodPoolThink();
	}
}

void C_BlackMesaClientRagdoll::ClientThink( void )
{
	BaseClass::ClientThink();

	if ( m_bReleaseRagdoll || !m_pRagdoll || m_bFadingOut )
		return;

	if ( !( m_gibParams.deathFlags & 1 ) )
	{
		if ( m_gibParams.deathFlags & 2 )
		{
			DissolveRagdoll( this, 6 );
		}
		else if ( m_fNextBloodThink < gpGlobals->curtime && m_fNextBloodThink > 0.0f )
		{
			BloodPoolThink();
		}
	}
	else if ( CanGib() )
	{
		Vector vecForce = m_vecForce;
		Vector vecOrigin = GetAbsOrigin();
		if ( GibRagdoll( vecOrigin, vecForce, m_gibParams.deathFlags ) )
		{
			SUB_Remove();
		}
	}
}

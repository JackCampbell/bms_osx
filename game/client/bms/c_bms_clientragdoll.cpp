//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The corpse of a dead NPC or player. It exists only on each player's own client, so the server's
//			traces and damage never touch it: ImpactTrace() is its damage function.
//
//			What reaches a corpse, and with how much damage:
//			- bullets: the weapon's .dmx "damage" per pellet, without falloff or hitgroup multipliers
//			- explosions: the explosion's magnitude, fading to 0 at its radius
//			- crowbar: its damage, but as DMG_CLUB, which is not in BM_DMG_GIBCORPSE
//			- tau: the charge (0 to 1) instead of the damage, so it can't gib with default settings
//			Bullet, crowbar and tau hits are ignored while an over-full ragdoll list has two or more corpses
//			still moving (FX_AffectRagdolls in fx_impact.cpp).
//
//			The rule for gibbing is CBlackMesaGibManager::ShouldGib in bms_gib_manager_client.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "c_baseanimating.h"
#include "props_shared.h"
#include "c_entitydissolve.h"
#include "bms_gib_manager_client.h"
#include "ragdoll_shared.h"
#include "takedamageinfo.h"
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

#ifdef _MSC_VER
class C_BlackMesaClientRagdoll final : public C_ClientRagdoll
#else
class C_BlackMesaClientRagdoll : public C_ClientRagdoll
#endif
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
	CUtlVector< breakmodel_t > m_GibList;				// "break" pieces from the model's .phy file
	float m_health;										// always 0: starts at 0 and only goes down, so damage never adds up over hits
	bool m_bCanCreateBloodPool;
	float m_fNextBloodThink;							// -1 = no blood pool pending
};

C_ClientRagdoll *C_BaseCombatCharacter::CreateClientRagdoll( bool bRestoring )
{
	return new C_BlackMesaClientRagdoll( bRestoring );
}

PRECACHE_REGISTER_BEGIN( GLOBAL, PrecacheABlackMesaClientRagdoll )
	PRECACHE( PARTICLE_SYSTEM, "gluon_enttrail" )
PRECACHE_REGISTER_END()

bool C_BlackMesaClientRagdoll::SetClientRagdollParams( const SClientRagdollParams &params )
{
#ifdef _MSC_VER
	memmove( &m_gibParams, &params, sizeof( SClientRagdollParams ) );
#else
	memcpy( &m_gibParams, &params, sizeof( SClientRagdollParams ) );
#endif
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
	return vec.IsValid();
}

Vector ClampVectorCoords( const Vector &vec )
{
	Vector out = vec;
	for ( int i = 0; i < 3; ++i )
	{
		float f = out[i];
		if ( !IsFinite( f ) )
		{
			out[i] = -( MAX_COORD_FLOAT - 0.0625f );
		}
		else
		{
#ifdef _MSC_VER
			if ( f < -( MAX_COORD_FLOAT - 0.0625f ) )
				f = -( MAX_COORD_FLOAT - 0.0625f );
			else if ( f > ( MAX_COORD_FLOAT - 0.0625f ) )
				f = ( MAX_COORD_FLOAT - 0.0625f );
			out[i] = f;
#else
			out[i] = Max( Min( f, MAX_COORD_FLOAT - 0.0625f ), -( MAX_COORD_FLOAT - 0.0625f ) );
#endif
		}
	}
	return out;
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
#ifdef _MSC_VER
	if ( pRoot )
	{
		Vector vecPosition;
		pRoot->GetPosition( &vecPosition, NULL );

		Vector vecReasonable = ClampVectorCoords( vecPosition );

		if ( vecPosition != vecReasonable )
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
		return;
	}

	DevWarning( "%s: Invalid ragdoll data or missing root physics object. Removing. [classname: %s]\n", __FUNCTION__, GetClassname() );
	ClientEntityList().AddToDeleteList( this );
#else
	if ( !pRoot )
	{
		DevWarning( "%s: Invalid ragdoll data or missing root physics object. Removing. [classname: %s]\n", __FUNCTION__, GetClassname() );
		ClientEntityList().AddToDeleteList( this );
		return;
	}

	Vector vecPosition;
	pRoot->GetPosition( &vecPosition, NULL );

	Vector vecReasonable = ClampVectorCoords( vecPosition );

	if ( vecPosition != vecReasonable )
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
#endif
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

// From the physics material of the corpse's first bone: 0 flesh, 1 zombieflesh, 2 alienflesh, -1 no blood.
int GetRagdollBloodType( ragdoll_t *pRagdoll )
{
	if ( pRagdoll && pRagdoll->listCount && pRagdoll->list[0].pObject )
	{
		int nMaterial = pRagdoll->list[0].pObject->GetMaterialIndex();
		if ( physprops->GetSurfaceIndex( "flesh" ) == nMaterial )
			return 0;
		if ( physprops->GetSurfaceIndex( "zombieflesh" ) == nMaterial )
			return 1;
		if ( physprops->GetSurfaceIndex( "alienflesh" ) == nMaterial )
			return 2;
	}
	return -1;
}

void C_BlackMesaClientRagdoll::BuildGibs( void )
{
	m_GibList.Purge();
	BuildGibList( m_GibList, GetModelIndex(), 1.0f, COLLISION_GROUP_NONE );
}

// m_gibParams.health is the dead character's max health, used only as a "can it gib" switch
bool C_BlackMesaClientRagdoll::CanGib( void )
{
	if ( m_gibParams.health <= 0.0f )
		return false;

	if ( m_GibList.Count() == 0 )
		return false;

	return true;
}

void C_BlackMesaClientRagdoll::ResetBloodPoolThink( void )
{
	if ( m_bCanCreateBloodPool )
		m_fNextBloodThink = gpGlobals->curtime + 1.0f;
}

// Leaves one blood pool under a corpse that has stopped moving on flat ground. Checks once a second.
void C_BlackMesaClientRagdoll::BloodPoolThink( void )
{
	m_fNextBloodThink = gpGlobals->curtime + 1.0f;

	if ( GetAbsVelocity().LengthSqr() >= 1.0f )
		return;

	if ( !UTIL_IsGroundLevel( 32.0f, GetAbsOrigin(), 32.0f, MASK_SOLID_BRUSHONLY, this, false ) )
	{
		m_fNextBloodThink = -1.0f;
		return;
	}

	trace_t tr;
#ifdef _MSC_VER
	QAngle angles;
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() - Vector( 0, 0, 32 ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_DEBRIS, &tr );
#else
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() - Vector( 0, 0, 32 ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_DEBRIS, &tr );
#endif

	if ( !tr.startsolid && tr.fraction != 1.0f && tr.DidHitWorld() )
	{
#ifndef _MSC_VER
		QAngle angles;
#endif
		VectorAngles( tr.plane.normal, angles );
		Vector vecPosition = tr.endpos;

		int nBloodType = GetRagdollBloodType( m_pRagdoll->GetRagdoll() );
		switch ( nBloodType )
		{
		// zombieflesh gets the green pool and alienflesh the yellow one, the opposite of their BLOOD_COLOR names
		case 1:
			DispatchParticleEffect( "corpse_bleedout_green", vecPosition, angles, this );
			break;
		case 2:
			DispatchParticleEffect( "corpse_bleedout_yellow", vecPosition, angles, this );
			break;
		default:
			DispatchParticleEffect( "corpse_bleedout_red", vecPosition, angles, this );
			break;
		}

		m_fNextBloodThink = -1.0f;
		m_bCanCreateBloodPool = false;
		return;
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

	// 1 corpse in 5 by default. Any later hit also starts the timer, whatever this rolled.
	if ( RandomInt( 0, cl_ragdoll_bloodpool_chance.GetInt() - 1 ) == 0 )
	{
		ResetBloodPoolThink();
	}

	SetClassname( "client_ragdoll" );
}

LINK_ENTITY_TO_CLASS_CLIENTONLY( client_ragdoll, C_BlackMesaClientRagdoll );

// Replaces the corpse with its gib pieces. iDeathFlags 2 = killed by the gluon: the gibs dissolve as well.
bool C_BlackMesaClientRagdoll::GibRagdoll( const Vector &vecOrigin, const Vector &vecForce, int iDeathFlags )
{
	if ( !IsReasonableVector( vecOrigin ) )
		return false;
	if ( !m_GibList.Count() )
		return false;

	int nModelIndex = GetModelIndex();
	// The gibs' speed in units per second. Forces are usually far above this, so most gibs fly at the limit.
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
		DispatchParticleEffect( "gloun_entburst", GetAbsOrigin(), GetAbsOrigin() + Vector( 0, 0, CollisionProp()->OBBSize().z ), GetAbsAngles() );

		for ( auto &hGib : gibs )
		{
			DissolveRagdoll( hGib, 6 );
		}
	}

	m_GibList.Purge();
	return true;
}

// Every hit on the corpse: pushes it, then checks whether it gibs. The first half runs with
// cl_clientragdoll_normalize_impact 1 (the default), the second half is the old push. Both gib the same way.
void C_BlackMesaClientRagdoll::ImpactTrace( trace_t *pTrace, float flDamage, int iDamageType, const char *pCustomImpactName )
{
	VPROF( "C_BlackMesaClientRagdoll::ImpactTrace" );

	IPhysicsObject *pPhysicsObject = VPhysicsGetObject();
	if ( !pPhysicsObject )
		return;

	if ( cl_clientragdoll_normalize_impact.GetBool() )
	{
		if ( IsReasonableVector( pTrace->startpos ) && IsReasonableVector( pTrace->endpos ) )
		{
			Vector vecStart = ClampVectorCoords( pTrace->startpos );
			Vector vecEnd = ClampVectorCoords( pTrace->endpos );
			float flFraction = pTrace->fraction;
			bool bBlast = ( iDamageType & DMG_BLAST ) != 0;
			bool bBuckshot = ( iDamageType & DMG_BUCKSHOT ) != 0;
			Vector dir = vecEnd - vecStart;

			Vector hitpos = bBlast ? vecStart : ClampVectorCoords( vecStart + dir * flFraction );

			float flForce = RandomFloat( 1024.0f, 2048.0f );
			float flScaledForce = ( bBlast ? 32.0f : 128.0f ) * flDamage * ( bBuckshot ? 2.0f : 1.0f );
			flForce = MAX( flForce, flScaledForce );
			dir = ClampVectorLength( dir.Normalized() * flForce, 65536.0f );

			// apply force where we hit it
			pPhysicsObject->ApplyForceOffset( dir, hitpos );

			m_pRagdoll->ResetRagdollSleepAfterTime();

			if ( CanGib() )
			{
				float flOldHealth = m_health;
				float flHealth = Max( 0.0f, flOldHealth - flDamage );
				if ( fabs( flHealth - flOldHealth ) > FLT_EPSILON )
				{
					m_health = flHealth;
				}

				SBlackMesaGibCriteria criteria;
				criteria.m_pEntity = this;
				criteria.m_flDamage = flDamage;
				// Comes out as -flDamage, because m_health is always 0
				criteria.m_flHealth = flOldHealth - flDamage;
				criteria.m_bitsDamageType = iDamageType;

				if ( BlackMesaGibManager()->ShouldGib( criteria ) && GibRagdoll( hitpos, dir, 0 ) )
				{
					SUB_Remove();
					return;
				}
			}

			ResetBloodPoolThink();
		}
		return;
	}

	Vector dir = pTrace->endpos - pTrace->startpos;
	Vector hitpos = pTrace->endpos;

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
		float flOldHealth = m_health;
		float flHealth = Max( 0.0f, flOldHealth - flDamage );
		if ( fabs( flHealth - flOldHealth ) > FLT_EPSILON )
		{
			m_health = flHealth;
		}

		SBlackMesaGibCriteria criteria;
		criteria.m_pEntity = this;
		criteria.m_flDamage = flDamage;
		criteria.m_flHealth = flOldHealth - flDamage;
		criteria.m_bitsDamageType = iDamageType;

		if ( BlackMesaGibManager()->ShouldGib( criteria ) && GibRagdoll( hitpos, dir, 0 ) )
		{
			SUB_Remove();
			return;
		}
	}

	ResetBloodPoolThink();
}

void C_BlackMesaClientRagdoll::ClientThink( void )
{
	BaseClass::ClientThink();

	if ( m_bReleaseRagdoll || !m_pRagdoll || m_bFadingOut )
		return;

	// deathFlags come from the server: 1 = the killing hit gibbed it, 2 = killed by the gluon.
	// The server only sets the flag. The gibs themselves are made here, on the first think.
	if ( m_gibParams.deathFlags & 1 )
	{
		if ( CanGib() )
		{
			Vector vecForce = m_vecForce;
			Vector vecOrigin = GetAbsOrigin();
			if ( GibRagdoll( vecOrigin, vecForce, m_gibParams.deathFlags ) )
			{
				SUB_Remove();
			}
		}
	}
	else if ( m_gibParams.deathFlags & 2 )
	{
		DissolveRagdoll( this, 6 );						// ENTITY_DISSOLVE_GLUON
	}
	else if ( m_fNextBloodThink < gpGlobals->curtime && m_fNextBloodThink > 0.0f )
	{
		BloodPoolThink();
	}
}

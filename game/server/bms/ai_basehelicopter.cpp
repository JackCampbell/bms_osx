//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of npc_apache and npc_osprey. They fly along path_tracks (ai_trackpather.cpp, the map inputs
//			for it are there too) with the flight model of ai_baseaviator.h.
//
// Bullets, buckshot and melee do no damage and ricochet, except 50cal. Explosives and energy beams do.
// At 0 health it isn't gone yet: it falls as a physics ball, or flies to the nearest info_target_helicoptercrash it
// can see, and only explodes when it touches something. "OnKilled" fires at that moment, not when it is shot down.
//
//=============================================================================//

#include "cbase.h"
#include <algorithm>
#include "ai_basehelicopter.h"
#include "gib.h"
#include "props.h"
#include "fire_smoke.h"
#include "smoke_trail.h"
#include "te_effect_dispatch.h"
#include "particle_parse.h"
#include "physics_saverestore.h"
#include "callqueue.h"
#include "pathtrack.h"
#include "physics_collisionevent.h"
#include "explode.h"
#include "IEffects.h"
#include "vphysics/constraints.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Spawnflags: 32768 waits for the "Activate" input, 65536 flies without the random sway, 131072 no wind on the
// ground, 1048576 no rotor sound.
#define SF_HELICOPTER_AWAIT_INPUT		( 1 << 15 )
#define SF_HELICOPTER_NO_RANDOM_OFFSET	( 1 << 16 )
#define SF_HELICOPTER_NO_ROTORWASH		( 1 << 17 )
#define SF_HELICOPTER_NO_ROTOR_SOUND	( 1 << 20 )		// same bit as the boss flag of npc_apache
#define SF_PATH_FORCE_ANGLES			( 1 << 5 )		// on the path_track, not on the helicopter: face the way the track points

extern short g_sModelIndexWExplosion;

ConVar g_debug_helicopter( "g_debug_helicopter", "0", FCVAR_CHEAT );	// nothing reads this

// info_target_helicoptercrash: where a shot down helicopter crashes. OnCrashed fires when it explodes.
class CTargetHelicopterCrash : public CPointEntity
{
public:
	DECLARE_CLASS( CTargetHelicopterCrash, CPointEntity );
	DECLARE_DATADESC();

	void InputFireCrashOutput( inputdata_t &inputdata )
	{
		m_OnCrashed.FireOutput( this, this );
	}

private:
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad_lead[872 - sizeof( CPointEntity )];
#endif
	COutputEvent	m_OnCrashed;	// 0x368
	// sizeof 896 (0x380)
};

CBaseEntity *CAI_BaseHelicopter::GetTrackPatherTargetEnt()
{
	return GetEnemy();
}

float CAI_BaseHelicopter::GetSpeed()
{
	float flSpeed = GetPathMaxSpeed();
	if ( flSpeed != 0.0f )
	{
		return flSpeed;
	}
	return BaseClass::GetSpeed();
}

void CAI_BaseHelicopter::InputActivate( inputdata_t &inputdata )
{
	StartUp();
}

bool CAI_BaseHelicopter::PathTrackForceAngles()
{
	if ( GetDestPathTarget() )
		return GetDestPathTarget()->HasSpawnFlags( SF_PATH_FORCE_ANGLES );

	return false;
}

bool CAI_BaseHelicopter::GetTrackPatherTarget( Vector *pPos )
{
	if ( GetEnemy() )
	{
		*pPos = GetEnemy()->BodyTarget( GetAbsOrigin(), false );
		return true;
	}

	return false;
}

void CAI_BaseHelicopter::OnRestore()
{
	BaseClass::OnRestore();

	if ( m_pCrashingController )
	{
		m_pCrashingController->SetEventHandler( this );
	}
}

bool CAI_BaseHelicopter::CreateVPhysics()
{
	if ( !m_BoneFollowerManager.GetNumBoneFollowers() )
	{
		IntializeBoneController();
	}

	return BaseClass::CreateVPhysics();
}

void CAI_BaseHelicopter::Precache()
{
	BaseClass::Precache();

	m_RotorSound.Precache();

	PrecacheParticleSystem( "heli_smoke_small" );
	PrecacheParticleSystem( "heli_fire_ball_death" );
}

void CAI_BaseHelicopter::InputEnableRotorSound( inputdata_t &inputdata )
{
	m_RotorSound.TurnOn();
}

void CAI_BaseHelicopter::RemoveComponets()
{
	if ( m_pCrashingController )
	{
		physenv->DestroyMotionController( m_pCrashingController );
		m_pCrashingController = NULL;
	}

	m_RotorWash.StopRotorWash();
	StopLoopingSounds();
	m_BoneFollowerManager.DestroyBoneFollowers();
}

void CAI_BaseHelicopter::UpdateOnRemove()
{
	RemoveComponets();
	StopParticleEffects( this );

	BaseClass::UpdateOnRemove();
}

bool CAI_BaseHelicopter::CreateComponents()
{
	if ( !BaseClass::CreateComponents() )
		return false;

	m_RotorWash.Init( this );
	return true;
}

void CAI_BaseHelicopter::UpdateNavigation()
{
	UpdateTrackNavigation();
}

//-----------------------------------------------------------------------------
// Cause helicopter to immediately accelerate to specified velocity
//-----------------------------------------------------------------------------
void CAI_BaseHelicopter::InputMoveSpecifiedSpeed( inputdata_t &inputdata )
{
	Vector vecVelocity;
	if ( m_flIdealDistance < 1e-3 )
	{
		GetVectors( &vecVelocity, NULL, NULL );
		vecVelocity *= inputdata.value.Float();
	}
	else
	{
		float flSpeed = inputdata.value.Float();
		vecVelocity = m_vecIdealDirection;
		vecVelocity *= flSpeed;
	}

	SetAbsVelocity( vecVelocity );
}

// Snaps to the angles at once, "pitch yaw roll".
void CAI_BaseHelicopter::InputSetAngles( inputdata_t &inputdata )
{
	const char *pAngles = inputdata.value.String();

	QAngle angles;
	UTIL_StringToVector( angles.Base(), pAngles );
	SetAbsAngles( angles );
}

void CAI_BaseHelicopter::InputDisableRotorSound( inputdata_t &inputdata )
{
	m_RotorSound.TurnOff( 0.0f );
}

void CAI_BaseHelicopter::InputKill( inputdata_t &inputdata )
{
	CBaseEntity *pOwner = GetOwnerEntity();
	if ( pOwner )
	{
		pOwner->DeathNotice( this );
		SetOwnerEntity( NULL );
	}

	UTIL_Remove( this );
}

// DMG_PHYSGUN is the mark for a real kill. npc_apache survives any other damage, see its OnTakeDamage_Alive.
void CAI_BaseHelicopter::InputSelfDestruct( inputdata_t &inputdata )
{
	if ( IsAlive() )
	{
		CTakeDamageInfo info( inputdata.pCaller, inputdata.pActivator, m_iHealth, DMG_BLAST | DMG_PHYSGUN );
		TakeDamage( info );
	}
}

void CAI_BaseHelicopter::FindNearestCrashPoint()
{
	float flNearestDistSqr = MAX_TRACE_LENGTH * MAX_TRACE_LENGTH;

	CBaseEntity *pCrashPoint = NULL;
	while ( ( pCrashPoint = gEntList.FindEntityByClassname( pCrashPoint, "info_target_helicoptercrash" ) ) != NULL )
	{
		float flDistSqr = ( pCrashPoint->WorldSpaceCenter() - WorldSpaceCenter() ).LengthSqr();
		if ( flDistSqr < flNearestDistSqr )
		{
			trace_t tr;
			UTIL_TraceLine( WorldSpaceCenter(), pCrashPoint->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );
			if ( tr.fraction == 1.0f )
			{
				SetMotionTarget( pCrashPoint );
				flNearestDistSqr = flDistSqr;
			}
		}
	}
}

void CAI_BaseHelicopter::StartNPC()
{
	BaseClass::StartNPC();

	if ( !HasSpawnFlags( SF_HELICOPTER_AWAIT_INPUT ) )
	{
		StartUp();
	}
}

// No model gibs when it had a crash target.
bool CAI_BaseHelicopter::ShouldGib( const CTakeDamageInfo &info )
{
	if ( GetMotionTarget() )
		return false;

	if ( IsEFlagSet( EFL_IS_BEING_LIFTED_BY_BARNACLE ) || ( GetFlags() & FL_TRANSRAGDOLL ) || m_nRenderFX == kRenderFxRagdoll || IsEFlagSet( EFL_KILLME ) )
		return false;

	return true;
}

void CAI_BaseHelicopter::SetTransmit( CCheckTransmitInfo *pInfo, bool bAlways )
{
	// Are we already marked for transmission?
	if ( pInfo->m_pTransmitEdict->Get( entindex() ) )
		return;

	BaseClass::SetTransmit( pInfo, bAlways );

	m_RotorWash.Transmit( pInfo, bAlways );
}

void CAI_BaseHelicopter::InputSetHealth( inputdata_t &inputdata )
{
	if ( inputdata.value.Int() > m_iMaxHealth )
	{
		SetHealth( inputdata.value.Int() );
		// More than the maximum also raises the maximum.
		m_iMaxHealth = std::max( m_iMaxHealth.Get(), m_iHealth.Get() );
	}
	else
	{
		SetHealth( inputdata.value.Int() );
	}
}

bool CAI_BaseHelicopter::Event_Gibbed( const CTakeDamageInfo &info )
{
	if ( m_lifeState == LIFE_DEAD )
		return false;

	if ( GetMotionTarget() )
	{
		GetMotionTarget()->AcceptInput( "FireCrashOutput", this, this, variant_t(), 0 );
	}

	m_OnKilled.FireOutput( this, this );

	RemoveComponets();

	UTIL_ScreenShake( GetAbsOrigin(), 25.0, 150.0, 1.0, 750, SHAKE_START );

	m_lifeState = LIFE_DEAD;

	return BaseClass::Event_Gibbed( info );
}

void CAI_BaseHelicopter::VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
{
	int otherIndex = !index;
	CBaseEntity *pOther = pEvent->pEntities[otherIndex];

	if ( pOther == this )
		return;

	if ( !IsAlive() )
	{
		Vector vecDamagePos;
		pEvent->pInternalData->GetSurfaceNormal( vecDamagePos );

		CTakeDamageInfo info( pOther, pOther, 1.0f, DMG_BLAST );
		CalculateExplosiveDamageForce( &info, vecDamagePos, GetAbsOrigin() );

		g_PostSimulationQueue.QueueCall( this, &CAI_BaseHelicopter::Event_Gibbed, info );
	}

	BaseClass::VPhysicsCollision( index, pEvent );
}

void CAI_BaseHelicopter::ComputeRandomOffset()
{
	// Sway: every second a new point within 25 units of the one it should be at.
	m_vRandomOffset.Random( -25.0f, 25.0f );
	m_flRandomOffsetTime = gpGlobals->curtime + 1.0f;
}

void CAI_BaseHelicopter::ComputeIdealPosition( Vector &vecPosition )
{
	if ( HasSpawnFlags( SF_HELICOPTER_NO_RANDOM_OFFSET ) )
	{
		m_vRandomOffset.Init();
	}
	else if ( gpGlobals->curtime >= m_flRandomOffsetTime )
	{
		ComputeRandomOffset();
	}




	if ( IsLeading() && GetEnemy() && IsOnPathTrack() )
	{
		ComputePointAlongCurrentPath( GetSpeed(), 0.0f, &vecPosition );
		vecPosition += m_vRandomOffset;
		return;
	}

	VectorSubtract( GetDesiredPosition(), GetAbsOrigin(), vecPosition );
	float flDistToDesiredPosition = sqrtf( vecPosition.LengthSqr() );

	if ( flDistToDesiredPosition > GetSpeed() )
	{
		float flSpeed = GetSpeed();
		float flMaxSpeed = std::min( GetAbsVelocity().Length() + GetMaxAngularAccel().Length(), flSpeed );
		vecPosition *= flMaxSpeed / flDistToDesiredPosition;
	}
	else if ( IsOnPathTrack() )
	{
		Vector vecDestVelocity;
		ComputeNormalizedDestVelocity( &vecDestVelocity );
		vecDestVelocity *= GetSpeed();
		VectorMA( vecPosition, 1.0f - flDistToDesiredPosition / GetSpeed(), vecDestVelocity, vecPosition );
	}

	vecPosition += GetAbsOrigin() + m_vRandomOffset;
}

bool CAI_BaseHelicopter::OverrideMove( float flInterval )
{
	UpdateNavigation();

	BaseClass::OverrideMove( flInterval );
	return true;
}

// For the small explosions on the hull while it is being shot, which are only for show: one each time health
// passes a fifth (energy beams), a third (50cal) or a fifteenth (everything else) of the maximum.
static FORCEINLINE int GetHealthStep( CBaseEntity *pEntity, int iHealth, float flSteps )
{
	return (int)( (float)iHealth / pEntity->GetMaxHealth() * flSteps );
}

static inline bool HealthStepChanged( CBaseEntity *pEntity, int iOldHealth, float flSteps )
{
	int iOldStep = GetHealthStep( pEntity, iOldHealth, flSteps );
	return GetHealthStep( pEntity, pEntity->m_iHealth, flSteps ) != iOldStep;
}

int CAI_BaseHelicopter::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	int iOldHealth = m_iHealth;
	int nResult = BaseClass::OnTakeDamage_Alive( info );

	if ( iOldHealth != m_iHealth )
	{
		if ( info.GetDamageType() & DMG_ENERGYBEAM )
		{
			if ( HealthStepChanged( this, iOldHealth, 5.0f ) )
				CreateExplosion( true, Vector( 0, 0, 0 ) );
		}
		else if ( info.GetAmmoType() == 13 )			// 50cal
		{
			if ( HealthStepChanged( this, iOldHealth, 3.0f ) )
				CreateExplosion( true, Vector( 0, 0, 0 ) );
		}
		else
		{
			if ( HealthStepChanged( this, iOldHealth, 15.0f ) )
				CreateExplosion( true, info.GetDamagePosition() );
		}
	}

	return nResult;
}

void CAI_BaseHelicopter::Spawn()
{
	AddSolidFlags( FSOLID_CUSTOMRAYTEST | FSOLID_CUSTOMBOXTEST );
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );

	SetDefaultEyeOffset();

	SetPauseState( PAUSE_NO_PAUSE );
	m_flFieldOfView = -1.0f;

	SetBloodColor( BLOOD_COLOR_MECH );

	SetHullType( HULL_LARGE_CENTERED );
	SetHullSizeNormal();

	CapabilitiesAdd( bits_CAP_SQUAD );

	BaseClass::Spawn();
	SetBoneCacheFlags( BCF_NO_ANIMATION_SKIP );
}

void CAI_BaseHelicopter::InputEnableRotorWash( inputdata_t &inputdata )
{
	RemoveSpawnFlags( SF_HELICOPTER_NO_ROTORWASH );
}

void CAI_BaseHelicopter::InputDisableRotorWash( inputdata_t &inputdata )
{
	AddSpawnFlags( SF_HELICOPTER_NO_ROTORWASH );
}

void CAI_BaseHelicopter::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	CTakeDamageInfo newInfo = info;

	// Ammo type 13 is 50cal, counted in the order of bms_ammodef.cpp. Inserting an ammo type before it breaks this.
	if ( newInfo.GetAmmoType() != 13 && ( ( newInfo.GetDamageType() & DMG_BULLET ) || ( newInfo.GetDamageType() & DMG_CLUB ) || ( newInfo.GetDamageType() & DMG_BUCKSHOT ) ) )
	{
		g_pEffects->Ricochet( ptr->endpos, ptr->plane.normal );

		Vector vecReflect;
		VectorMA( vecDir, -2.0f * DotProduct( vecDir, ptr->plane.normal ), ptr->plane.normal, vecReflect );
		vecReflect += RandomVector( -0.2f, 0.2f );

		trace_t tr;
		UTIL_TraceLine( ptr->endpos, ptr->endpos + vecReflect * 8192.0f, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
		// the ricochet is only a tracer, it hits nobody
		UTIL_Tracer( tr.startpos, tr.endpos, 0, TRACER_DONT_USE_ATTACHMENT, 3000.0f, true );

		newInfo.SetDamage( 0 );
	}

	BaseClass::TraceAttack( newInfo, vecDir, ptr, pAccumulator );
}

void CAI_BaseHelicopter::InputMoveTopSpeed( inputdata_t &inputdata )
{
	inputdata_t move;
	move.value.SetFloat( GetMaxSpeed() );
	InputMoveSpecifiedSpeed( move );
}

void CAI_BaseHelicopter::StartUp()
{
	if ( HasSpawnFlags( SF_HELICOPTER_AWAIT_INPUT ) )
	{
		RemoveSpawnFlags( SF_HELICOPTER_AWAIT_INPUT );
	}

	if ( !HasSpawnFlags( SF_HELICOPTER_NO_ROTOR_SOUND ) )
	{
		m_RotorSound.AttachTo( this );
		m_RotorSound.TurnOn();
	}

	m_RotorWash.StartRotorWash();

	AddSpawnFlags( SF_NPC_ALWAYSTHINK | SF_NPC_LONG_RANGE );

	Wake();

	SetEfficiency( AIE_NORMAL );
	SetIdealState( NPC_STATE_ALERT );
}

void CAI_BaseHelicopter::CreateRandomExplosion( int nCount )
{
	if ( GetModelPtr() )
	{
		for ( int i = 0; i < std::min( GetModelPtr()->numbones(), nCount ); i++ )
		{
			CreateExplosion( false, Vector( 0, 0, 0 ) );
		}
	}
}

void CAI_BaseHelicopter::RunAI()
{
	BaseClass::RunAI();

	m_BoneFollowerManager.UpdateBoneFollowers( this );
	m_RotorWash.Update();

	if ( m_lifeState == LIFE_DYING )
	{
		CreateRandomExplosion( random->RandomInt( 0, 2 ) );
	}
}

// Turns it into a falling physics sphere. With a crash target gravity is off and it is steered there at top speed.
void CAI_BaseHelicopter::Event_Killed( const CTakeDamageInfo &info )
{
	m_RotorWash.StopRotorWash();

	SendOnKilledGameEvent( info );

	CleanupOnDeath( info.GetAttacker() );

	CreateRandomExplosion( 4 );

	objectparams_t params = g_PhysDefaultObjectParams;
	params.pGameData = static_cast<void *>( this );

	float flRadius = CollisionProp()->BoundingRadius();
	SetCollisionBounds( -Vector( flRadius, flRadius, flRadius ), Vector( flRadius, flRadius, flRadius ) );

	IPhysicsObject *pPhysicsObject = physenv->CreateSphereObject( flRadius, 0, WorldSpaceCenter(), GetAbsAngles(), &params, false );
	if ( pPhysicsObject )
	{
		VPhysicsDestroyObject();
		VPhysicsSetObject( pPhysicsObject );

		SetAirSpeed( GetMaxSpeed() );
		SetHomingLinearPrecision( 0.25f );
		SetHomingAngularPrecision( 0.01f );

		FindNearestCrashPoint();

		AngularImpulse angImpulse( 0, 0, 100 );
		pPhysicsObject->Wake();
		pPhysicsObject->SetVelocity( &GetAbsVelocity(), &angImpulse );

		if ( GetMotionTarget() )
		{
			pPhysicsObject->EnableGravity( false );
			pPhysicsObject->EnableDrag( false );

			m_pCrashingController = physenv->CreateMotionController( this );
			m_pCrashingController->AttachObject( pPhysicsObject, false );
		}

		SetMoveType( MOVETYPE_VPHYSICS );
		SetSolid( SOLID_BBOX );
		SetSolidFlags( FSOLID_NOT_STANDABLE );

		m_BoneFollowerManager.DestroyBoneFollowers();

		m_takedamage = DAMAGE_NO;
		m_lifeState = LIFE_DYING;
	}
	else
	{
		Warning( "Helicopter could not initialize vphysics, attempting to gib instead\n" );
		Event_Gibbed( info );
	}
}

//-----------------------------------------------------------------------------
void Chopper_CreateChunk( CBaseEntity *pChopper, const Vector &vecChunkPos, const QAngle &vecChunkAngles, const char *pszChunkName, bool bSmall )
{
	// Drop a flaming, smoking chunk.
	CGib *pChunk = CREATE_ENTITY( CGib, "gib" );
	pChunk->Spawn( pszChunkName );
	pChunk->SetBloodColor( DONT_BLEED );

	pChunk->SetAbsOrigin( vecChunkPos );
	pChunk->SetAbsAngles( vecChunkAngles );

	pChunk->SetOwnerEntity( pChopper );
	
	if ( bSmall )
	{
		pChunk->m_lifeTime = random->RandomFloat( 0.5f, 1.0f );
		pChunk->SetSolidFlags( FSOLID_NOT_SOLID );
		pChunk->SetSolid( SOLID_BBOX );
		pChunk->AddEffects( EF_NODRAW );
		pChunk->SetGravity( UTIL_ScaleForGravity( 400 ) );
	}
	else
	{
		pChunk->m_lifeTime = 5.0f;
	}
	
	pChunk->SetCollisionGroup( COLLISION_GROUP_DEBRIS );
	
	// Set the velocity
	Vector vecVelocity;
	AngularImpulse angImpulse;

	QAngle angles;
	angles.x = random->RandomFloat( -70, 20 );
	angles.y = random->RandomFloat( 0, 360 );
	angles.z = 0.0f;
	AngleVectors( angles, &vecVelocity );
	
	vecVelocity *= random->RandomFloat( 550, 800 );
	vecVelocity += pChopper->GetAbsVelocity();

	angImpulse = RandomAngularImpulse( -180, 180 );

	pChunk->SetAbsVelocity( vecVelocity );

	if ( bSmall == false )
	{
		IPhysicsObject *pPhysicsObject = pChunk->VPhysicsInitNormal( SOLID_VPHYSICS, pChunk->GetSolidFlags(), false );
		
		if ( pPhysicsObject )
		{
			pPhysicsObject->EnableMotion( true );
			pPhysicsObject->SetVelocity(&vecVelocity, &angImpulse );
		}
	}
	
	CFireTrail *pFireTrail = CFireTrail::CreateFireTrail();

	if ( pFireTrail == NULL )
		return;

	pFireTrail->FollowEntity( pChunk, "" );
	pFireTrail->SetParent( pChunk, 0 );
	pFireTrail->SetLocalOrigin( vec3_origin );
	pFireTrail->SetMoveType( MOVETYPE_NONE );
	pFireTrail->SetLifetime( pChunk->m_lifeTime );
}

void CAI_BaseHelicopter::CreateExplosion( bool bChunks, Vector vecPosition )
{
	if ( vecPosition.IsZero() )
	if ( GetModelPtr() )
	{
		matrix3x4_t matBone;
		GetBoneTransform( random->RandomInt( 0, GetModelPtr()->numbones() ), matBone );
		MatrixGetColumn( matBone, 3, vecPosition );
	}

	int nModel = g_sModelIndexFireball;
	if ( enginetrace->GetPointContents( vecPosition, MASK_WATER ) & MASK_WATER )
	{
		nModel = g_sModelIndexWExplosion;
	}

	CPASFilter filter( vecPosition );
	// Effect only, no damage to anyone nearby.
	te->Explosion( filter, 0.0, &vecPosition, nModel, 3.0, 25, TE_EXPLFLAG_NONE, 128, 25 );

	UTIL_ScreenShake( vecPosition, 25.0, 150.0, 1.0, 750, SHAKE_START );

	if ( bChunks )
	{
		for ( int i = 0; i < 2; i++ )
		{
			Chopper_CreateChunk( this, vecPosition, RandomAngle( 0, 360 ), g_PropDataSystem.GetRandomChunkModel( "MetalChunks" ), true );
		}
	}
}

CAI_BaseHelicopter::CAI_BaseHelicopter( const char *pszRotorSound ) : m_RotorSound( pszRotorSound, 1.0f, 100.0f, 8016.0f )
{
	m_flRandomOffsetTime = -1.0f;
	m_vRandomOffset.Init();
	m_bForceServerGibs = true;
}

void CAI_BaseHelicopter::ValidateGoalPosition( Vector &vecPosition )
{
}

bool CAI_BaseHelicopter::IsCrashing()
{
	return m_lifeState != LIFE_ALIVE;
}

bool CAI_BaseHelicopter::PassesDamageFilter( const CTakeDamageInfo &info )
{
	return BaseClass::PassesDamageFilter( info );
}

void CAI_BaseHelicopter::IntializeBoneController()
{
}

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CAI_BaseHelicopter )	// base CAI_TrackPather
	DEFINE_INPUTFUNC( FIELD_VOID, "Activate", InputActivate ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableRotorWash", InputEnableRotorWash ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableRotorWash", InputDisableRotorWash ),
	DEFINE_INPUTFUNC( FIELD_VOID, "MoveTopSpeed", InputMoveTopSpeed ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "MoveSpecifiedSpeed", InputMoveSpecifiedSpeed ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetAngles", InputSetAngles ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableRotorSound", InputEnableRotorSound ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableRotorSound", InputDisableRotorSound ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Kill", InputKill ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SelfDestruct", InputSelfDestruct ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetHealth", InputSetHealth ),
	DEFINE_OUTPUT( m_OnKilled, "OnKilled" ),	// +0xf88
	DEFINE_FIELD( m_flRandomOffsetTime, FIELD_TIME ),	// +0xf30
	DEFINE_FIELD( m_vRandomOffset, FIELD_VECTOR ),	// +0xf34
	DEFINE_EMBEDDED( m_BoneFollowerManager ),	// +0xf70 td=CBoneFollowerManager
	DEFINE_EMBEDDED( m_RotorWash ),	// +0xf40 td=CAI_RotorWash
	DEFINE_EMBEDDED( m_RotorSound ),	// +0xfa0 td=CDopplerEffectHelper
	DEFINE_PHYSPTR( m_pCrashingController ),	// +0xf2c
	DEFINE_FIELD( m_flNearAttackDistance, FIELD_FLOAT ),	// +0xee8
	DEFINE_FIELD( m_flFarAttackDistance, FIELD_FLOAT ),	// +0xeec
	DEFINE_FIELD( m_flSpeed, FIELD_FLOAT ),	// +0xefc
	DEFINE_FIELD( m_hCurTarget, FIELD_EHANDLE ),	// +0xf00
END_DATADESC()

LINK_ENTITY_TO_CLASS( info_target_helicoptercrash, CTargetHelicopterCrash );	// sizeof 896

BEGIN_DATADESC( CTargetHelicopterCrash )	// base CBaseEntity
	DEFINE_INPUTFUNC( FIELD_VOID, "FireCrashOutput", InputFireCrashOutput ),
	DEFINE_OUTPUT( m_OnCrashed, "OnCrashed" ),	// +0x368
END_DATADESC()


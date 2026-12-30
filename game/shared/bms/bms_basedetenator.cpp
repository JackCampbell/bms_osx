//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the Black Mesa grenades and projectiles ("detenators")
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "bms_shareddefs.h"
#include "hl2_shareddefs.h"
#ifndef CLIENT_DLL
#include "soundent.h"
#include "explode.h"
#include "te.h"
#include "ipredictionsystem.h"
#include "gamerules.h"
#include "player.h"
#include "saverestore_utlvector.h"

extern short g_sModelIndexWExplosion;
#else
#include "c_bms_player.h"
#endif
#line 22

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

BEGIN_DATADESC( CBlackMesaBaseDetonator )
	DEFINE_FIELD( m_hThrower, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hOriginalThrower, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flDamage, FIELD_FLOAT ),
	DEFINE_FIELD( m_flDamageRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_nDamageType, FIELD_INTEGER ),
	DEFINE_FIELD( m_flShakeAmplitude, FIELD_FLOAT ),
	DEFINE_FIELD( m_flShakeRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_flAIWarnRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_flAIWarnTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flDetonateTimer, FIELD_FLOAT ),
	DEFINE_FIELD( m_nDetenatorID, FIELD_INTEGER ),
	DEFINE_FIELD( m_flTrackAcceleration, FIELD_FLOAT ),
	DEFINE_FIELD( m_flTrackDrag, FIELD_FLOAT ),
	DEFINE_FIELD( m_flTrackInitialSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_flTrackMaxSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_flCreationTime, FIELD_TIME ),
	DEFINE_FIELD( m_vecTargetPos, FIELD_VECTOR ),
	DEFINE_UTLVECTOR( m_DetenatorDeathNoticeList, FIELD_EHANDLE ),
	DEFINE_FUNCTION( Detonate ),
	DEFINE_FUNCTION( DetonateThink ),
	DEFINE_FUNCTION( DetonateTrackThink ),
	DEFINE_FUNCTION( ExplodeTouch ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CBlackMesaBaseDetonator, DT_BlackMesaBaseDetonator )
	SendPropEHandle( SENDINFO( m_hThrower ) ),
	SendPropEHandle( SENDINFO( m_hOriginalThrower ) ),
	SendPropBool( SENDINFO( m_bShouldAttempNearMiss ) ),
END_SEND_TABLE()

void CBlackMesaBaseDetonator::SelectModel( void )
{
}

CBaseEntity *CBlackMesaBaseDetonator::FindPotentialTarget( void ) const
{
	return NULL;
}

bool CBlackMesaBaseDetonator::UseInitialTarget( void )
{
	return false;
}

bool CBlackMesaBaseDetonator::ShouldMakeDangerSound( void ) const
{
	return true;
}

bool CBlackMesaBaseDetonator::ShouldMakeDangerSoundThink( void ) const
{
	return true;
}

int CBlackMesaBaseDetonator::GetDangerSoundFlags( void ) const
{
	return SOUND_DANGER | SOUND_CONTEXT_PLAYER_VEHICLE;
}

// Never called: Explode() uses GetDangerSoundFlags() too
int CBlackMesaBaseDetonator::GetDangerSoundFlagsExplode( void ) const
{
	return SOUND_DANGER | SOUND_CONTEXT_EXPLOSION | SOUND_CONTEXT_PLAYER_VEHICLE;
}

void CBlackMesaBaseDetonator::DispatchExplodeDecal( trace_t *pTrace )
{
	UTIL_DecalTrace( pTrace, "Scorch" );
}

void CBlackMesaBaseDetonator::DispatchExplodeSound( void )
{
	EmitSound( "BaseGrenade.Explode" );
}

void CBlackMesaBaseDetonator::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !CanBePickedUp() )
		return;

	CBasePlayer *pPlayer = ToBasePlayer( pActivator );
	if ( pPlayer )
	{
		pPlayer->PickupObject( this, false );
	}
}

void CBlackMesaBaseDetonator::DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal )
{
	int contents = enginetrace->GetPointContents( vecOrigin, MASK_WATER );
	bool bInWater = ( contents & MASK_WATER ) != 0;
	int nModelIndex = bInWater ? g_sModelIndexWExplosion : g_sModelIndexFireball;

	Vector vecExplosionPos = vecOrigin + vecNormal * 16.0f;

	CDisablePredictionFiltering disabler;
	CPASFilter filter( vecExplosionPos );
	te->Explosion( filter, -1.0, // don't apply cl_interp delay
		&vecExplosionPos,
		nModelIndex,
		// scale of the fireball sprite
		m_flDamageRadius * .03,
		25,
		TE_EXPLFLAG_NONE,
		m_flDamageRadius,
		m_flDamage,
		&vecNormal );
}

// Shot down = explodes. Only possible where the derived class sets DAMAGE_YES and a health value.
void CBlackMesaBaseDetonator::Event_Killed( const CTakeDamageInfo &info )
{
	m_takedamage = DAMAGE_NO;
	m_iHealth = 0;

	Detonate();
}

// Think function of everything that steers (rockets, energy balls). Runs 16 times a second.
void CBlackMesaBaseDetonator::DetonateTrackThink( void )
{
	if ( !IsInWorld() )
	{
		Remove();
		return;
	}

	if ( m_flDetonateTimer >= 0.0f && m_flDetonateTimer - gpGlobals->curtime <= 0.0f )
	{
		Detonate();
		return;
	}

	if ( ShouldMakeDangerSound() && ShouldMakeDangerSoundThink() )
	{
		int nSoundFlags = GetDangerSoundFlags();
		CSoundEnt::InsertSound( nSoundFlags, GetAbsOrigin() + GetAbsVelocity() * 0.5, GetAbsVelocity().Length(), 0.0625f, this );
	}

	Vector vecTarget;
	CalculateTrackTargetPosition( vecTarget );

	Vector vecDir = vecTarget - GetAbsOrigin();
	VectorNormalize( vecDir );

	float flDist = GetAbsOrigin().DistTo( vecTarget );
	if ( flDist < m_flTrackMinDistance )
	{
		vecDir.Invalidate();
	}

	if ( flDist < m_flTrackLeadDistance )
	{
		trace_t tr;
		UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin() + vecDir * m_flTrackLeadDistance * 4.0f, Vector( -4.0f ), Vector( 4.0f ), MASK_SOLID | MASK_WATER, this, COLLISION_GROUP_PROJECTILE, &tr );

		if ( tr.surface.flags & SURF_SKY )
		{
			UTIL_Remove( this );
			return;
		}

		Explode( &tr );
		return;
	}

	Vector vecVelocity;
	CalculateTrackVelocity( vecDir, vecVelocity );

	QAngle angAngles;
	VectorAngles( vecVelocity, angAngles );
	SetAbsAngles( angAngles );
	SetAbsVelocity( vecVelocity );

	if ( GetWaterLevel() == 3 )
	{
		UTIL_BubbleTrail( GetAbsOrigin() - GetAbsVelocity() * 0.1f, GetAbsOrigin(), 4 );
	}

	SetNextThink( gpGlobals->curtime + 0.0625f );
#line 205
}

// Default think function, set by Init(): only the fuse, slowing down in water and warning NPCs
void CBlackMesaBaseDetonator::DetonateThink( void )
{
	if ( !IsInWorld() )
	{
		Remove();
		return;
	}

	if ( m_flDetonateTimer >= 0.0f && m_flDetonateTimer - gpGlobals->curtime <= 0.0f )
	{
		Detonate();
		return;
	}

	if ( GetMoveType() == MOVETYPE_FLYGRAVITY && !( GetFlags() & FL_FLY ) )
	{
		if ( GetWaterType() > 0 )
		{
			Vector vecVelocity = GetAbsVelocity();
			SetAbsVelocity( vecVelocity - vecVelocity * gpGlobals->frametime * 4.0f );
		}
	}

	if ( ShouldMakeDangerSound() )
	{
		int nSoundFlags = GetDangerSoundFlags();
		// Placed half a second ahead. Its range is the current speed, so a resting grenade warns nobody.
		// 0x40000000 has no name: npc_tentacle ignores sounds with it.
		CSoundEnt::InsertSound( nSoundFlags | 0x40000000, GetAbsOrigin() + GetAbsVelocity() * 0.5, GetAbsVelocity().Length(), 0.0625f, this );
	}

	SetNextThink( gpGlobals->curtime + 0.0625f );
}

void CBlackMesaBaseDetonator::CalculateTrackVelocity( const Vector &vecDir, Vector &vecVelocity )
{
	float flTickScale = IsSimulatingOnAlternateTicks() ? 2.0f : 1.0f;

	Vector vecCurDir = GetAbsVelocity().Normalized();
#line 245

	// Under water nothing that steers goes faster than 320 units/s
	float flMaxSpeed = ( GetWaterLevel() == 3 ) ? 320.0f : m_flTrackMaxSpeed;

	float flSpeed = MAX( 0.0f, gpGlobals->curtime - m_flCreationTime ) * m_flTrackAcceleration * flTickScale + m_flTrackInitialSpeed;
	flSpeed = clamp( flSpeed, 0.0f, flMaxSpeed );

	Vector vecTargetDir = vecDir.IsValid() ? vecDir : vecCurDir;
	float flDrag = vecTargetDir.IsZero( 0.01f ) ? 0.0f : m_flTrackDrag;
	vecVelocity = Lerp( flDrag, vecCurDir, vecTargetDir ).Normalized() * flSpeed;
}

void CBlackMesaBaseDetonator::Detonate( void )
{
	trace_t		tr;
	Vector		vecForward;

	SetThink( NULL );

	AngleVectors( GetAbsAngles(), &vecForward );

	Vector vecSpot = GetAbsOrigin() + vecForward * 8;
	Vector vecEnd = GetAbsOrigin() + vecForward * -32;
	UTIL_TraceLine( vecSpot, vecEnd, MASK_SHOT_HULL, this, COLLISION_GROUP_NONE, &tr );

	if ( tr.startsolid )
	{
		UTIL_TraceLine( GetAbsOrigin(), vecEnd, MASK_SHOT_HULL, this, COLLISION_GROUP_NONE, &tr );
	}

	Explode( &tr );

	// The screen only shakes on this path (fuse, shot down, triggered). Exploding on touch does not shake it.
	if ( m_flShakeAmplitude )
	{
		float flRad = m_flShakeRadius;
		float flAmp = m_flShakeAmplitude;
		UTIL_ScreenShake( GetAbsOrigin(), flAmp, 150.0f, 1.0f, flRad, SHAKE_START );
	}
}

// Where to steer: the entity from FindPotentialTarget(), else once the point given to Create() (only if
// UseInitialTarget() says so), else straight ahead
void CBlackMesaBaseDetonator::CalculateTrackTargetPosition( Vector &vecTarget )
{
	CBaseEntity *pTarget = FindPotentialTarget();
	if ( pTarget )
	{
		vecTarget = pTarget->BodyTarget( GetAbsOrigin(), true );
		InvalidateTargetPos();
	}
	else
	{
		if ( GetTargetPos().IsValid() && UseInitialTarget() )
		{
			vecTarget = GetTargetPos();
			InvalidateTargetPos();
			return;
		}

		if ( GetAbsVelocity().IsValid() )
		{
			vecTarget = GetAbsOrigin() + GetAbsVelocity() * 2.0f;
		}
		else
		{
			Vector vecForward;
			AngleVectors( GetAbsAngles(), &vecForward );
			vecTarget = GetAbsOrigin() + vecForward * 128.0f;
		}
	}
}

// Passes through its thrower, triggers and other grenades. Touching the sky removes it without an explosion.
void CBlackMesaBaseDetonator::ExplodeTouch( CBaseEntity *pOther )
{
	if ( pOther == GetThrower() )
		return;

	if ( !pOther->IsSolid() || pOther->IsSolidFlagSet( FSOLID_TRIGGER | FSOLID_VOLUME_CONTENTS ) )
		return;

	if ( pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_GRENADE || pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_PROJECTILE )
		return;

	const trace_t *pTrace = &CBaseEntity::GetTouchTrace();
	if ( pTrace->surface.flags & SURF_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	trace_t tr;
	memcpy( &tr, pTrace, sizeof( trace_t ) );
	Explode( &tr );
}

void CBlackMesaBaseDetonator::Explode( trace_t *pTrace )
{
	SetModelName( NULL_STRING );//invisible
	AddSolidFlags( FSOLID_NOT_SOLID );

	m_takedamage = DAMAGE_NO;
	m_iHealth = 0;

	Vector vecAbsOrigin = GetAbsOrigin();
	Vector vecNormal = pTrace->DidHit() ? pTrace->plane.normal : Vector( 0, 0, 1 );

	DispatchExplosionFx( vecAbsOrigin, vecNormal );

	if ( ShouldMakeDangerSound() && m_flAIWarnRadius > 0.0f && m_flAIWarnTime > 0.0f )
	{
		int nSoundFlags = GetDangerSoundFlags();
		CSoundEnt::InsertSound( nSoundFlags, vecAbsOrigin, m_flAIWarnRadius, m_flAIWarnTime );
	}

	// Use the thrower's position as the reported position
	Vector vecReported = GetThrower() ? GetThrower()->GetAbsOrigin() : vec3_origin;

	if ( GetDamage() > 0.0f && m_flDamageRadius > 0.0f )
	{
		CTakeDamageInfo info( this, GetThrower(), vec3_origin, GetAbsOrigin(), GetDamage(), GetDamageType(), 0, &vecReported );
#ifdef _MSC_VER
		float flDamageRadius = m_flDamageRadius;
		g_pGameRules->RadiusDamage( info, GetAbsOrigin(), flDamageRadius, CLASS_NONE, NULL );
#else
		g_pGameRules->RadiusDamage( info, GetAbsOrigin(), m_flDamageRadius, CLASS_NONE, NULL );
#endif
	}

	DispatchExplodeDecal( pTrace );
	DispatchExplodeSound();

	SetTouch( NULL );
	SetSolid( SOLID_NONE );

	AddEffects( EF_NODRAW );
	SetAbsVelocity( vec3_origin );

	SetThink( &CBaseEntity::SUB_Remove );
	SetNextThink( gpGlobals->curtime + 0.1f );
}

#else

BEGIN_DATADESC( CBlackMesaBaseDetonator )
END_DATADESC()

IMPLEMENT_CLIENTCLASS( C_BlackMesaBaseDetonator, DT_BlackMesaBaseDetonator, CBlackMesaBaseDetonator )

BEGIN_RECV_TABLE( C_BlackMesaBaseDetonator, DT_BlackMesaBaseDetonator )
	RecvPropEHandle( RECVINFO( m_hThrower ) ),
	RecvPropEHandle( RECVINFO( m_hOriginalThrower ) ),
	RecvPropBool( RECVINFO( m_bShouldAttempNearMiss ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA( CBlackMesaBaseDetonator )
	DEFINE_PRED_FIELD( m_hThrower, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()

C_BlackMesaBaseDetonator::C_BlackMesaBaseDetonator()
{
	m_bShouldAttempNearMiss = false;
	m_flNextNearMissCheck = 0.0f;
	m_bNearMissPlayed = false;
#ifdef _MSC_VER
	m_hThrower = NULL;
	m_hOriginalThrower = NULL;
#endif
}

C_BlackMesaBaseDetonator::~C_BlackMesaBaseDetonator()
{
}

#endif // !CLIENT_DLL
#line 399
CBaseCombatCharacter *CBlackMesaBaseDetonator::GetThrower( void ) const
{
	if ( m_hThrower.Get() )
		return m_hThrower.Get()->MyCombatCharacterPointer();

	return NULL;
}

void CBlackMesaBaseDetonator::SetThrower( CBaseCombatCharacter *pThrower )
{
	m_hThrower = pThrower;

	if ( m_hOriginalThrower.Get() == NULL )
	{
		m_hOriginalThrower = pThrower;
	}
}

#ifndef CLIENT_DLL
#line 418
void CBlackMesaBaseDetonator::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	IPhysicsObject *pPhysicsObject = VPhysicsGetObject();
	if ( pPhysicsObject )
	{
		pPhysicsObject->AddVelocity( &vecVelocity, &vecAngVelocity );
	}
	else
	{
		SetAbsVelocity( vecVelocity );
		SetLocalAngularVelocity( QAngle( vecAngVelocity.x, vecAngVelocity.y, vecAngVelocity.z ) );
	}

	// The launch speed is also the start of the acceleration curve
	m_flTrackInitialSpeed = vecVelocity.Length();

	SetThrower( pThrower );
	ChangeTeam( pThrower ? pThrower->GetTeamNumber() : TEAM_UNASSIGNED );

	SetThink( &CBlackMesaBaseDetonator::DetonateThink );
	SetNextThink( gpGlobals->curtime );
}

CBlackMesaBaseDetonator *CBlackMesaBaseDetonator::Create( BMDetenatorID iID, const Vector &vecTarget, const Vector &vecOrigin, float flSpeed, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher )
{
#ifdef BMS_WIN32_SERVER
	if ( static_cast< unsigned int >( iID ) > DETENATOR_MAX - 1 )
#else
	if ( iID < 0 || iID >= DETENATOR_MAX )
#endif
		return NULL;

	const char *pszClassname = DetenatorIDToClassname( iID );
	if ( !pszClassname || !pszClassname[0] )
		return NULL;

	CBlackMesaBaseDetonator *pDetonator = static_cast< CBlackMesaBaseDetonator * >( CreateEntityByName( pszClassname ) );
	if ( pDetonator )
	{
		pDetonator->SetOwnerEntity( pOwner );
		pDetonator->m_nDetenatorID = iID;
		pDetonator->Precache();
		pDetonator->SelectModel();
		pDetonator->SetTargetPos( vecTarget );

		Vector vecDir = vecTarget - vecOrigin;
		if ( vecDir.IsValid() )
		{
			QAngle angAngles;
			VectorAngles( vecDir, angAngles );

			pDetonator->SetAbsOrigin( vecOrigin );
			pDetonator->SetAbsAngles( angAngles );
			DispatchSpawn( pDetonator );

			Vector vecForward;
			AngleVectors( angAngles, &vecForward );
			vecForward *= flSpeed;
			pDetonator->Init( vecForward, AngularImpulse( 0, 0, 0 ), pOwner );
			pDetonator->Activate();
			return pDetonator;
		}

		UTIL_RemoveImmediate( pDetonator );
	}

	return NULL;
#line 481
}

CBlackMesaBaseDetonator *CBlackMesaBaseDetonator::Create( BMDetenatorID iID, const Vector &vecTarget, float flSpeed, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher )
{
#ifdef BMS_WIN32_SERVER
	if ( static_cast< unsigned int >( iID ) > DETENATOR_MAX - 1 )
#else
	if ( iID < 0 || iID >= DETENATOR_MAX )
#endif
		return NULL;

	const char *pszClassname = DetenatorIDToClassname( iID );
	if ( !pszClassname || !pszClassname[0] )
		return NULL;

	CBlackMesaBaseDetonator *pDetonator = static_cast< CBlackMesaBaseDetonator * >( CreateEntityByName( pszClassname ) );
	if ( pDetonator )
	{
		if ( !pLauncher )
			pLauncher = pOwner;

		pDetonator->SetOwnerEntity( pOwner );
		pDetonator->m_nDetenatorID = iID;
		pDetonator->Precache();
		pDetonator->SelectModel();
		pDetonator->SetTargetPos( vecTarget );

		Vector vecOrigin;
		QAngle angAngles;
		if ( GenerateWeaponTracedBoneMergePositionDentenatorVersion( pDetonator, vecOrigin, angAngles, pLauncher ) )
		{
			Vector vecDir = vecTarget - vecOrigin;
			if ( vecDir.IsValid() )
			{
				VectorAngles( vecDir, angAngles );

				pDetonator->SetAbsOrigin( vecOrigin );
				pDetonator->SetAbsAngles( angAngles );
				DispatchSpawn( pDetonator );

				Vector vecForward;
				AngleVectors( angAngles, &vecForward );
				vecForward *= flSpeed;
				pDetonator->Init( vecForward, AngularImpulse( 0, 0, 0 ), pOwner );
				pDetonator->Activate();
				return pDetonator;
			}
		}

		UTIL_RemoveImmediate( pDetonator );
	}

	return NULL;
#line 529
}

CBlackMesaBaseDetonator *CBlackMesaBaseDetonator::Create( BMDetenatorID iID, float flSpeed, const Vector &vecAngVelocity, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher )
{
	if ( iID < 0 || iID >= DETENATOR_MAX )
		return NULL;

	const char *pszClassname = DetenatorIDToClassname( iID );
	if ( !pszClassname || !pszClassname[0] )
		return NULL;

	CBlackMesaBaseDetonator *pDetonator = static_cast< CBlackMesaBaseDetonator * >( CreateEntityByName( pszClassname ) );
	if ( pDetonator )
	{
		if ( !pLauncher )
			pLauncher = pOwner;

		pDetonator->SetOwnerEntity( pOwner );
		pDetonator->m_nDetenatorID = iID;
		pDetonator->Precache();
		pDetonator->SelectModel();

		Vector vecOrigin;
		QAngle angAngles;
		Vector vecForward;
		if ( GenerateWeaponTracedBoneMergePositionDentenatorVersion( pDetonator, vecOrigin, angAngles, pLauncher ) )
		{
			pDetonator->SetAbsOrigin( vecOrigin );
			pDetonator->SetAbsAngles( angAngles );
			DispatchSpawn( pDetonator );

			AngleVectors( angAngles, &vecForward );
			vecForward *= flSpeed;
			pDetonator->Init( vecForward, vecAngVelocity, pOwner );
			pDetonator->Activate();
		}
		else
		{
			UTIL_RemoveImmediate( pDetonator );
			pDetonator = NULL;
		}
	}

	return pDetonator;
#line 569
}

CBlackMesaBaseDetonator *CBlackMesaBaseDetonator::Create( BMDetenatorID iID, const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher, DETONATOR_THROW_ORIGIN_T eOrigin )
{
	if ( iID < 0 || iID >= DETENATOR_MAX )
		return NULL;

	const char *pszClassname = DetenatorIDToClassname( iID );
	if ( !pszClassname || !pszClassname[0] )
		return NULL;

	CBlackMesaBaseDetonator *pDetonator = static_cast< CBlackMesaBaseDetonator * >( CreateEntityByName( pszClassname ) );
	if ( pDetonator )
	{
		if ( !pLauncher )
			pLauncher = pOwner;

		pDetonator->SetOwnerEntity( pOwner );
		pDetonator->m_nDetenatorID = iID;
		pDetonator->Precache();
		pDetonator->SelectModel();

		Vector vecOrigin;
		QAngle angAngles;
		if ( GenerateWeaponTracedBoneMergePositionDentenatorVersion( pDetonator, vecOrigin, angAngles, pLauncher ) )
		{
			if ( eOrigin == DETONATOR_THROW_ORIGIN_DEFAULT )
			{
				pDetonator->SetAbsOrigin( pOwner->EyePosition() );
			}
			else if ( eOrigin == DETONATOR_THROW_ORIGIN_EYES )
			{
				pDetonator->SetAbsOrigin( ( vecOrigin + pOwner->EyePosition() ) * 0.5f );
			}
			else
			{
				pDetonator->SetAbsOrigin( vecOrigin );
			}

			pDetonator->SetAbsAngles( angAngles );
			DispatchSpawn( pDetonator );
			pDetonator->Init( vecVelocity, vecAngVelocity, pOwner );
			pDetonator->Activate();
		}
		else
		{
			UTIL_RemoveImmediate( pDetonator );
			pDetonator = NULL;
		}
	}

	return pDetonator;
#line 618
}

CBlackMesaBaseDetonator *CBlackMesaBaseDetonator::Create( BMDetenatorID iID, const Vector &vecOrigin, const QAngle &angAngles, const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pOwner )
{
	if ( iID < 0 || iID >= DETENATOR_MAX )
		return NULL;

	const char *pszClassname = DetenatorIDToClassname( iID );
	if ( !pszClassname || !pszClassname[0] )
		return NULL;

	CBlackMesaBaseDetonator *pDetonator = static_cast< CBlackMesaBaseDetonator * >( CreateEntityByName( pszClassname ) );
	if ( pDetonator )
	{
		pDetonator->SetOwnerEntity( pOwner );
		pDetonator->m_nDetenatorID = iID;
		pDetonator->SetAbsOrigin( vecOrigin );
		pDetonator->SetAbsAngles( angAngles );
		pDetonator->Precache();
		pDetonator->SelectModel();
		DispatchSpawn( pDetonator );
		pDetonator->Init( vecVelocity, vecAngVelocity, pOwner );
		pDetonator->Activate();
	}

	return pDetonator;
#line 642
}

void CBlackMesaBaseDetonator::SetDetonateTimer( float flTime )
{
	if ( flTime >= 0.0f )
	{
		m_flDetonateTimer = flTime + gpGlobals->curtime;
		return;
	}

	m_flDetonateTimer = -1.0f;
}

void CBlackMesaBaseDetonator::SetTargetPos( const Vector &vecTarget )
{
	m_vecTargetPos = vecTarget;
}

Vector CBlackMesaBaseDetonator::GetTargetPos( void )
{
	return m_vecTargetPos;
}

void CBlackMesaBaseDetonator::NotifyDeathNotifiersOfDeath( void )
{
	int nCount = m_DetenatorDeathNoticeList.Count();
	for ( int i = 0; i < nCount; i++ )
	{
		if ( m_DetenatorDeathNoticeList[i] )
		{
			iDetonatorDeathNotice *pNotice = dynamic_cast< iDetonatorDeathNotice * >( m_DetenatorDeathNoticeList[i].Get() );
			pNotice->DeathNotice( this );
		}
	}

	m_DetenatorDeathNoticeList.RemoveAll();
}

void CBlackMesaBaseDetonator::UpdateOnRemove( void )
{
	NotifyDeathNotifiersOfDeath();

	BaseClass::UpdateOnRemove();
}

CBlackMesaBaseDetonator::~CBlackMesaBaseDetonator()
{
	NotifyDeathNotifiersOfDeath();
}

void CBlackMesaBaseDetonator::RemoveNotifier( CBaseEntity *pNotifier )
{
	EHANDLE hNotifier = pNotifier;
	m_DetenatorDeathNoticeList.FindAndFastRemove( hNotifier );
}

CBlackMesaBaseDetonator::CBlackMesaBaseDetonator()
{
	m_bShouldAttempNearMiss = false;
	// Defaults for a class that sets nothing itself
	m_flDamage = 64.0f;
	m_flDamageRadius = 128.0f;
	m_nDamageType = 0;
	m_flShakeAmplitude = 10.0f;
	m_flShakeRadius = 300.0f;
	m_flAIWarnRadius = 1024.0f;
	m_flAIWarnTime = 3.0f;
	m_flDetonateTimer = -1.0f;
	m_nDetenatorID = -1;
	m_flTrackAcceleration = 400.0f;
	m_flTrackDrag = 0.8f;
	m_flTrackMaxSpeed = 2000.0f;
	m_flCreationTime = gpGlobals->curtime;
	m_flTrackLeadDistance = 0.0f;
	m_vecTargetPos.Invalidate();
	m_hThrower = NULL;
	m_hOriginalThrower = NULL;
}

void CBlackMesaBaseDetonator::AddNotifier( CBaseEntity *pNotifier )
{
	EHANDLE hNotifier = pNotifier;
	if ( !m_DetenatorDeathNoticeList.IsValidIndex( m_DetenatorDeathNoticeList.Find( hNotifier ) ) )
		m_DetenatorDeathNoticeList.AddToTail( pNotifier );
}

#else

// Whoosh for the local player, once: when the next 200 units pass within 128 units of the player and the 400
// units ahead are clear. Only mortar and tank shells switch it on (m_bShouldAttempNearMiss).
void C_BlackMesaBaseDetonator::CheckNearMiss( void )
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !pPlayer || !pPlayer->IsAlive() )
		return;

	if ( m_pAttachedTo || GetMoveType() == MOVETYPE_NONE )
	{
		m_bNearMissPlayed = true;
		return;
	}

	Vector vecPlayer = pPlayer->GetAbsOrigin();
	Vector vecStart = GetAbsOrigin();
	Vector vecForward;
	AngleVectors( GetAbsAngles(), &vecForward );
	Vector vecEnd = GetAbsOrigin() + vecForward * 200.0f;

	float flDistStart = vecStart.DistToSqr( vecPlayer );
	float flDistEnd = vecEnd.DistToSqr( vecPlayer );
	if ( flDistEnd > flDistStart )
	{
		m_bNearMissPlayed = true;
		return;
	}
	Vector vecClosest;
	float flDist;
	CalcClosestPointOnLineSegment( vecPlayer, vecStart, vecEnd, vecClosest, &flDist );
	flDist = vecPlayer.DistTo( vecClosest );
	if ( flDist > 128.0f )
		return;

	m_bNearMissPlayed = true;
	SetNextClientThink( CLIENT_THINK_NEVER );

	trace_t tr;
	UTIL_TraceLine( vecStart, vecStart + vecForward * 400.0f, CONTENTS_SOLID | CONTENTS_MONSTER | CONTENTS_HITBOX, this, COLLISION_GROUP_NONE, &tr );
	if ( tr.DidHit() )
		return;

	float flDuration = 0.0f;
	EmitSound_t params;
	params.m_flSoundTime = 0;
	params.m_pSoundName = "Projectiles.Nearmiss";
	params.m_pflSoundDuration = &flDuration;

	CSingleUserRecipientFilter filter( pPlayer );
	EmitSound( filter, pPlayer->entindex(), params );
}

void C_BlackMesaBaseDetonator::ClientThink( void )
{
	if ( m_bShouldAttempNearMiss && !m_bNearMissPlayed )
	{
		if ( gpGlobals->curtime > m_flNextNearMissCheck )
		{
			CheckNearMiss();
			m_flNextNearMissCheck = gpGlobals->curtime + 0.05f;
		}
	}
}

#endif // !CLIENT_DLL
#line 726
int CBlackMesaBaseDetonator::ObjectCaps( void )
{
	int caps = BaseClass::ObjectCaps();
	if ( CanBePickedUp() )
	{
		caps |= FCAP_IMPULSE_USE | FCAP_USE_IN_RADIUS;
	}
	return caps;
}

#ifndef CLIENT_DLL
#line 736
void CBlackMesaBaseDetonator::Precache( void )
{
	if ( m_nDetenatorID == -1 )
	{
		m_nDetenatorID = ClassnameToDetenatorID( GetClassname() );
	}

	BaseClass::Precache();
}

void CBlackMesaBaseDetonator::Spawn( void )
{
	Precache();
	SelectModel();

	BaseClass::Spawn();

	AddSolidFlags( FSOLID_TRIGGER );
	AddFlag( FL_GRENADE );
	m_takedamage = DAMAGE_NO;
}

void CBlackMesaBaseDetonator::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_flTrackInitialSpeed == 0.0f && m_pfnThink == static_cast< BASEPTR >( &CBlackMesaBaseDetonator::DetonateTrackThink ) )
	{
		float flSpeed = GetAbsVelocity().Length();
		float flElapsed = MAX( 0.0f, gpGlobals->curtime - m_flCreationTime );
		flSpeed -= flElapsed * m_flTrackAcceleration;
		m_flTrackInitialSpeed = MAX( 0.0f, flSpeed );
	}
}

#else

void C_BlackMesaBaseDetonator::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

#endif // !CLIENT_DLL
#line 771
bool CBlackMesaBaseDetonator::CanBePickedUp( void ) const
{
	return false;
}

bool CBlackMesaBaseDetonator::IsDetonator( void ) const
{
	return true;
}

#ifndef CLIENT_DLL
#line 781
void CBlackMesaBaseDetonator::InvalidateTargetPos( void )
{
	m_vecTargetPos.Invalidate();
}

void CBlackMesaBaseDetonator::SetDamage( float flDamage )
{
	m_flDamage = flDamage;
}

CBlackMesaBaseDetonator *ToBlackMesaBaseDetonator( CBaseEntity *pEntity )
{
	if ( !pEntity || !pEntity->IsDetonator() )
		return NULL;
	return static_cast< CBlackMesaBaseDetonator * >( pEntity );
}

float CBlackMesaBaseDetonator::GetDamage( void )
{
	return m_flDamage;
}

int CBlackMesaBaseDetonator::GetDamageType( void ) const
{
	return m_nDamageType;
}

#endif // !CLIENT_DLL

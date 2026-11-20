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
#endif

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
	int nModelIndex = ( contents & MASK_WATER ) ? g_sModelIndexWExplosion : g_sModelIndexFireball;

	Vector vecExplosionPos = vecOrigin + vecNormal * 16.0f;

	CDisablePredictionFiltering disabler;
	CPASFilter filter( vecExplosionPos );
	te->Explosion( filter, -1.0, // don't apply cl_interp delay
		&vecExplosionPos,
		nModelIndex,
		m_flDamageRadius * .03,
		25,
		TE_EXPLFLAG_NONE,
		m_flDamageRadius,
		m_flDamage,
		&vecNormal );
}

void CBlackMesaBaseDetonator::Event_Killed( const CTakeDamageInfo &info )
{
	m_takedamage = DAMAGE_NO;
	m_iHealth = 0;

	Detonate();
}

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
		UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin() + vecDir * m_flTrackLeadDistance * 4.0f, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), MASK_SOLID | MASK_WATER, this, COLLISION_GROUP_PROJECTILE, &tr );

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
			SetAbsVelocity( vecVelocity - ( gpGlobals->frametime * 4.0f ) * vecVelocity );
		}
	}

	if ( ShouldMakeDangerSound() )
	{
		int nSoundFlags = GetDangerSoundFlags();
		CSoundEnt::InsertSound( nSoundFlags | 0x40000000, GetAbsOrigin() + GetAbsVelocity() * 0.5, GetAbsVelocity().Length(), 0.0625f, this );
	}

	SetNextThink( gpGlobals->curtime + 0.0625f );
}

void CBlackMesaBaseDetonator::CalculateTrackVelocity( const Vector &vecDir, Vector &vecVelocity )
{
	float flTickScale = IsSimulatingOnAlternateTicks() ? 2.0f : 1.0f;

	Vector vecCurDir;
	VectorCopy( GetAbsVelocity(), vecCurDir );
	VectorNormalize( vecCurDir );
#line 245

	float flMaxSpeed = ( GetWaterLevel() == 3 ) ? 320.0f : m_flTrackMaxSpeed;

	float flSpeed = MAX( gpGlobals->curtime - m_flCreationTime, 0.0f ) * m_flTrackAcceleration * flTickScale + m_flTrackInitialSpeed;
	flSpeed = MAX( flSpeed, 0.0f );
	flSpeed = MIN( flSpeed, flMaxSpeed );

	Vector vecTargetDir = vecDir;
	bool bValid = vecDir.IsValid();
	if ( vecDir == Vector( FLT_MAX, FLT_MAX, FLT_MAX ) || !bValid )
	{
		vecTargetDir = vecCurDir;
	}

	Vector vecDelta = vecTargetDir - vecCurDir;
	if ( vecTargetDir.IsZero( 0.01f ) )
	{
		vecDelta.Init();
	}
	else
	{
		vecDelta *= m_flTrackDrag;
	}

	Vector vecNewDir = vecCurDir + vecDelta;
	VectorNormalize( vecNewDir );

	vecVelocity = vecNewDir * flSpeed;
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

	if ( m_flShakeAmplitude )
	{
		UTIL_ScreenShake( GetAbsOrigin(), m_flShakeAmplitude, 150.0, 1.0, m_flShakeRadius, SHAKE_START );
	}
}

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
		Vector vecInitialTarget = GetTargetPos();
		bool bValid = vecInitialTarget.IsValid();
		if ( vecInitialTarget != Vector( FLT_MAX, FLT_MAX, FLT_MAX ) && bValid && UseInitialTarget() )
		{
			vecTarget = vecInitialTarget;
			InvalidateTargetPos();
		}
		else
		{
			const Vector &vecVelocity = GetAbsVelocity();
			bValid = vecVelocity.IsValid();
			if ( vecVelocity == Vector( FLT_MAX, FLT_MAX, FLT_MAX ) || !bValid )
			{
				Vector vecForward;
				AngleVectors( GetAbsAngles(), &vecForward );
				vecTarget = GetAbsOrigin() + vecForward * 128.0f;
			}
			else
			{
				vecTarget = GetAbsOrigin() + GetAbsVelocity() * 2.0f;
			}
		}
	}
}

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
		g_pGameRules->RadiusDamage( info, GetAbsOrigin(), m_flDamageRadius, CLASS_NONE, NULL );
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

BEGIN_DATADESC( C_BlackMesaBaseDetonator )
END_DATADESC()

IMPLEMENT_CLIENTCLASS( C_BlackMesaBaseDetonator, DT_BlackMesaBaseDetonator, CBlackMesaBaseDetonator )

BEGIN_RECV_TABLE( C_BlackMesaBaseDetonator, DT_BlackMesaBaseDetonator )
	RecvPropEHandle( RECVINFO( m_hThrower ) ),
	RecvPropEHandle( RECVINFO( m_hOriginalThrower ) ),
	RecvPropBool( RECVINFO( m_bShouldAttempNearMiss ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA( C_BlackMesaBaseDetonator )
END_PREDICTION_DATA()

C_BlackMesaBaseDetonator::C_BlackMesaBaseDetonator()
{
	m_bShouldAttempNearMiss = false;
	m_flNextNearMissCheck = 0.0f;
	m_bNearMissPlayed = false;
}

C_BlackMesaBaseDetonator::~C_BlackMesaBaseDetonator()
{
}

#endif // !CLIENT_DLL
#line 399
CBaseCombatCharacter *CBlackMesaBaseDetonator::GetThrower( void ) const
{
	CBaseEntity *pThrower = m_hThrower.Get();
	if ( !pThrower )
		return NULL;

	return pThrower->MyCombatCharacterPointer();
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

	m_flTrackInitialSpeed = vecVelocity.Length();

	SetThrower( pThrower );
	ChangeTeam( pThrower ? pThrower->GetTeamNumber() : TEAM_UNASSIGNED );

	SetThink( &CBlackMesaBaseDetonator::DetonateThink );
	SetNextThink( gpGlobals->curtime );
}

CBlackMesaBaseDetonator *CBlackMesaBaseDetonator::Create( BMDetenatorID iID, const Vector &vecTarget, const Vector &vecOrigin, float flSpeed, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher )
{
	if ( iID >= 0 && iID < DETENATOR_MAX )
	{
		const char *pszClassname = DetenatorIDToClassname( iID );
		if ( pszClassname && pszClassname[0] )
		{
			CBlackMesaBaseDetonator *pDetonator = static_cast< CBlackMesaBaseDetonator * >( CreateEntityByName( pszClassname ) );
			if ( pDetonator )
			{
				pDetonator->SetOwnerEntity( pOwner );
				pDetonator->m_nDetenatorID = iID;
				pDetonator->Precache();
				pDetonator->SelectModel();
				pDetonator->SetTargetPos( vecTarget );

				Vector vecDir = vecTarget - vecOrigin;
				bool bValid = vecDir.IsValid();
				if ( vecDir != Vector( FLT_MAX, FLT_MAX, FLT_MAX ) && bValid )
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
		}
	}

	return NULL;
#line 481
}

CBlackMesaBaseDetonator *CBlackMesaBaseDetonator::Create( BMDetenatorID iID, const Vector &vecTarget, float flSpeed, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher )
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
		pDetonator->SetTargetPos( vecTarget );

		Vector vecOrigin;
		QAngle angAngles;
		if ( !GenerateWeaponTracedBoneMergePositionDentenatorVersion( pDetonator, vecOrigin, angAngles, pLauncher ) )
		{
			UTIL_RemoveImmediate( pDetonator );
			return NULL;
		}

		Vector vecDir = vecTarget - vecOrigin;
		bool bValid = vecDir.IsValid();
		if ( vecDir != Vector( FLT_MAX, FLT_MAX, FLT_MAX ) && bValid )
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

void C_BlackMesaBaseDetonator::CheckNearMiss( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer || !pPlayer->IsAlive() )
		return;

	if ( !m_pAttachedTo && GetMoveType() != MOVETYPE_NONE )
	{
		Vector vecPlayer = pPlayer->GetAbsOrigin();
		Vector vecStart = GetAbsOrigin();
		Vector vecForward;
		AngleVectors( GetAbsAngles(), &vecForward );
		Vector vecEnd = GetAbsOrigin() + vecForward * 200.0f;

		if ( vecStart.DistToSqr( vecPlayer ) >= vecEnd.DistToSqr( vecPlayer ) )
		{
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
			if ( tr.fraction < 1.0f || tr.allsolid || tr.startsolid )
				return;

			float flDuration = 0.0f;
			EmitSound_t params;
			params.m_pSoundName = "Projectiles.Nearmiss";
			params.m_pflSoundDuration = &flDuration;

			CSingleUserRecipientFilter filter( pPlayer );
			EmitSound( filter, pPlayer->entindex(), params );
			return;
		}
	}

	m_bNearMissPlayed = true;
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
		float flElapsed = MAX( gpGlobals->curtime - m_flCreationTime, 0.0f );
		flSpeed -= flElapsed * m_flTrackAcceleration;
		m_flTrackInitialSpeed = MAX( flSpeed, 0.0f );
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

float CBlackMesaBaseDetonator::GetDamage( void )
{
	return m_flDamage;
}

int CBlackMesaBaseDetonator::GetDamageType( void ) const
{
	return m_nDamageType;
}

#endif // !CLIENT_DLL

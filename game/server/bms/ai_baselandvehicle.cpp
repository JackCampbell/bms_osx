//========= Copyright Crowbar Collective, All rights reserved. ============//

#include "cbase.h"
#include "ai_baselandvehicle.h"
#include "IEffects.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"




Class_T CAI_BaseLandVehicle::Classify()
{
	return CLASS_MACHINE;
}

void CAI_BaseLandVehicle::UpdateEfficiency( bool bInPVS )
{
	SetEfficiency( ( GetSleepState() != AISS_AWAKE ) ? AIE_DORMANT : AIE_NORMAL );
	SetMoveEfficiency( AIME_NORMAL );
}

bool CAI_BaseLandVehicle::ShouldGib( const CTakeDamageInfo &info )
{
	if ( IsEFlagSet( EFL_IS_BEING_LIFTED_BY_BARNACLE ) || ( GetFlags() & FL_TRANSRAGDOLL ) || m_nRenderFX == kRenderFxRagdoll || IsEFlagSet( EFL_KILLME ) )
		return false;

	return true;
}

bool CAI_BaseLandVehicle::CurrentWeaponLOSCondition( const Vector &targetPos, bool bSetConditions )
{
	return WeaponLOSCondition( Weapon_ShootPosition() - GetViewOffset(), targetPos, bSetConditions );
}

bool CAI_BaseLandVehicle::PassesDamageFilter( CTakeDamageInfo const& a0 )
{
	return BaseClass::PassesDamageFilter( a0 );
}

// It never chases or takes cover: those schedules become "face the enemy". It only drives on paths.
int CAI_BaseLandVehicle::TranslateSchedule( int scheduleType )
{
	switch ( scheduleType )
	{
	case SCHED_CHASE_ENEMY:
	case SCHED_BACK_AWAY_FROM_ENEMY:
	case SCHED_TAKE_COVER_FROM_ENEMY:
	case SCHED_RUN_FROM_ENEMY:
	case SCHED_MOVE_TO_WEAPON_RANGE:
	case SCHED_ESTABLISH_LINE_OF_FIRE:
		return SCHED_COMBAT_FACE;

	case SCHED_IDLE_WALK:
		return SCHED_LAND_VEHICLE_IDLE_WALK;
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

void CAI_BaseLandVehicle::PopulatePoseParameters()
{
	BaseClass::PopulatePoseParameters();

	GetPoseParameterRange( m_poseAim_Pitch, m_flUnknownE50, m_flUnknownE54 );
	GetPoseParameterRange( m_poseAim_Yaw, m_flUnknownE58, m_flUnknownE5C );
}

// "Kill" does not remove the vehicle, it blows it up. npc_abrams has three health bars and needs it three times.
void CAI_BaseLandVehicle::InputKill( inputdata_t &inputdata )
{
	TakeDamage( CTakeDamageInfo( this, this, Vector( 0, 0, 100 ), GetAbsOrigin(), GetHealth(), DMG_BLAST ) );
}

Vector CAI_BaseLandVehicle::Weapon_ShootPosition()
{
	Vector vecMuzzle;
	GetAttachment( "muzzle", vecMuzzle );
	return vecMuzzle;
}

// Within what the turret can reach without turning the hull.
bool CAI_BaseLandVehicle::FInAimCone( const Vector &vecSpot )
{
	QAngle angles;
	VectorAngles( vecSpot - EyePosition(), angles );
	angles = TransformAnglesToLocalSpace( angles, EntityToWorldTransform() );

	if ( angles.x < m_flUnknownE50 || angles.x > m_flUnknownE54 || angles.y < m_flUnknownE58 || angles.y > m_flUnknownE5C )
		return false;

	return BaseClass::FInViewCone( vecSpot );
}

void CAI_BaseLandVehicle::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_FACE_ENEMY:
		break;

	case TASK_RANGE_ATTACK1:
		AddGesture( ACT_GESTURE_RANGE_ATTACK1 );
		TaskComplete();
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

// Input "ForcePathCorner": drive to this path_corner and on from there.
void CAI_BaseLandVehicle::InputForcePathNode( inputdata_t &inputdata )
{
	string_t iszTarget = MAKE_STRING( inputdata.value.String() );
	if ( iszTarget == NULL_STRING || STRING( iszTarget )[0] == 0 )
		return;

	m_target = iszTarget;
	SetGoalEnt( gEntList.FindEntityByName( NULL, m_target ) );
	StartTargetHandling( GetGoalEnt() );
}

void CAI_BaseLandVehicle::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_FACE_ENEMY:
		if ( GetEnemy() && GetEnemy()->IsAlive() )
		{
			if ( FInAimCone( GetEnemyLKP() ) )
				GetMotor()->SetIdealYawAndUpdate( GetMotor()->GetIdealYaw(), AI_KEEP_YAW_SPEED );
			else
				GetMotor()->SetIdealYawToTargetAndUpdate( GetEnemyLKP(), AI_KEEP_YAW_SPEED );

			if ( FacingIdeal() )
				TaskComplete();
			return;
		}
		TaskFail( "No Enemy" );
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

void CAI_BaseLandVehicle::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	CTakeDamageInfo newInfo = info;

	if ( ( newInfo.GetDamageType() & DMG_BULLET ) || ( newInfo.GetDamageType() & DMG_CLUB ) || ( newInfo.GetDamageType() & DMG_BUCKSHOT ) )
	{
		g_pEffects->Ricochet( ptr->endpos, ptr->plane.normal );

		Vector vecReflect;
		VectorMA( vecDir, -2.0f * DotProduct( vecDir, ptr->plane.normal ), ptr->plane.normal, vecReflect );
		vecReflect += RandomVector( -0.2f, 0.2f );

		trace_t tr;
		UTIL_TraceLine( ptr->endpos, ptr->endpos + vecReflect * 8192.0f, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
		UTIL_Tracer( tr.startpos, tr.endpos, 0, TRACER_DONT_USE_ATTACHMENT, 3000.0f, true );
	}

	// Only explosions and energy beams hurt it.
	if ( newInfo.GetDamageType() & ( DMG_BLAST | DMG_ENERGYBEAM ) )
		newInfo.AddDamageType( DMG_ALWAYSGIB );
	else
		newInfo.SetDamage( 0.01f );

	BaseClass::TraceAttack( newInfo, vecDir, ptr, pAccumulator );
}

// Turns the turret towards m_angAimLocal at GetGunSpeed degrees per second.
void CAI_BaseLandVehicle::AimGun( float flInterval )
{
	if ( !m_angAimLocal.IsValid() )
		return;

	float flCurPitch = GetPoseParameter( m_poseAim_Pitch );
	float flCurYaw = GetPoseParameter( m_poseAim_Yaw );
	float flSpeed = GetGunSpeed() * flInterval;

	m_angAimDelta.x = AngleDistance( clamp( m_angAimLocal.x, m_flUnknownE50, m_flUnknownE54 ), flCurPitch );
	m_angAimDelta.y = AngleDistance( clamp( m_angAimLocal.y, m_flUnknownE58, m_flUnknownE5C ), flCurYaw );
	m_angAimDelta.z = 0;

	SetPoseParameter( m_poseAim_Pitch, AngleNormalize( flCurPitch + clamp( m_angAimDelta.x, -flSpeed, flSpeed ) ) );
	SetPoseParameter( m_poseAim_Yaw, AngleNormalize( flCurYaw + clamp( m_angAimDelta.y, -flSpeed, flSpeed ) ) );

	OnUpdateTurret( clamp( m_angAimDelta.LengthSqr(), 0.0f, 1.0f ) );

	if ( gpGlobals->curtime > m_flUnknownE60 )
	{
		m_flUnknownE60 = 0;
		ClearTargetPosition();
	}
}

void CAI_BaseLandVehicle::Spawn()
{
	SetSolid( SOLID_VPHYSICS );
	AddSolidFlags( FSOLID_NOT_STANDABLE | FSOLID_FORCE_WORLD_ALIGNED );
	SetMoveType( MOVETYPE_STEP );
	SetHullType( HULL_TINY );
	SetHullSizeNormal();
	SetDefaultEyeOffset();
	SetBloodColor( DONT_BLEED );
	m_flFieldOfView = -1.0f;							// sees all around
	AddSpawnFlags( SF_NPC_LONG_RANGE );
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_SKIP_NAV_GROUND_CHECK | bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_SQUAD | bits_CAP_AIM_GUN );
	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );
	SetBoneCacheFlags( BCF_NO_ANIMATION_SKIP );
	NPCInit();
	Remember( bits_MEMORY_MOVED_FROM_SPAWN );
	m_flNextAttack = 0;
}

void CAI_BaseLandVehicle::SetTargetPosition( const Vector &vecTarget )
{
	Vector los = vecTarget - EyePosition();

	QAngle angles;
	VectorAngles( los, angles );
	m_angAimLocal = TransformAnglesToLocalSpace( angles, EntityToWorldTransform() );

	// Forgotten after this if nobody sets it again.
	m_flUnknownE60 = gpGlobals->curtime + RandomFloat( 1.0f, 2.5f );
}

void CAI_BaseLandVehicle::ClearTargetPosition()
{
	m_angAimLocal.Invalidate();
}

void CAI_BaseLandVehicle::OnUpdateTurret( float a0 )
{
	;
}

AI_BEGIN_CUSTOM_NPC( npc_cai_baselandvehicle, CAI_BaseLandVehicle )

	DEFINE_SCHEDULE
	(
		SCHED_LAND_VEHICLE_IDLE_WALK,

		"	Tasks"
		"		TASK_FACE_PATH			0"
		"		TASK_WALK_PATH			9999"
		"		TASK_WAIT_FOR_MOVEMENT	0"
		"		TASK_WAIT_PVS			0"
		"	Interrupts "
	)

AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CAI_BaseLandVehicle )	// base CAI_BaseNPC
	DEFINE_FIELD( m_angAimDelta, FIELD_VECTOR ),	// +0xe38
	DEFINE_FIELD( m_angAimLocal, FIELD_VECTOR ),	// +0xe44
	DEFINE_INPUTFUNC( FIELD_STRING, "ForcePathCorner", InputForcePathNode ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Kill", InputKill ),
END_DATADESC()


CAI_BaseLandVehicle::CAI_BaseLandVehicle()
{
	m_angAimDelta.Invalidate();
	m_angAimLocal.Invalidate();
	m_flUnknownE50 = m_flUnknownE54 = 0;
	m_flUnknownE58 = m_flUnknownE5C = 0;
	m_flUnknownE60 = 0;
	m_bForceServerGibs = true;
}

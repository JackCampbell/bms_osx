//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "props.h"
#include "ai_behavior.h"
#include "ai_baseflyer.h"
#include "ai_squadslot.h"
#include "ai_behavior_assault.h"
#include "ai_utils.h"
#include "dopplereffecthelper.h"
#include "saverestore_utlvector.h"
#include "physics_saverestore.h"
#include "particle_parse.h"
#include "movevars_shared.h"
#include "npc_xort.h"
#include "bms_basedetenator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_controller_health( "sk_controller_health", "0", 0 );
ConVar sk_controller_enemy_avoidance_distance( "sk_controller_enemy_avoidance_distance", "512", 0 );
ConVar sk_controller_max_linear_speed( "sk_controller_max_linear_speed", "0", 0 );
ConVar sk_controller_max_linear_accel_f( "sk_controller_max_linear_accel_f", "0", 0 );
ConVar sk_controller_max_linear_accel_r( "sk_controller_max_linear_accel_r", "0", 0 );
ConVar sk_controller_max_linear_accel_u( "sk_controller_max_linear_accel_u", "0", 0 );
ConVar sk_controller_throw_next_attack( "sk_controller_throw_next_attack", "0", 0 );
ConVar sk_controller_lift_duration( "sk_controller_lift_duration", "0", 0 );
ConVar sk_controller_min_small_eballs( "sk_controller_min_small_eballs", "0", 0 );
ConVar sk_controller_max_small_eballs( "sk_controller_max_small_eballs", "0", 0 );
ConVar sk_controller_max_large_eballs( "sk_controller_max_large_eballs", "0", 0 );
ConVar sk_controller_random_object_lift_chance( "sk_controller_random_object_lift_chance", "0.25", 0 );
ConVar sk_controller_take_ownership_over_slaves_chance( "sk_controller_take_ownership_over_slaves_chance", "0.25", 0 );
ConVar sk_controller_maximum_controlled_slaves_count( "sk_controller_maximum_controlled_slaves_count", "4", 0 );
ConVar sk_controller_wait_for_movement_timeout( "sk_controller_wait_for_movement_timeout", "5.0", 0 );

extern ConVar sk_detenator_energy_max_speed;

#define CONTROLLER_RANDOM( flMin, flMax )	( ( flMin ) + ( ( flMax ) - ( flMin ) ) * rand() / (float)RAND_MAX )

static int ACT_CONTROLLER_ATTACK_HANDS;
static int ACT_CONTROLLER_ATTACK_HEAD;
static int ACT_CONTROLLER_ATTACK_LIFT;
static int ACT_CONTROLLER_ATTACK_THROW;
static int ACT_CONTROLLER_ATTACK_BOTH;
static int ACT_FLYZ;
extern const char *DetenatorIDToClassname( int iDetonatorID );
static int AE_CONTROLLER_GLOW_START;
static int AE_CONTROLLER_GLOW_STOP;
static int AE_CONTROLLER_LIFT_OBJ;
static int AE_CONTROLLER_THROW_OBJ;

enum
{
	SQUAD_SLOT_PHYS_ATTACK = LAST_SHARED_SQUADSLOT,	// 8
};

enum
{
	TASK_CONTROLLER_GET_PATH_AWAY_FROM_OBJ = LAST_SHARED_TASK + 1,	// 151
	TASK_CONTROLLER_OBJ_LIFT,	// 152
	TASK_CONTROLLER_OBJ_THROW,	// 153
	TASK_CONTROLLER_FIND_AND_SELECT_SLAVE,	// 154
	TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE,	// 155
};

enum
{
	SCHED_CONTROLLER_RANGE_ATTACK1 = LAST_SHARED_SCHEDULE + 3,	// 91
	SCHED_CONTROLLER_PHYS_OBJECT,	// 92
	SCHED_CONTROLLER_TAKE_CONTROL_OVER_SLAVES,	// 93
};

class CNPC_AlienController : public CAI_BehaviorHost<CAI_BaseFlyer>, public IMotionEvent
{
public:
	CNPC_AlienController();

	DECLARE_CLASS( CNPC_AlienController, CAI_BehaviorHost<CAI_BaseFlyer> );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual int OnTakeDamage( CTakeDamageInfo const& a0 );
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void UpdateOnRemove();
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual void PopulatePoseParameters();
	virtual void GatherConditions();
	virtual void OnScheduleChange();
	virtual int SelectSchedule();
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual void TaskFail( int a0 );
	virtual void TaskFail( char const* a0 );
	virtual void BuildScheduleTestBits();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 );
	virtual bool OverrideMove( float a0 );
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual void ValidateGoalPosition( Vector& a0 );
	virtual void ComputeIdealPosition( Vector& a0 );
	virtual void ComputeLinearVelocity( float const& a0 );
	virtual void UpdateAnimations();
	virtual void SetPoses( float const& a0 );
	virtual float GetMaxSpeed();
	virtual Vector GetLinearAccel();
	virtual Vector2D GetThetaPitchLimit();
	virtual Vector2D GetThetaRollLimit();
	virtual Vector GetMaxAngularAccel();
	virtual bool CreateBehaviors();
	virtual IMotionEvent::simresult_e Simulate( IPhysicsMotionController* a0, IPhysicsObject* a1, float a2, Vector& a3, Vector& a4 );
	void InputThrowObject( inputdata_t &inputdata );

	void AttackSound();
	void LiftSound();
	void ThrowSound();
	float GetChosenThrowObjectMass() const;
	float GetChosenThrowObjectLiftDuration() const;
	void PlanNewAttackAltitude();
	void DestoryMotionController();
	bool ShouldAvoidPosition( const Vector &vecPos );
	void UpdateMovementGesture( Activity activity, float flWeight );
	void UpdateMovementGestureWeights();
	bool ShouldIgnoreCurrentFailedTask();
	void OnCurrentTaskComplete();
	void OnCurrentTaskFailed();
	void TaskComplete();
	bool CanTakeOwnershipOverSelectedSlave();
	void TakeOwnershipOverSelectedSlave();
	void ShootEnergyBall( const char *pszAttachment, int iBall );
	void OnBallAttack( int iBall );

	DEFINE_CUSTOM_AI;

private:
	CAI_AssaultBehavior	m_AssaultBehavior;	// 0xe90
	float	m_flTaskTime;	// 0xec4 (unsaved; StartTask sets it, RunTask reads it)
	CAI_ShotRegulator	m_BallRegulator[2];	// 0xec8
	CDopplerEffectHelper	m_HoverSound;	// 0xf08
	IPhysicsMotionController	*m_pPhysicsController;	// 0xf1c
	EHANDLE	m_hChosenThrowObj;	// 0xf20
	short	m_poseMove[2];	// 0xf24
	short	m_poseHead[3];	// 0xf28
	char	m_pad_f2e[2];
	float	m_flFlightWeight[2];	// 0xf30
	bool	m_bShootLeftHand;	// 0xf38
	char	m_pad_f39[3];
	float	m_flFlightAltitude;	// 0xf3c
	CHandle< CNPC_Xort >	m_hSelectedSlave;	// 0xf40
	CUtlVector< CHandle< CNPC_Xort > >	m_controlledAlienSlavesList;	// 0xf44
	// sizeof 3928 (0xf58)
};

void CNPC_AlienController::Spawn()
{
	Precache();

	BaseClass::Spawn();

	SetModel( "models/xenians/controller.mdl" );
	SetSolid( SOLID_BBOX );
	SetHullType( HULL_WIDE_HUMAN );
	SetHullSizeNormal();
	SetDefaultEyeOffset();
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetBloodColor( BLOOD_COLOR_GREEN );
	m_iHealth = sk_controller_health.GetFloat();
	m_flFieldOfView = -0.7f;
	SetNextAttack( 0 );
	SetSpeed( 450 );
	CapabilitiesAdd( bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_FRIENDLY_DMG_IMMUNE | bits_CAP_SQUAD | bits_CAP_NO_HIT_SQUADMATES );

	m_HoverSound.AttachTo( this );
	m_HoverSound.TurnOn();

	m_flFlightWeight[0] = 0;
	m_flFlightWeight[1] = 0;

	m_BallRegulator[0].SetRestInterval( 2, 2 );
	m_BallRegulator[1].SetRestInterval( 2, 2 );
	m_bShootLeftHand = true;

	m_vSavePosition = GetAbsOrigin();
	CollisionProp()->SetSurroundingBoundsType( USE_ROTATION_EXPANDED_SEQUENCE_BOUNDS );

	NPCInit();
}

void CNPC_AlienController::Precache()
{
	UTIL_PrecacheOther( DetenatorIDToClassname( 8 ) );

	PrecacheParticleSystem( "controller_head_glow" );
	PrecacheParticleSystem( "controller_obj_lift" );
	PrecacheParticleSystem( "controller_hands_glow" );

	PrecacheScriptSound( "npc_sounds_alien_controller.Idle" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Alert" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Pain" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Die" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Attack" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Lift" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Throw" );

	PropBreakablePrecacheAll( MAKE_STRING( "models/xenians/controller.mdl" ) );

	m_HoverSound.Precache();

	BaseClass::Precache();
}

Class_T CNPC_AlienController::Classify()
{
	return CLASS_ALIEN_CONTROLLER;
}

int CNPC_AlienController::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( FClassnameIs( info.GetInflictor(), "grenade_energy" ) )
		return 0;

	return BaseClass::OnTakeDamage( info );
}

void CNPC_AlienController::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );

	for ( int i = 0; i < m_controlledAlienSlavesList.Count(); i++ )
	{
		CNPC_Xort *pSlave = m_controlledAlienSlavesList[i];
		if ( pSlave && pSlave->IsAlive() )
			pSlave->NotifyAboutAlienControllerOwnerRelease( this );
	}
}

void CNPC_AlienController::UpdateOnRemove()
{
	DestoryMotionController();
	StopParticleEffects( m_hChosenThrowObj );
	StopParticleEffects( this );

	BaseClass::UpdateOnRemove();
}

void CNPC_AlienController::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

void CNPC_AlienController::PopulatePoseParameters()
{
	m_poseMove[0] = LookupPoseParameter( "move_pitch" );
	m_poseMove[1] = LookupPoseParameter( "move_yaw" );
	m_poseHead[0] = LookupPoseParameter( "head_pitch" );
	m_poseHead[1] = LookupPoseParameter( "head_yaw" );
	m_poseHead[2] = LookupPoseParameter( "head_roll" );

	BaseClass::PopulatePoseParameters();
}

void CNPC_AlienController::GatherConditions()
{
	for ( int i = m_controlledAlienSlavesList.Count() - 1; i >= 0; i-- )
	{
		CNPC_Xort *pSlave = m_controlledAlienSlavesList[i];
		if ( !pSlave || !pSlave->IsAlive() )
			m_controlledAlienSlavesList.Remove( i );
	}

	BaseClass::GatherConditions();
}

void CNPC_AlienController::OnScheduleChange()
{
	if ( IsCurSchedule( SCHED_CONTROLLER_PHYS_OBJECT ) )
	{
		StopParticleEffects( m_hChosenThrowObj );
		VacateStrategySlot();
		DestoryMotionController();
	}

	BaseClass::OnScheduleChange();
}

int CNPC_AlienController::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

int CNPC_AlienController::TranslateSchedule( int scheduleType )
{
	if ( scheduleType == SCHED_RANGE_ATTACK1 )
		return SCHED_CONTROLLER_RANGE_ATTACK1;

	return BaseClass::TranslateSchedule( scheduleType );
}

void CNPC_AlienController::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_AlienController::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

void CNPC_AlienController::TaskFail( AI_TaskFailureCode_t code )
{
	OnCurrentTaskFailed();

	if ( ShouldIgnoreCurrentFailedTask() )
	{
		TaskComplete();
		return;
	}

	BaseClass::TaskFail( code );
}

void CNPC_AlienController::TaskFail( const char *pszGeneralFailText )
{
	OnCurrentTaskFailed();

	if ( ShouldIgnoreCurrentFailedTask() )
	{
		TaskComplete();
		return;
	}

	BaseClass::TaskFail( pszGeneralFailText );
}

void CNPC_AlienController::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();

	if ( IsPlayingGesture( (Activity) ACT_CONTROLLER_ATTACK_HANDS ) || IsPlayingGesture( (Activity) ACT_CONTROLLER_ATTACK_BOTH ) )
	{
		if ( m_BallRegulator[0].IsInRestInterval() )
			ClearCustomInterruptCondition( COND_CAN_RANGE_ATTACK1 );
	}
	else if ( IsPlayingGesture( (Activity) ACT_CONTROLLER_ATTACK_HEAD ) && m_BallRegulator[1].IsInRestInterval() )
	{
		ClearCustomInterruptCondition( COND_CAN_RANGE_ATTACK1 );
	}
}

void CNPC_AlienController::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sounds_alien_controller.Die" );
}

void CNPC_AlienController::AlertSound()
{
	EmitSound( "npc_sounds_alien_controller.Alert" );
}

void CNPC_AlienController::IdleSound()
{
	EmitSound( "npc_sounds_alien_controller.Idle" );
}

void CNPC_AlienController::PainSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sounds_alien_controller.Pain" );
}

void CNPC_AlienController::AttackSound()
{
	EmitSound( "npc_sounds_alien_controller.Attack" );
}

void CNPC_AlienController::LiftSound()
{
	EmitSound( "npc_sounds_alien_controller.Lift" );
}

void CNPC_AlienController::ThrowSound()
{
	EmitSound( "npc_sounds_alien_controller.Throw" );
}

bool CNPC_AlienController::MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 )
{
	return BaseClass::MovementCost( a0, a1, a2, a3, a4, a5 );
}

bool CNPC_AlienController::OverrideMove( float a0 )
{
	return BaseClass::OverrideMove( a0 );
}

int CNPC_AlienController::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( GetNextAttack() > gpGlobals->curtime )
		return COND_NONE;

	if ( IsPlayingGesture( (Activity) ACT_CONTROLLER_ATTACK_LIFT ) )
		return COND_NONE;

	if ( IsPlayingGesture( (Activity) ACT_CONTROLLER_ATTACK_THROW ) )
		return COND_NONE;

	return COND_CAN_RANGE_ATTACK1;
}
void CNPC_AlienController::ValidateGoalPosition( Vector& a0 )
{
	BaseClass::ValidateGoalPosition( a0 );
}

void CNPC_AlienController::ComputeIdealPosition( Vector& a0 )
{
	BaseClass::ComputeIdealPosition( a0 );
}

void CNPC_AlienController::ComputeLinearVelocity( float const& a0 )
{
	BaseClass::ComputeLinearVelocity( a0 );
}

bool CNPC_AlienController::ShouldAvoidPosition( const Vector &vecPos )
{
	if ( !GetCurrentTarget() )
		return false;

	Vector vecTarget = GetCurrentTarget()->GetAbsOrigin();
	Vector vecOrigin = GetAbsOrigin();
	Vector vecGoal = vecPos;

	float flDist = ( vecGoal - vecTarget ).Length2D();
	if ( flDist < sk_controller_enemy_avoidance_distance.GetFloat() )
	{
		DevMsg( 3, "Failed with distance: %f\n", flDist );
		return true;
	}

	return ( vecOrigin - vecTarget ).Length2D() < ( vecOrigin - vecGoal ).Length2D();
}

void CNPC_AlienController::UpdateMovementGesture( Activity activity, float flWeight )
{
	if ( !IsPlayingGesture( activity ) )
	{
		int iLayer = AddGesture( activity );
		if ( IsValidLayer( iLayer ) )
		{
			SetLayerWeight( iLayer, flWeight );
			SetLayerPriority( iLayer, 20 );
			SetLayerDuration( iLayer, FLT_MAX );
			SetLayerLooping( iLayer, true );
		}
	}
	else
	{
		SetLayerCycle( FindGestureLayer( activity ), 0 );
		SetLayerWeight( FindGestureLayer( activity ), flWeight );
	}
}
void CNPC_AlienController::UpdateMovementGestureWeights()
{
	if ( IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_BOTH ) || IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_HEAD ) || IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_HANDS ) ||
		( GetTask() && GetTask()->iTask == TASK_CONTROLLER_OBJ_LIFT ) )
	{
		m_flFlightWeight[0] = Lerp( 0.3f, m_flFlightWeight[0], 0.0f );
		m_flFlightWeight[1] = Lerp( 0.3f, m_flFlightWeight[1], 0.0f );
		return;
	}

	Vector vecVelocity = GetAbsVelocity();
	VectorNormalize( vecVelocity );

	Vector vecForward, vecRight, vecUp;
	GetVectors( &vecForward, &vecRight, &vecUp );

	float flForward = fabs( DotProduct( vecVelocity, vecForward ) ) - fabs( DotProduct( vecVelocity, vecRight ) );
	flForward = clamp( flForward, 0.0f, 1.0f );

	m_flFlightWeight[0] = Lerp( 0.3f, m_flFlightWeight[0], flForward );
	m_flFlightWeight[1] = Lerp( 0.3f, m_flFlightWeight[1], (float)fabs( DotProduct( vecVelocity, vecUp ) ) );
}

void CNPC_AlienController::UpdateAnimations()
{
	if ( GetActivity() == ACT_IDLE && GetNavigator() && GetNavigator()->IsGoalActive() && GetNavigator()->GetMovementActivity() != ACT_INVALID )
	{
		SetIdealActivity( GetNavigator()->GetMovementActivity() );
	}

	UpdateMovementGestureWeights();
	UpdateMovementGesture( ACT_RUN, m_flFlightWeight[0] );
	UpdateMovementGesture( (Activity)ACT_FLYZ, m_flFlightWeight[1] );
}

void CNPC_AlienController::SetPoses( const float &flInterval )
{
	Vector vecVelocity = GetAbsVelocity();
	VectorNormalize( vecVelocity );

	if ( m_poseMove[0] != -1 )
	{
		float flCurrent = GetPoseParameter( m_poseMove[0] );
		float flDiff = AngleNormalize( AngleDiff( UTIL_VecToPitch( -vecVelocity ), flCurrent - 180.0f ) );
		SetPoseParameter( m_poseMove[0], clamp( Approach( flCurrent + flDiff, flCurrent, 16.0f ), -180.0f, 180.0f ) );
	}

	if ( m_poseMove[1] != -1 )
	{
		float flCurrent = GetPoseParameter( m_poseMove[1] );
		float flDiff = AngleNormalize( AngleDiff( UTIL_VecToYaw( vecVelocity ), UTIL_VecToYaw( BodyDirection3D() ) + flCurrent ) );
		SetPoseParameter( m_poseMove[1], clamp( Approach( flCurrent + flDiff, flCurrent, 16.0f ), -180.0f, 180.0f ) );
	}
}

float CNPC_AlienController::GetMaxSpeed()
{
	return sk_controller_max_linear_speed.GetFloat();
}

Vector CNPC_AlienController::GetLinearAccel()
{
	return Vector( sk_controller_max_linear_accel_f.GetFloat(), sk_controller_max_linear_accel_r.GetFloat(), sk_controller_max_linear_accel_u.GetFloat() );
}

Vector2D CNPC_AlienController::GetThetaPitchLimit()
{
	return Vector2D( -5, 10 );
}

Vector2D CNPC_AlienController::GetThetaRollLimit()
{
	return Vector2D( -10, 10 );
}

Vector CNPC_AlienController::GetMaxAngularAccel()
{
	return Vector( 100, 300, 100 );
}

bool CNPC_AlienController::CreateBehaviors()
{
	AddBehavior( &m_AssaultBehavior );

	return BaseClass::CreateBehaviors();
}

IMotionEvent::simresult_e CNPC_AlienController::Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular )
{
	if ( !pObject )
		return SIM_NOTHING;

	linear.Init();
	linear.z = sv_gravity.GetFloat();

	angular += RandomAngularImpulse( -300, 300 );

	return SIM_GLOBAL_ACCELERATION;
}

void CNPC_AlienController::InputThrowObject( inputdata_t &inputdata )
{
	m_hChosenThrowObj = inputdata.value.Entity();
}

float CNPC_AlienController::GetChosenThrowObjectMass() const
{
	if ( !m_hChosenThrowObj )
		return 0.0f;

	IPhysicsObject *pPhysObj = m_hChosenThrowObj->VPhysicsGetObject();
	if ( !pPhysObj )
		return 0.0f;

	return pPhysObj->GetMass();
}
float CNPC_AlienController::GetChosenThrowObjectLiftDuration() const
{
	float flDuration = sk_controller_lift_duration.GetFloat();
	if ( flDuration <= 1.5f )
		flDuration = 1.5f;

	float flScale = 1.0f;
	float flMass = GetChosenThrowObjectMass();
	if ( flMass > 0.0f )
		flScale = flMass / 120.0f;

	float flResult = flDuration * flScale;
	if ( flResult <= 0.75f )
		flResult = 0.75f;

	return flResult;
}

void CNPC_AlienController::PlanNewAttackAltitude()
{
	m_flFlightAltitude = random->RandomFloat( 100, 400 );
}

bool CNPC_AlienController::CanTakeOwnershipOverSelectedSlave()
{
	if ( m_hSelectedSlave && m_hSelectedSlave->IsAlive() && m_hSelectedSlave->GetXortState() != CNPC_Xort::XORT_STATE_POSSESSED )
		return m_controlledAlienSlavesList.Count() < sk_controller_maximum_controlled_slaves_count.GetInt();

	return false;
}
void CNPC_AlienController::TakeOwnershipOverSelectedSlave()
{
	if ( CanTakeOwnershipOverSelectedSlave() )
	{
		m_hSelectedSlave->SetAlienControllerOwner( this );
		m_controlledAlienSlavesList.AddToTail( m_hSelectedSlave );
	}
}
void CNPC_AlienController::DestoryMotionController()
{
	if ( m_pPhysicsController )
	{
		m_pPhysicsController->ClearObjects();
		physenv->DestroyMotionController( m_pPhysicsController );
		m_pPhysicsController = NULL;
	}
}

void CNPC_AlienController::ShootEnergyBall( const char *pszAttachment, int iBall )
{
	Vector vecSrc;
	if ( !GetAttachment( pszAttachment, vecSrc ) )
		return;

	BMDetenatorID iDetenatorID;
	float flSpin;
	if ( iBall == 1 )
	{
		iDetenatorID = FClassnameIs( this, "npc_alien_controller" ) ? DETENATOR_ELECTRIC_BALL_LARGE : DETENATOR_THUNDERBALL;
		flSpin = 550.0f;
	}
	else
	{
		iDetenatorID = DETENATOR_ELECTRIC_BALL;
		flSpin = 720.0f;
	}

	Vector vecPredicted, vecEnemyPredicted;
	UTIL_PredictedPosition( this, 0.35f, &vecPredicted );
	UTIL_PredictedPosition( GetEnemy(), 0.35f, &vecEnemyPredicted );
	Vector vecOffset = vecEnemyPredicted - GetEnemy()->GetAbsOrigin();
	Vector vecTarget = GetEnemy()->BodyTarget( vecPredicted ) + vecOffset;

	Vector vecDir = vecTarget - vecSrc;
	VectorNormalize( vecDir );
	vecDir.x += CONTROLLER_RANDOM( -0.0625f, 0.0625f );
	vecDir.y += CONTROLLER_RANDOM( -0.0625f, 0.0625f );
	vecDir.z += CONTROLLER_RANDOM( -0.0625f, 0.0625f );

	QAngle angAngles;
	VectorAngles( vecDir, angAngles );

	Vector vecAngVelocity;
	vecAngVelocity.x = CONTROLLER_RANDOM( -flSpin, flSpin );
	vecAngVelocity.y = CONTROLLER_RANDOM( -flSpin, flSpin );
	vecAngVelocity.z = CONTROLLER_RANDOM( -flSpin, flSpin );

	float flSpeed = MAX( 50.0f, sk_detenator_energy_max_speed.GetFloat() / 16.0f );
	flSpeed /= ( iBall == 1 ) ? 2.0f : 1.0f;
	Vector vecVelocity = vecDir * flSpeed;

	CBlackMesaBaseDetonator *pDetonator = CBlackMesaBaseDetonator::Create( iDetenatorID, vecSrc, angAngles, vecVelocity, vecAngVelocity, this );
	if ( pDetonator )
	{
		variant_t value;
		value.SetEntity( GetEnemy() );
		pDetonator->AcceptInput( "SetTarget", this, this, value, 0 );
	}
}

void CNPC_AlienController::OnBallAttack( int iBall )
{
	SetLastAttackTime( gpGlobals->curtime );

	CAI_ShotRegulator &regulator = m_BallRegulator[iBall];
	regulator.OnFiredWeapon();

	if ( iBall != 1 )
	{
		ShootEnergyBall( m_bShootLeftHand ? "handLeft" : "handRight", iBall );
		m_bShootLeftHand = !m_bShootLeftHand;
	}
	else
	{
		ShootEnergyBall( "brain", 1 );
	}

	SetNextAttack( regulator.NextShotTime() );
}
bool CNPC_AlienController::ShouldIgnoreCurrentFailedTask()
{
	bool bIgnore = false;
	if ( IsCurSchedule( SCHED_CONTROLLER_TAKE_CONTROL_OVER_SLAVES ) )
	{
		int iTask = GetTask()->iTask;
		bIgnore = iTask != TASK_CONTROLLER_FIND_AND_SELECT_SLAVE && iTask != TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE;
	}
	return bIgnore;
}
void CNPC_AlienController::OnCurrentTaskComplete()
{
	if ( GetTask()->iTask == TASK_CONTROLLER_OBJ_LIFT )
	{
		CBaseEntity *pObj = m_hChosenThrowObj;
		if ( pObj )
			StopParticleEffects( pObj );
	}
}

void CNPC_AlienController::OnCurrentTaskFailed()
{
	if ( GetTask()->iTask == TASK_CONTROLLER_OBJ_LIFT )
	{
		CBaseEntity *pObj = m_hChosenThrowObj;
		if ( pObj )
			StopParticleEffects( pObj );
	}
}
void CNPC_AlienController::TaskComplete()
{
	OnCurrentTaskComplete();
	CAI_BaseNPC::TaskComplete();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliencontroller, CNPC_AlienController )

	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_HANDS )
	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_HEAD )
	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_LIFT )
	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_THROW )
	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_BOTH )
	DECLARE_ACTIVITY( ACT_FLYZ )

	DECLARE_ANIMEVENT( AE_CONTROLLER_GLOW_START )
	DECLARE_ANIMEVENT( AE_CONTROLLER_GLOW_STOP )
	DECLARE_ANIMEVENT( AE_CONTROLLER_LIFT_OBJ )
	DECLARE_ANIMEVENT( AE_CONTROLLER_THROW_OBJ )

	DECLARE_TASK( TASK_CONTROLLER_GET_PATH_AWAY_FROM_OBJ )
	DECLARE_TASK( TASK_CONTROLLER_OBJ_LIFT )
	DECLARE_TASK( TASK_CONTROLLER_OBJ_THROW )
	DECLARE_TASK( TASK_CONTROLLER_FIND_AND_SELECT_SLAVE )
	DECLARE_TASK( TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE )

	DECLARE_SQUADSLOT( SQUAD_SLOT_PHYS_ATTACK )

	DEFINE_SCHEDULE
	(
		SCHED_CONTROLLER_RANGE_ATTACK1,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_FLYER_CHASE_ENEMY_FAILED"
		"		TASK_RANGE_ATTACK1				0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_OCCLUDED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_CONTROLLER_PHYS_OBJECT,

		"	Tasks"
		"		TASK_CONTROLLER_GET_PATH_AWAY_FROM_OBJ		0"
		"		TASK_CONTROLLER_OBJ_LIFT					0"
		"		TASK_CONTROLLER_OBJ_THROW					0"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_CONTROLLER_TAKE_CONTROL_OVER_SLAVES,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE								SCHEDULE:SCHED_FLYER_CHASE_ENEMY"
		"		TASK_SET_TOLERANCE_DISTANCE							256"
		"		TASK_SET_GOAL										GOAL:ENEMY"
		"		TASK_GET_PATH_TO_GOAL								PATH:COVER"
		"		TASK_RUN_PATH_TIMED									0.5"
		"		TASK_CONTROLLER_FIND_AND_SELECT_SLAVE				0"
		"		TASK_FACE_TARGET									0"
		"		TASK_SET_TOLERANCE_DISTANCE							192"
		"		TASK_SET_GOAL										GOAL:TARGET"
		"		TASK_GET_PATH_TO_GOAL								PATH:TRAVEL"
		"		TASK_RUN_PATH_TIMED									0.75"
		"		TASK_FACE_TARGET									0"
		"		TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE	0"
		"		TASK_FACE_TARGET									0"
		"		TASK_SET_TOLERANCE_DISTANCE							128"
		"		TASK_SET_GOAL										GOAL:TARGET"
		"		TASK_GET_PATH_TO_GOAL								PATH:TRAVEL"
		"		TASK_RUN_PATH_TIMED									1.25"
		"	Interrupts"
	)

AI_END_CUSTOM_NPC()

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_AlienController )	// base CAI_BaseFlyer
	DEFINE_ARRAY( m_flFlightWeight, FIELD_FLOAT, 2 ),	// +0xf30
	DEFINE_ARRAY( m_poseMove, FIELD_SHORT, 2 ),	// +0xf24
	DEFINE_ARRAY( m_poseHead, FIELD_SHORT, 3 ),	// +0xf28
	DEFINE_EMBEDDED_ARRAY( m_BallRegulator, 2 ),	// +0xec8 td=CAI_ShotRegulator
	DEFINE_FIELD( m_bShootLeftHand, FIELD_BOOLEAN ),	// +0xf38
	DEFINE_FIELD( m_hChosenThrowObj, FIELD_EHANDLE ),	// +0xf20
	DEFINE_EMBEDDED( m_HoverSound ),	// +0xf08 td=CDopplerEffectHelper
	DEFINE_PHYSPTR( m_pPhysicsController ),	// +0xf1c
	DEFINE_FIELD( m_flFlightAltitude, FIELD_FLOAT ),	// +0xf3c
	DEFINE_INPUTFUNC( FIELD_EHANDLE, "ThrowObject", InputThrowObject ),
	DEFINE_FIELD( m_hSelectedSlave, FIELD_EHANDLE ),	// +0xf40
	DEFINE_UTLVECTOR( m_controlledAlienSlavesList, FIELD_EHANDLE ),	// +0xf44
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_controller, CNPC_AlienController );	// sizeof 3928


CNPC_AlienController::CNPC_AlienController() :
	m_HoverSound( "npc_sounds_alien_controller.HoverLoop", 1.0f, 100.0f, 8016.0f )
{
}

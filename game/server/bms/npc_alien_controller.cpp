//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "props.h"
#ifdef BMS_WIN32_SERVER
#include "soundent.h"
#endif
#include "ai_behavior.h"
#include "ai_baseflyer.h"
#include "ai_squadslot.h"
#include "ai_squad.h"
#include "ai_localnavigator.h"
#include "npcevent.h"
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

// npc_alien_controller: flying alien, 90 health (skill.cfg). Fires homing energy balls from its hands (6-8 small
// ones) and head (2 large ones), lifts and throws physics objects, and takes control of free npc_xort slaves.
// It keeps 100-400 units above its target. Defaults of "0" are replaced by skill.cfg.

ConVar sk_controller_health( "sk_controller_health", "0", 0 );
// Units it tries to stay away from its target, measured on the ground plan. Not in skill.cfg.
ConVar sk_controller_enemy_avoidance_distance( "sk_controller_enemy_avoidance_distance", "512", 0 );
ConVar sk_controller_max_linear_speed( "sk_controller_max_linear_speed", "0", 0 );
ConVar sk_controller_max_linear_accel_f( "sk_controller_max_linear_accel_f", "0", 0 );
ConVar sk_controller_max_linear_accel_r( "sk_controller_max_linear_accel_r", "0", 0 );
ConVar sk_controller_max_linear_accel_u( "sk_controller_max_linear_accel_u", "0", 0 );
ConVar sk_controller_throw_next_attack( "sk_controller_throw_next_attack", "0", 0 );	// Nothing reads this
ConVar sk_controller_lift_duration( "sk_controller_lift_duration", "0", 0 );	// 2.5 s shipped, for a 120 kg object
ConVar sk_controller_min_small_eballs( "sk_controller_min_small_eballs", "0", 0 );
ConVar sk_controller_max_small_eballs( "sk_controller_max_small_eballs", "0", 0 );
ConVar sk_controller_max_large_eballs( "sk_controller_max_large_eballs", "0", 0 );
// The rest are not in skill.cfg. Chances are 0 to 1, rolled at every schedule choice.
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
// Animation events. GLOW_START: hand or head glow, also the moment it takes over a slave. THROW_OBJ: releases
// the object. LIFT_OBJ does nothing, the lift starts with the task.
static int AE_CONTROLLER_GLOW_START;
static int AE_CONTROLLER_GLOW_STOP;
static int AE_CONTROLLER_LIFT_OBJ;
static int AE_CONTROLLER_THROW_OBJ;

enum
{
	// Unused. Throwing takes SQUAD_SLOT_SPECIAL_ATTACK, so one squad member throws at a time.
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
	virtual void TaskFail( AI_TaskFailureCode_t a0 );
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
#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void OnCurrentTaskComplete();
#ifdef _MSC_VER
	__declspec(noinline)
#endif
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
	// [0] small balls from the hands, [1] large balls from the head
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
	// Meant to make it immune to energy balls, but those are called projectile_electric_ball: never true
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

void CNPC_AlienController::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( nEvent == AE_CONTROLLER_GLOW_START )
	{
		if ( !stricmp( pEvent->options, "head" ) )
		{
			DispatchParticleEffect( "controller_head_glow", PATTACH_POINT_FOLLOW, this, "brain" );
		}
		else if ( !stricmp( pEvent->options, "hand" ) )
		{
			DispatchParticleEffect( "controller_hands_glow", PATTACH_POINT_FOLLOW, this, "handLeft" );
			DispatchParticleEffect( "controller_hands_glow", PATTACH_POINT_FOLLOW, this, "handRight" );
		}
		else
		{
			DispatchParticleEffect( "controller_head_glow", PATTACH_POINT_FOLLOW, this, "brain" );
			DispatchParticleEffect( "controller_hands_glow", PATTACH_POINT_FOLLOW, this, "handLeft" );
			DispatchParticleEffect( "controller_hands_glow", PATTACH_POINT_FOLLOW, this, "handRight" );
		}

		if ( GetTask()->iTask == TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE )
			TakeOwnershipOverSelectedSlave();
	}
	else if ( nEvent == AE_CONTROLLER_GLOW_STOP )
	{
		StopParticleEffects( this );
	}
	else if ( nEvent == AE_CONTROLLER_LIFT_OBJ )
	{
	}
	else if ( nEvent == AE_CONTROLLER_THROW_OBJ )
	{
		if ( !m_hChosenThrowObj.Get() )
			return;

		StopParticleEffects( m_hChosenThrowObj );

		CBaseEntity *pEnemy = GetEnemy();
		if ( !pEnemy )
			return;

		Vector vecVelocity = pEnemy->EyePosition() - m_hChosenThrowObj->CollisionProp()->WorldSpaceCenter();
		VectorNormalize( vecVelocity );
		// Thrown at 2500 units/s straight at the enemy's eyes, whatever its weight
		vecVelocity *= 2500.0f;

		ThrowSound();
		// This sets a time, not a delay: second 1 of the map is long past, so there is no pause after a throw
		SetNextAttack( 1.0f );

		CBreakableProp *pProp = dynamic_cast< CBreakableProp * >( m_hChosenThrowObj.Get() );
		if ( pProp )
		{
			pProp->OnPhysGunDrop( NULL, LAUNCHED_BY_CANNON );
			pProp->SetInteraction( PROPINTER_PHYSGUN_FIRST_BREAK );
		}

		IPhysicsObject *pPhysObj = m_hChosenThrowObj->VPhysicsGetObject();
		if ( pPhysObj )
		{
			pPhysObj->EnableDrag( false );
			pPhysObj->SetVelocity( &vecVelocity, NULL );
			pPhysObj->ApplyTorqueCenter( vecVelocity * pPhysObj->GetMass() );
		}
	}
	else if ( nEvent == AE_NPC_BODYDROP_LIGHT )
	{
		animevent_t event = *pEvent;
		event.Event( NPC_EVENT_BODYDROP_LIGHT );
		BaseClass::HandleAnimEvent( &event );
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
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
	if ( BehaviorSelectSchedule() )
		return BaseClass::SelectSchedule();

	// Pick an object to throw: 10 to 120 kg, within 512 units, visible, with a free line to the enemy and not
	// chosen by another controller. Never while it controls a slave.
	if ( RandomFloat( 0, 1 ) < sk_controller_random_object_lift_chance.GetFloat() && m_controlledAlienSlavesList.Count() == 0 )
	{
		CBaseEntity *pEnemy = GetEnemy();
		if ( pEnemy )
		{
			Vector vecEyes = GetAbsOrigin() + GetViewOffset();
			Vector vecEnemyEyes = pEnemy->GetAbsOrigin() + pEnemy->GetViewOffset();

			CBaseEntity *pCandidates[ MAX_SPHERE_QUERY ];
			int nCandidates = 0;

			CBaseEntity *pEnt;
			for ( CEntitySphereQuery sphere( GetAbsOrigin(), 512, 0, PARTITION_ENGINE_SOLID_EDICTS ); ( pEnt = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
			{
				if ( pEnt->GetMoveType() == MOVETYPE_VPHYSICS )
				{
					IPhysicsObject *pPhysObj = pEnt->VPhysicsGetObject();
					if ( pPhysObj )
					{
						float flMass = pPhysObj->GetMass();
						if ( flMass >= 10.0f && flMass <= 120.0f )
						{
							Vector vecCenter;
							VectorTransform( pPhysObj->GetMassCenterLocalSpace(), pEnt->EntityToWorldTransform(), vecCenter );

							Vector vecDir = vecCenter - vecEyes;
							VectorNormalize( vecDir );

							trace_t tr;
							UTIL_TraceLine( vecEyes, vecEyes + vecDir * 8192, MASK_VISIBLE_AND_NPCS, this, COLLISION_GROUP_NONE, &tr );
							if ( tr.m_pEnt == pEnt )
							{
								vecDir = vecEnemyEyes - vecCenter;
								vecDir.NormalizeInPlace();

								trace_t trEnemy;
								UTIL_TraceLine( vecCenter, vecCenter + vecDir * 8192, MASK_SHOT_HULL, pEnt, COLLISION_GROUP_NONE, &trEnemy );
								if ( trEnemy.m_pEnt == pEnemy )
								{
									bool bTaken = false;
									CBaseEntity *pOther;
									for ( CEntitySphereQuery controllers( GetAbsOrigin(), 768, FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pOther = controllers.GetCurrentEntity() ) != NULL; controllers.NextEntity() )
									{
										CNPC_AlienController *pController = dynamic_cast< CNPC_AlienController * >( pOther );
										if ( pController && pController->m_hChosenThrowObj == pEnt )
										{
											bTaken = true;
											break;
										}
									}

									if ( !bTaken )
									{
										pCandidates[ nCandidates ] = pEnt;
										nCandidates++;
									}
								}
							}
						}
					}
				}
			}

			if ( nCandidates > 0 )
				m_hChosenThrowObj = pCandidates[ RandomInt( 0, nCandidates - 1 ) ];
		}
	}

	if ( m_hChosenThrowObj )
	{
		if ( !m_pPhysicsController )
			m_pPhysicsController = physenv->CreateMotionController( this );

		if ( m_pPhysicsController && OccupyStrategySlot( SQUAD_SLOT_SPECIAL_ATTACK ) )
		{
			m_hCurTarget = m_hChosenThrowObj.Get();
			return SCHED_CONTROLLER_PHYS_OBJECT;
		}
	}

	// Once it controls a slave it always looks for more, until it has four
	if ( RandomFloat( 0, 1 ) < sk_controller_take_ownership_over_slaves_chance.GetFloat() || m_controlledAlienSlavesList.Count() > 0 )
		return SCHED_CONTROLLER_TAKE_CONTROL_OVER_SLAVES;

	return BaseClass::SelectSchedule();
}

int CNPC_AlienController::TranslateSchedule( int scheduleType )
{
	if ( scheduleType == SCHED_RANGE_ATTACK1 )
		return SCHED_CONTROLLER_RANGE_ATTACK1;

	return BaseClass::TranslateSchedule( scheduleType );
}

void CNPC_AlienController::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_WAIT_FOR_MOVEMENT:
		m_flTaskTime = gpGlobals->curtime;
		BaseClass::StartTask( pTask );
		break;

	case TASK_RANGE_ATTACK1:
		{
			PlanNewAttackAltitude();

			Activity activity = (Activity)ACT_CONTROLLER_ATTACK_HANDS;
			// 40% hands. Otherwise, with 256 units of free space above it: 60% of the time hands and head, else head only.
			if ( random->RandomInt( 1, 10 ) >= 5 )
			{
				Vector vecOrigin, vecEnd;
				vecOrigin = GetAbsOrigin();
				vecEnd = vecOrigin;
				vecEnd.z += 256.0f;
				trace_t tr;
				UTIL_TraceHull( vecOrigin, vecEnd, GetHullMins(), GetHullMaxs(), MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );
				if ( !tr.DidHit() )
				{
					activity = ( random->RandomInt( 1, 10 ) >= 5 ) ? (Activity)ACT_CONTROLLER_ATTACK_BOTH : (Activity)ACT_CONTROLLER_ATTACK_HEAD;
				}
			}

			int iLayer = AddGesture( activity );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( "Gesture Failed" );
				return;
			}

			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );

			// Seconds until the next salvo, plus up to one per squad member (four at most)
			float flRestInterval = random->RandomFloat( 2.5f, 4.0f );
			if ( GetSquad() )
			{
				int nMembers = clamp( GetSquad()->NumMembers(), 0, 4 );
				if ( nMembers > 0 )
					flRestInterval += random->RandomFloat( 0, nMembers );
			}

			AttackSound();

			if ( activity == ACT_CONTROLLER_ATTACK_HEAD || activity == ACT_CONTROLLER_ATTACK_BOTH )
			{
				float flDuration = GetLayerDuration( iLayer ) - 0.35f;
				float flMinRest = flDuration / sk_controller_max_large_eballs.GetFloat() + random->RandomFloat( 0.05f, 0.1f );
				float flMaxRest = flDuration / sk_controller_max_large_eballs.GetFloat() + random->RandomFloat( 0.05f, 0.1f );
				m_BallRegulator[1].SetParameters( sk_controller_max_large_eballs.GetInt(), sk_controller_max_large_eballs.GetInt(), flMinRest, flMaxRest );
				m_BallRegulator[1].SetRestInterval( flRestInterval, flRestInterval );
				// The balls of a salvo leave one per AI think after this delay
				m_BallRegulator[1].FireNoEarlierThan( gpGlobals->curtime + 0.35f );
			}

			if ( activity == ACT_CONTROLLER_ATTACK_HANDS || activity == ACT_CONTROLLER_ATTACK_BOTH )
			{
				float flDuration = GetLayerDuration( iLayer ) - 0.25f;
				float flMinRest = flDuration / sk_controller_max_small_eballs.GetFloat() + random->RandomFloat( 0.05f, 0.1f );
				float flMaxRest = flDuration / sk_controller_min_small_eballs.GetFloat() + random->RandomFloat( 0.05f, 0.1f );
				m_BallRegulator[0].SetParameters( sk_controller_min_small_eballs.GetInt(), sk_controller_max_small_eballs.GetInt(), flMinRest, flMaxRest );
				m_BallRegulator[0].SetRestInterval( flRestInterval, flRestInterval );
				m_BallRegulator[0].FireNoEarlierThan( gpGlobals->curtime + 0.25f );
			}
		}
		break;

	case TASK_CONTROLLER_GET_PATH_AWAY_FROM_OBJ:
		{
			if ( m_hChosenThrowObj )
			{
				Vector vecCover;
				if ( FindCoverPosInRadius( m_hChosenThrowObj, GetAbsOrigin(), CoverRadius(), &vecCover ) )
				{
					ValidateGoalPosition( vecCover );

					GetNavigator()->SetGoal( AI_NavGoal_t( vecCover, ACT_FLY, AIN_HULL_TOLERANCE ), AIN_NO_PATH_TASK_FAIL );
					m_vSavePosition = vecCover;
					m_flMoveWaitFinished = gpGlobals->curtime + pTask->flTaskData;
				}

				TaskComplete();
			}
			else
			{
				TaskFail( "Conditions Failed" );
			}
		}
		break;

	case TASK_CONTROLLER_OBJ_LIFT:
		{
			if ( m_hChosenThrowObj )
			{
				int iLayer = AddGesture( (Activity)ACT_CONTROLLER_ATTACK_LIFT );
				if ( IsValidLayer( iLayer ) )
				{
					DispatchParticleEffect( "controller_obj_lift", PATTACH_ABSORIGIN_FOLLOW, m_hChosenThrowObj );
					LiftSound();

					m_pPhysicsController->AttachObject( m_hChosenThrowObj->VPhysicsGetObject(), true );
					m_pPhysicsController->WakeObjects();

					SetLayerWeight( iLayer, 1.0f );
					SetLayerPriority( iLayer, 1 );
					SetLayerDuration( iLayer, GetChosenThrowObjectLiftDuration() );
					break;
				}
			}

			TaskFail( "Conditions Failed" );
		}
		break;

	case TASK_CONTROLLER_OBJ_THROW:
		if ( m_hChosenThrowObj )
		{
			m_hCurTarget = NULL;
			SetActivity( (Activity)ACT_CONTROLLER_ATTACK_THROW );
		}
		else
		{
			TaskFail( "Conditions Failed" );
		}
		break;

	case TASK_GET_PATH_TO_ENEMY:
		if ( GetEnemy() )
		{
			if ( GetNavigator()->SetRandomGoal( GetEnemy()->GetAbsOrigin(), m_flFarAttackDistance ) )
			{
				Vector vecGoal = GetNavigator()->GetCurWaypointPos();
				ValidateGoalPosition( vecGoal );

				if ( GetNavigator()->SetGoal( AI_NavGoal_t( vecGoal, ACT_FLY, AIN_HULL_TOLERANCE ) ) )
				{
					TaskComplete();
					return;
				}
			}
		}

		BaseClass::StartTask( pTask );
		break;

	case TASK_CONTROLLER_FIND_AND_SELECT_SLAVE:
		{
			if ( m_controlledAlienSlavesList.Count() >= sk_controller_maximum_controlled_slaves_count.GetInt() )
			{
				TaskFail( "All slots for controller are busy!" );
				break;
			}

			m_hSelectedSlave = NULL;

			CNPC_Xort *pSlaves[ MAX_SPHERE_QUERY ];
			int nSlaves = 0;

			CBaseEntity *pEnt;
			for ( CEntitySphereQuery sphere( GetAbsOrigin(), 512, FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEnt = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
			{
				// npc_xort only. npc_alien_slave is a different class and is never taken over.
				CNPC_Xort *pXort = dynamic_cast< CNPC_Xort * >( pEnt );
				if ( pXort )
				{
					if ( FVisible( pXort ) )
					{
						if ( pXort->GetXortState() != CNPC_Xort::XORT_STATE_POSSESSED )
						{
							if ( pXort->IsAlive() )
							{
								pSlaves[ nSlaves ] = pXort;
								nSlaves++;
							}
						}
					}
				}
			}

			if ( nSlaves > 0 )
				m_hSelectedSlave = pSlaves[ RandomInt( 0, nSlaves - 1 ) ];

			SetTarget( m_hSelectedSlave );

			if ( !m_hSelectedSlave.Get() )
			{
				TaskFail( "No one to take control over!" );
				break;
			}

			TaskComplete();
		}
		break;

	case TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE:
		{
			if ( !CanTakeOwnershipOverSelectedSlave() )
			{
				TaskFail( "Cannot to take ownership over selected slave!" );
				return;
			}

			int iLayer = AddGesture( (Activity)ACT_CONTROLLER_ATTACK_HANDS );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( "Gesture for taking control failed!" );
				return;
			}

			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

void CNPC_AlienController::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_WAIT_FOR_MOVEMENT:
		{
			Vector vecDelta = GetNavigator()->GetGoalPos() - GetAbsOrigin();
			float flDist = sqrt( DotProduct( vecDelta, vecDelta ) );
			float flTimeout = clamp( sk_controller_wait_for_movement_timeout.GetFloat(), 0.0f, 60.0f );
#ifdef _MSC_VER
			if ( flDist < NAI_Hull::Width( GetHullType() ) * 1.5f || flDist < NAI_Hull::Height( GetHullType() ) * 1.5f )
			{
				TaskComplete();
			}
			else if ( gpGlobals->curtime - m_flTaskTime >= flTimeout )
			{
				TaskComplete();
			}
			else
			{
				BaseClass::RunTask( pTask );
			}
#else
			if ( flDist < NAI_Hull::Width( GetHullType() ) * 1.5f || flDist < NAI_Hull::Height( GetHullType() ) * 1.5f || gpGlobals->curtime - m_flTaskTime >= flTimeout )
			{
				TaskComplete();
				return;
			}

			BaseClass::RunTask( pTask );
#endif
		}
		break;

	case TASK_RANGE_ATTACK1:
		if ( GetEnemy() && GetEnemy()->IsAlive() )
		{
			if ( !GetNavigator()->IsGoalActive() )
			{
				if ( ( GetSquad() && GetSquad()->NumMembers() > 1 && GetNavigator()->SetRadialGoal( GetEnemyLKP(), WorldSpaceCenter(), random->RandomInt( m_flNearAttackDistance, m_flFarAttackDistance ), random->RandomInt( 0, 360 ), 64, true, true ) ) ||
					GetNavigator()->SetRandomGoal( m_flFarAttackDistance ) )
				{
					Vector vecGoal = GetNavigator()->GetCurWaypointPos();
					ValidateGoalPosition( vecGoal );

					GetNavigator()->SetGoal( AI_NavGoal_t( vecGoal, ACT_FLY, AIN_HULL_TOLERANCE ), AIN_NO_PATH_TASK_FAIL );
				}
			}

			OverrideMove( GetAnimTimeInterval() );
			GetMotor()->SetIdealYawToTargetAndUpdate( FInAimCone( GetEnemy()->GetAbsOrigin() ) ? GetEnemy()->GetAbsOrigin() : GetEnemyLKP(), 2.0f );

			if ( IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_HEAD ) || IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_BOTH ) )
			{
				if ( !m_BallRegulator[1].IsInRestInterval() && m_BallRegulator[1].ShouldShoot() )
					OnBallAttack( 1 );

				if ( !IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_BOTH ) )
					return;
			}

			if ( IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_HANDS ) || IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_BOTH ) )
			{
				if ( !m_BallRegulator[0].IsInRestInterval() && m_BallRegulator[0].ShouldShoot() )
					OnBallAttack( 0 );

				return;
			}
		}

		TaskComplete();
		break;

	case TASK_CONTROLLER_OBJ_LIFT:
		if ( m_hChosenThrowObj.Get() )
		{
			if ( IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_LIFT ) )
			{
				if ( GetChosenThrowObjectLiftDuration() > 1.0f )
					OverrideMove( GetAnimTimeInterval() );
				return;
			}

			TaskComplete();
		}
		else
		{
			TaskFail( "Conditions Failed" );
		}
		break;

	case TASK_CONTROLLER_OBJ_THROW:
		if ( m_hChosenThrowObj.Get() )
		{
			if ( IsActivityFinished() )
			{
				m_hChosenThrowObj = NULL;
				TaskComplete();
				return;
			}
			return;
		}
		else
		{
			TaskFail( "Conditions Failed" );
		}
		break;

	case TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE:
		if ( IsPlayingGesture( (Activity)ACT_CONTROLLER_ATTACK_HANDS ) )
			return;
		TaskComplete();
		return;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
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

bool CNPC_AlienController::MovementCost( int moveType, const Vector &vecStart, const Vector &vecEnd, int iSrcNode, int iDestNode, float *pCost )
{
	if ( m_hChosenThrowObj && GetEnemy() )
	{
		Vector vecMove = vecEnd - vecStart;
		VectorNormalize( vecMove );

		Vector vecThrow = GetEnemy()->GetAbsOrigin() - m_hChosenThrowObj->GetAbsOrigin();
		VectorNormalize( vecThrow );

		*pCost *= CrossProduct( vecThrow, vecMove ).Length() * 16.0f;
	}
	return BaseClass::MovementCost( moveType, vecStart, vecEnd, iSrcNode, iDestNode, pCost );
}

bool CNPC_AlienController::OverrideMove( float flInterval )
{
	if ( BaseClass::OverrideMove( flInterval ) )
	{
		if ( GetSquad() && GetEnemy() )
		{
			AISquadIter_t iter;
			for ( CAI_BaseNPC *pMember = GetSquad()->GetFirstMember( &iter ); pMember; pMember = GetSquad()->GetNextMember( &iter ) )
			{
				if ( pMember && pMember->IsAlive() && pMember != this )
				{
					GetLocalNavigator()->AddObstacle( pMember->GetAbsOrigin() + pMember->GetAbsVelocity() * flInterval, m_flNearAttackDistance, AIMST_AVOID_OBJECT );
				}
			}
		}

		if ( GetCurrentTarget() )
		{
			if ( GetCurrentTarget()->VPhysicsGetObject() )
			{
				GetLocalNavigator()->AddObstacle( GetCurrentTarget()->GetAbsOrigin(), sk_controller_enemy_avoidance_distance.GetFloat(), AIMST_AVOID_OBJECT );
			}
		}

		return true;
	}

	CSoundEnt::InsertSound( SOUND_DANGER, GetAbsOrigin(), 128, flInterval, this );
	return false;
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
void CNPC_AlienController::ValidateGoalPosition( Vector &vecGoal )
{
	if ( GetCurrentTarget() )
	{
		float flDist = Lerp( 0.5f, m_flNearAttackDistance, m_flFarAttackDistance );
		Vector vecDir = vecGoal - GetCurrentTarget()->GetAbsOrigin();
		vecDir.z = 0;
		VectorNormalize( vecDir );
		VectorMA( vecGoal, random->RandomInt( -1, 1 ) * flDist, vecDir, vecGoal );
		vecGoal.z += m_flNearAttackDistance;
	}

	if ( ShouldAvoidPosition( vecGoal ) && GetCurrentTarget() )
	{
		DevMsg( 3, "FORCING BACKWARDS MOVEMENT AND LANDING\n" );
		float flDist = Lerp( 0.5f, m_flNearAttackDistance, m_flFarAttackDistance );
		Vector vecDir = vecGoal - GetCurrentTarget()->GetAbsOrigin();
		vecDir.z = 0;
		VectorNormalize( vecDir );
		VectorMA( vecGoal, random->RandomInt( -1, 0 ) * flDist, vecDir, vecGoal );
		vecGoal.z += GetCurrentTarget()->GetAbsOrigin().z + 150.0f;
	}
	BaseClass::ValidateGoalPosition( vecGoal );

	if ( GetCurrentTarget() )
	{
		vecGoal.z = GetCurrentTarget()->GetAbsOrigin().z + m_flFlightAltitude;
	}
}

void CNPC_AlienController::ComputeIdealPosition( Vector &vecIdeal )
{
	if ( GetNavigator() && GetNavigator()->IsGoalActive() )
	{
		BaseClass::ComputeIdealPosition( vecIdeal );
		m_vSavePosition = vecIdeal;
	}

	if ( !vecIdeal.IsValid() )
	{
		vecIdeal = GetAbsOrigin();
		m_vSavePosition = vecIdeal;
	}

	vecIdeal = m_vSavePosition;
	// Bobbing: the point it steers to moves 192 units up and down about every 0.8 s
	vecIdeal.z += TableCos( gpGlobals->curtime * 8.0f ) * 192.0f;
}

void CNPC_AlienController::ComputeLinearVelocity( const float &flInterval )
{
	Vector vecAccel;
	BaseClass::ComputeLinearAcceleration( vecAccel );

	Vector vecVelocity;
	BaseClass::ComputeLinearVelocity( vecAccel, flInterval, vecVelocity );

	trace_t tr;
	UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin() + vecVelocity, GetHullMins(), GetHullMaxs(), MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );
	if ( tr.fraction < 1.0f )
	{
		float flRem = ( vecVelocity * flInterval * ( 1.0f - tr.fraction ) ).Length();
		Vector vecPush = tr.plane.normal * flRem / flInterval;
		if ( vecPush.z < 0.0f )
		{
			float flFloor = GetFloorZ( GetAbsOrigin() );
			if ( fabs( GetAbsOrigin().z - flFloor ) < 36.0f )
				vecPush.z = 0.0f;
		}

		VectorNormalize( vecPush );
		Vector vecDir = -vecPush;
		float flDot = -DotProduct( vecDir, tr.plane.normal );
		Vector vecReflect = tr.plane.normal * 2.0f * flDot + vecDir;
		vecVelocity += vecReflect * clamp( vecVelocity.Length(), 100.0f, 400.0f );
	}

	SetAbsVelocity( vecVelocity );
}

bool CNPC_AlienController::ShouldAvoidPosition( const Vector &vecPos )
{
	if ( !GetCurrentTarget() )
		return false;

	Vector vecTarget = GetCurrentTarget()->GetAbsOrigin();
	Vector vecOrigin = GetAbsOrigin();
	Vector vecGoal( vecPos.x, vecPos.y, 0.0f );
	vecTarget.z = 0;
	vecOrigin.z = 0;

#ifdef BMS_WIN32_SERVER
	if ( ( vecGoal - vecTarget ).Length() < sk_controller_enemy_avoidance_distance.GetFloat() )
	{
		DevMsg( 3, "Failed with distance: %f\n", ( vecGoal - vecTarget ).Length() );
		return true;
	}

	if ( ( vecOrigin - vecGoal ).Length() > ( vecOrigin - vecTarget ).Length() )
		return true;
	return false;
#else
	float flDist = ( vecGoal - vecTarget ).Length();
	if ( flDist < sk_controller_enemy_avoidance_distance.GetFloat() )
	{
		DevMsg( 3, "Failed with distance: %f\n", flDist );
		return true;
	}

	return ( vecOrigin - vecGoal ).Length() > ( vecOrigin - vecTarget ).Length();
#endif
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

	Vector vecVelocity;
	VectorCopy( GetAbsVelocity(), vecVelocity );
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
	Vector vecVelocity;
	vecVelocity = GetAbsVelocity();
	VectorNormalize( vecVelocity );
	if ( m_poseMove[0] != -1 )
	{
		float flCurrent = GetPoseParameter( m_poseMove[0] );
#ifdef _MSC_VER
		float flPitch = UTIL_VecToPitch( -vecVelocity );
		float flDiff = AngleNormalize( AngleDiff( flPitch, flCurrent - 180.0f ) );
#else
		float flDiff = AngleNormalize( AngleDiff( UTIL_VecToPitch( -vecVelocity ), flCurrent - 180.0f ) );
#endif
		SetPoseParameter( m_poseMove[0], clamp( Approach( flCurrent + flDiff, flCurrent, 16.0f ), -180.0f, 180.0f ) );
	}

	if ( m_poseMove[1] != -1 )
	{
		float flCurrent = GetPoseParameter( m_poseMove[1] );
#ifdef _MSC_VER
		float flYaw = UTIL_VecToYaw( vecVelocity );
		float flDiff = AngleNormalize( AngleDiff( flYaw, UTIL_VecToYaw( BodyDirection3D() ) + flCurrent ) );
#else
		float flDiff = AngleNormalize( AngleDiff( UTIL_VecToYaw( vecVelocity ), UTIL_VecToYaw( BodyDirection3D() ) + flCurrent ) );
#endif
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
	if ( pObject )
	{
		linear.Init();
		// Only cancels gravity, so the "lifted" object floats and tumbles where it is
		linear.z = sv_gravity.GetFloat();

		angular += RandomAngularImpulse( -300, 300 );

		return SIM_GLOBAL_ACCELERATION;
	}

	return SIM_NOTHING;
}

// Input ThrowObject <entity>: throw this object next. Skips the mass, distance and visibility checks.
void CNPC_AlienController::InputThrowObject( inputdata_t &inputdata )
{
	m_hChosenThrowObj = inputdata.value.Entity();
}

float CNPC_AlienController::GetChosenThrowObjectMass() const
{
	CBaseEntity *pObj = m_hChosenThrowObj;
	if ( !pObj )
		return 0.0f;

	IPhysicsObject *pPhysObj = pObj->VPhysicsGetObject();
	if ( !pPhysObj )
		return 0.0f;

	return pPhysObj->GetMass();
}
float CNPC_AlienController::GetChosenThrowObjectLiftDuration() const
{
	float flDuration = sk_controller_lift_duration.GetFloat();
	if ( flDuration < 1.5f )
		flDuration = 1.5f;

	float flMass = GetChosenThrowObjectMass();
	// 120 kg takes the full lift duration, light objects 0.75 s at least
	float flScale = ( flMass > 0.0f ) ? ( flMass / 120.0f ) : 1.0f;

	float flResult = flDuration * flScale;
	if ( flResult < 0.75f )
		flResult = 0.75f;

	return flResult;
}

void CNPC_AlienController::PlanNewAttackAltitude()
{
	m_flFlightAltitude = random->RandomFloat( 100, 400 );
}

bool CNPC_AlienController::CanTakeOwnershipOverSelectedSlave()
{
#ifdef _MSC_VER
	if ( !m_hSelectedSlave || !m_hSelectedSlave->IsAlive() || m_hSelectedSlave->GetXortState() == CNPC_Xort::XORT_STATE_POSSESSED )
		return false;

	if ( m_controlledAlienSlavesList.Count() >= sk_controller_maximum_controlled_slaves_count.GetInt() )
		return false;

	return true;
#else
	return ( m_hSelectedSlave && m_hSelectedSlave->IsAlive() && m_hSelectedSlave->GetXortState() != CNPC_Xort::XORT_STATE_POSSESSED && m_controlledAlienSlavesList.Count() < sk_controller_maximum_controlled_slaves_count.GetInt() );
#endif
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

	BMDetenatorID iDetenatorID = DETENATOR_ELECTRIC_BALL;
	float flSpin = 720.0f;
	if ( iBall == 1 )
	{
		iDetenatorID = FClassnameIs( this, "npc_alien_controller" ) ? DETENATOR_ELECTRIC_BALL_LARGE : DETENATOR_THUNDERBALL;
		flSpin = 550.0f;
	}

	Vector vecPredicted, vecEnemyPredicted;
	// Aims at where the enemy will be in 0.35 s. The ball then homes in on it (SetTarget below).
	UTIL_PredictedPosition( this, 0.35f, &vecPredicted );
	UTIL_PredictedPosition( GetEnemy(), 0.35f, &vecEnemyPredicted );

	Vector vecDir = GetEnemy()->BodyTarget( vecPredicted ) + ( vecEnemyPredicted - GetEnemy()->GetAbsOrigin() ) - vecSrc;
	vecDir.NormalizeInPlace();
	vecDir += RandomVector( -0.0625f, 0.0625f );

	QAngle angAngles;
	VectorAngles( vecDir, angAngles );

	AngularImpulse vecAngVelocity = RandomAngularImpulse( -flSpin, flSpin );

	// Start speed: 200 units/s, large balls 100. Damage: 3 within 128 units, large balls 12 within 256 (skill.cfg,
	// grenade_energy.cpp).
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

	switch ( iBall )
	{
	case 1:
		ShootEnergyBall( "brain", 1 );
		break;
	default:
		ShootEnergyBall( m_bShootLeftHand ? "handLeft" : "handRight", iBall );
		m_bShootLeftHand = !m_bShootLeftHand;
		break;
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
#ifdef _MSC_VER
	if ( GetTask()->iTask == TASK_CONTROLLER_OBJ_LIFT && m_hChosenThrowObj )
	{
		StopParticleEffects( m_hChosenThrowObj );
	}
#else
	if ( GetTask()->iTask == TASK_CONTROLLER_OBJ_LIFT )
	{
		CBaseEntity *pObj = m_hChosenThrowObj;
		if ( pObj )
			StopParticleEffects( pObj );
	}
#endif
}

void CNPC_AlienController::OnCurrentTaskFailed()
{
#ifdef _MSC_VER
	if ( GetTask()->iTask == TASK_CONTROLLER_OBJ_LIFT && m_hChosenThrowObj )
	{
		StopParticleEffects( m_hChosenThrowObj );
	}
#else
	if ( GetTask()->iTask == TASK_CONTROLLER_OBJ_LIFT )
	{
		CBaseEntity *pObj = m_hChosenThrowObj;
		if ( pObj )
			StopParticleEffects( pObj );
	}
#endif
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

// Generated from server_srv.so's datatables.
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
	m_HoverSound( "npc_sounds_alien_controller.HoverLoop", 1.0f, 100.0f, 8016.0f ),
	m_flFlightAltitude( 100.0f )
{
	// Picks points 200 to 2400 units from its enemy to fly to
	m_flNearAttackDistance = 200.0f;
	m_flFarAttackDistance = 2400.0f;
}

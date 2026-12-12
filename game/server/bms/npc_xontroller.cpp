//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Alien controller: flies, throws physics objects and takes control
//			of Xorts. Runs on a behavior tree.
//
//=============================================================================//

#include "cbase.h"
#include <algorithm>
#include "vphysics_interface.h"
#include "physics_saverestore.h"
#include "ai_squad.h"
#include "ai_localnavigator.h"
#include "ai_baseflyer.h"
#include "ai_behaviortreehost.h"
#include "npcevent.h"
#include "soundent.h"
#include "props.h"
#include "particle_parse.h"
#include "bms_basedetenator.h"
#include "npc_xontroller.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_xontroller_health( "sk_xontroller_health", "165.0", 0 );
ConVar sk_xontroller_aggression_scale( "sk_xontroller_aggression_scale", "1.5", 0 );
ConVar sk_xontroller_take_damage_energy_scale( "sk_xontroller_take_damage_energy_scale", "1.0", 0 );
ConVar sk_xontroller_mind_control_radius( "sk_xontroller_mind_control_radius", "0.0", 0 );
ConVar sk_xontroller_dodge_chance( "sk_xontroller_dodge_chance", "1.0", 0 );
ConVar sk_xontroller_dodge_span_abosolute_minimum( "sk_xontroller_dodge_span_abosolute_minimum", "0.1875", 0 );
ConVar sk_xontroller_dodge_span_randomization_minimum( "sk_xontroller_dodge_span_randomization_minimum", "0.375", 0 );
ConVar sk_xontroller_dodge_span_randomization_maximum( "sk_xontroller_dodge_span_randomization_maximum", "1.125", 0 );

#define XONTROLLER_MAX_SELECTED				512

#define XONTROLLER_RANDOM( flMin, flMax )	( ( flMin ) + ( ( flMax ) - ( flMin ) ) * ( (float)rand() / 32767.0f ) )

int ACT_XONTROLLER_FLY_Z;
int ACT_XONTROLLER_ATTACK_HANDS;
int ACT_XONTROLLER_ATTACK_HEAD;
int ACT_XONTROLLER_TELEKINESIS_THROW;
int ACT_XONTROLLER_TELEKINESIS_SMASH;
int ACT_XONTROLLER_MIND_CONTROL;

int AE_XONTROLLER_SPAWN_SMALL_ENERGY_BALL;
int AE_XONTROLLER_SPAWN_THUNDERBALL;
int AE_XONTROLLER_LIFT_SELECTED_OBJECTS;
int AE_XONTROLLER_TELEKINESIS_DELAY;
int AE_XONTROLLER_THROW_SELECTED_OBJECTS;
int AE_XONTROLLER_SMASH_SELECTED_OBJECTS;
int AE_XONTROLLER_MIND_CONTROL_WAVE;



#line 2094
AI_BEGIN_CUSTOM_NPC( npc_xontroller, CNPC_Xontroller )

	DECLARE_ACTIVITY( ACT_XONTROLLER_FLY_Z )
	DECLARE_ACTIVITY( ACT_XONTROLLER_ATTACK_HANDS )
	DECLARE_ACTIVITY( ACT_XONTROLLER_ATTACK_HEAD )
	DECLARE_ACTIVITY( ACT_XONTROLLER_TELEKINESIS_THROW )
	DECLARE_ACTIVITY( ACT_XONTROLLER_TELEKINESIS_SMASH )
	DECLARE_ACTIVITY( ACT_XONTROLLER_MIND_CONTROL )

	DECLARE_ANIMEVENT( AE_XONTROLLER_SPAWN_SMALL_ENERGY_BALL )
	DECLARE_ANIMEVENT( AE_XONTROLLER_SPAWN_THUNDERBALL )
	DECLARE_ANIMEVENT( AE_XONTROLLER_LIFT_SELECTED_OBJECTS )
	DECLARE_ANIMEVENT( AE_XONTROLLER_TELEKINESIS_DELAY )
	DECLARE_ANIMEVENT( AE_XONTROLLER_THROW_SELECTED_OBJECTS )
	DECLARE_ANIMEVENT( AE_XONTROLLER_SMASH_SELECTED_OBJECTS )
	DECLARE_ANIMEVENT( AE_XONTROLLER_MIND_CONTROL_WAVE )

	DECLARE_TASK( TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HANDS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HEAD )
	DECLARE_TASK( TASK_XEN_CONTROLLER_TELEKINESIS_SET_MINIMUM_WEIGHT )
	DECLARE_TASK( TASK_XEN_CONTROLLER_TELEKINESIS_SET_MAXIMUM_WEIGHT )
	DECLARE_TASK( TASK_XEN_CONTROLLER_TELEKINESIS_SET_SEARCH_RADIUS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_TELEKINESIS_SET_LIFT_FORCE )
	DECLARE_TASK( TASK_XEN_CONTROLLER_TELEKINESIS_SET_THROW_OR_SMASH_IMPULSE )
	DECLARE_TASK( TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_THROW )
	DECLARE_TASK( TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_SMASH )
	DECLARE_TASK( TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_BY_NAME )
	DECLARE_TASK( TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_MIND_CONTROL_SET_SEARCH_RADIUS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_MIND_CONTROL_SET_MAXIMUM_CONTROLLED_PAWNS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS_BY_NAME )
	DECLARE_TASK( TASK_XEN_CONTROLLER_ATTACK_OVERLAY_MIND_CONTROL_WAVE )
	DECLARE_TASK( TASK_XEN_CONTROLLER_CHECK_HAS_OWNERSHIP_OVER_PAWNS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_SUCCESS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_FAILURE )
	DECLARE_TASK( TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_SUCCESS )
	DECLARE_TASK( TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_FAILURE )
	DECLARE_TASK( TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_ENERGY_PROJECTILES_ENABLED )
	DECLARE_TASK( TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_CLUSTER_PROJECTILES_ENABLED )
	DECLARE_TASK( TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_MIND_CONTROL_ENABLED )
	DECLARE_TASK( TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_THROW_ENABLED )
	DECLARE_TASK( TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_SMASH_ENABLED )
	DECLARE_TASK( TASK_XEN_CONTROLLER_MATERIAL_GLOWING_ENABLE )
	DECLARE_TASK( TASK_XEN_CONTROLLER_MATERIAL_GLOWING_DISABLE )

AI_END_CUSTOM_NPC()

#line 57
IMPLEMENT_SERVERCLASS_ST( CNPC_Xontroller, DT_NPC_Xontroller )
	SendPropBool( SENDINFO( m_bIsGlowing ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CNPC_Xontroller )
	DEFINE_FIELD( m_flFlightForwardWeightTarget, FIELD_FLOAT ),
	DEFINE_FIELD( m_flFlightUpWeightTarget, FIELD_FLOAT ),
	DEFINE_FIELD( m_flFlightForwardWeightPrevious, FIELD_FLOAT ),
	DEFINE_FIELD( m_flFlightUpWeightPrevious, FIELD_FLOAT ),
	DEFINE_FIELD( m_flFlightWeightInterpolationDurationTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flFlightWeightStartingTimeUpdate, FIELD_TIME ),
	DEFINE_FIELD( m_flFlightWeightNextTimeUpdate, FIELD_TIME ),
	DEFINE_FIELD( m_flNextPainSoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_bIsTelekinesisActionDelayed, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flTelekinesisDelayRequestTime, FIELD_TIME ),
	DEFINE_FIELD( m_flTelekinesisDelayRequestDuration, FIELD_FLOAT ),
	DEFINE_FIELD( m_flTelekinesisLiftForce, FIELD_FLOAT ),
	DEFINE_FIELD( m_flPreparedLiftForce, FIELD_FLOAT ),
	DEFINE_FIELD( m_flPreparedThrowOrSmashImpulse, FIELD_FLOAT ),
	DEFINE_FIELD( m_flPreparedDelayDuration, FIELD_FLOAT ),
	DEFINE_FIELD( m_bTelekinesisHasRequestedDeferredDrop, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_strOverriddenTargetName, FIELD_STRING ),
	DEFINE_FIELD( m_flLastTakeDamageTime, FIELD_TIME ),
	DEFINE_FIELD( m_flTakeDamageAccumulationDuration, FIELD_FLOAT ),
	DEFINE_FIELD( m_flAccumulatedDamage, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextTelekinesisAvoidanceCheckTime, FIELD_TIME ),
	DEFINE_FIELD( m_flTelekinesisAvoidanceCheckSpan, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecLastAvoidanceDirection, FIELD_VECTOR ),
	DEFINE_FIELD( m_flNextDodgeAvailableTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextDodgeCheckTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextObstacleCheckTime, FIELD_TIME ),
	DEFINE_FIELD( m_bIsGlowing, FIELD_BOOLEAN ),
	DEFINE_PHYSPTR( m_pPhysicsMotionController ),
	DEFINE_UTLVECTOR( m_selectedTelekinesisObjectsList, FIELD_EHANDLE ),
	DEFINE_UTLVECTOR( m_deferredTelekinesisObjectsList, FIELD_EHANDLE ),
	DEFINE_UTLVECTOR( m_selectedPawnsList, FIELD_EHANDLE ),
	DEFINE_UTLVECTOR( m_controlledPawnsList, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "TelekinesisPrepareLiftForce", InputTelekinesisPrepareLiftForce ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "TelekinesisPrepareThrowOrSmashImpulse", InputTelekinesisPrepareThrowOrSmashImpulse ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "TelekinesisPrepareDelayDuration", InputTelekinesisPrepareDelayDuration ),
	DEFINE_INPUTFUNC( FIELD_STRING, "TelekinesisThrowObjects", InputTelekinesisThrowObjects ),
	DEFINE_INPUTFUNC( FIELD_STRING, "TelekinesisSmashObjects", InputTelekinesisSmashObjects ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TelekinesisTerminateDelay", InputTelekinesisTerminateDelay ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TelekinesisTerminateAction", InputTelekinesisTerminateAction ),
	DEFINE_INPUTFUNC( FIELD_STRING, "TelekinesisPushOverriddenTarget", InputTelekinesisPushOverriddenTarget ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TelekinesisDeferredObjectsClear", InputTelekinesisDeferredObjectsClear ),
	DEFINE_INPUTFUNC( FIELD_STRING, "TelekinesisDeferredObjectsAppend", InputTelekinesisDeferredObjectsAppend ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TelekinesisDeferredObjectsThrow", InputTelekinesisDeferredObjectsThrow ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TelekinesisDeferredObjectsSmash", InputTelekinesisDeferredObjectsSmash ),
	DEFINE_INPUTFUNC( FIELD_STRING, "MindControlTake", InputMindControlTake ),
	DEFINE_INPUTFUNC( FIELD_STRING, "MindControlRelease", InputMindControlRelease ),
	DEFINE_INPUTFUNC( FIELD_BOOLEAN, "SetAttackModeEnergyProjectilesEnabled", InputSetAttackModeEnergyProjectilesEnabled ),
	DEFINE_INPUTFUNC( FIELD_BOOLEAN, "SetAttackModeClusterProjectilesEnabled", InputSetAttackModeClusterProjectilesEnabled ),
	DEFINE_INPUTFUNC( FIELD_BOOLEAN, "SetAttackModeMindControlEnabled", InputSetAttackModeMindControlEnabled ),
	DEFINE_INPUTFUNC( FIELD_BOOLEAN, "SetAttackModeTelekinesisThrowEnabled", InputSetAttackModeTelekinesisThrowEnabled ),
	DEFINE_INPUTFUNC( FIELD_BOOLEAN, "SetAttackModeTelekinesisSmashEnabled", InputSetAttackModeTelekinesisSmashEnabled ),
	DEFINE_OUTPUT( m_outputEventOnScriptedTelekinesisSuccess, "OnScriptedTelekinesisSuccess" ),
	DEFINE_OUTPUT( m_outputEventOnScriptedTelekinesisFailure, "OnScriptedTelekinesisFailure" ),
	DEFINE_OUTPUT( m_outputEventOnScriptedMindControlSuccess, "OnScriptedMindControlSuccess" ),
	DEFINE_OUTPUT( m_outputEventOnScriptedMindControlFailure, "OnScriptedMindControlFailure" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[0], FIELD_STRING, "preferred_pawns_group_01" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[1], FIELD_STRING, "preferred_pawns_group_02" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[2], FIELD_STRING, "preferred_pawns_group_03" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[3], FIELD_STRING, "preferred_pawns_group_04" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[4], FIELD_STRING, "preferred_pawns_group_05" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[5], FIELD_STRING, "preferred_pawns_group_06" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[6], FIELD_STRING, "preferred_pawns_group_07" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[7], FIELD_STRING, "preferred_pawns_group_08" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[8], FIELD_STRING, "preferred_pawns_group_09" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[9], FIELD_STRING, "preferred_pawns_group_10" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[10], FIELD_STRING, "preferred_pawns_group_11" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[11], FIELD_STRING, "preferred_pawns_group_12" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[12], FIELD_STRING, "preferred_pawns_group_13" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[13], FIELD_STRING, "preferred_pawns_group_14" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[14], FIELD_STRING, "preferred_pawns_group_15" ),
	DEFINE_KEYFIELD( m_strPreferredPawnsGroups[15], FIELD_STRING, "preferred_pawns_group_16" ),
	DEFINE_FIELD( m_iPreferredPawnsGroupsCount, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_bShouldSelectPreferredPawnsOnly, FIELD_BOOLEAN, "select_preferred_pawns_only" ),
	DEFINE_KEYFIELD( m_bAreOtherAttacksDisabledDuringMindControl, FIELD_BOOLEAN, "mindcontrol_attacks_disabled" ),
	DEFINE_KEYFIELD( m_bIsAttackModeEnergyProjectilesEnabled, FIELD_BOOLEAN, "attack_mode_energy_enabled" ),
	DEFINE_KEYFIELD( m_bIsAttackModeClusterProjectilesEnabled, FIELD_BOOLEAN, "attack_mode_cluster_enabled" ),
	DEFINE_KEYFIELD( m_bIsAttackModeMindControlEnabled, FIELD_BOOLEAN, "attack_mode_brainwash_enabled" ),
	DEFINE_KEYFIELD( m_bIsAttackModeTelekinesisThrowEnabled, FIELD_BOOLEAN, "attack_mode_throw_enabled" ),
	DEFINE_KEYFIELD( m_bIsAttackModeTelekinesisSmashEnabled, FIELD_BOOLEAN, "attack_mode_smash_enabled" ),
	DEFINE_FIELD( m_bHadSomeoneInPossession, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bPacifisticKiller, FIELD_BOOLEAN ),
END_DATADESC()

BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_Xontroller_BehaviorTreeHost )
	DEFINE_BEHAVIORTREEHOST_FIELDS()
END_DATADESC()

typedef CBehaviorTreeNodeNPCRootBase<CNPC_Xontroller_BehaviorTreeHost> CNPC_Xontroller_BehaviorTreeRoot;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_Xontroller_BehaviorTreeRoot )
	DEFINE_BEHAVIORTREEROOT_FIELDS()
END_DATADESC()

typedef CBehaviorTreeNodeNPCTaskBase<CNPC_Xontroller_BehaviorTreeHost> CNPC_Xontroller_BehaviorTreeTask;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_Xontroller_BehaviorTreeTask )
	DEFINE_BEHAVIORTREETASK_FIELDS()
END_DATADESC()

// Save files identify the root and task nodes by these factory names.
#ifdef BMS_WIN32_SERVER
INSTALL_BEHAVIORTREEHOST_FACTORIES( CNPC_Xontroller_BehaviorTree );
#else
static struct CNPC_Xontroller_BehaviorTreeFactoryInstaller
{
	CNPC_Xontroller_BehaviorTreeFactoryInstaller()
	{
		BehaviorTreeNodeSafePointerSaveRestoreOperations()->InstallFactory( &CNPC_Xontroller_BehaviorTreeRoot::CBehaviorTreeNodeNPCRootCreate, "CNPC_Xontroller_BehaviorTreeRoot" );
		BehaviorTreeNodeSafePointerSaveRestoreOperations()->InstallFactory( &CNPC_Xontroller_BehaviorTreeTask::CBehaviorTreeNodeNPCTaskCreate, "CNPC_Xontroller_BehaviorTreeTask" );
	}
} s_CNPC_XontrollerBehaviorTreeFactoryInstaller;
#endif

#line 162
LINK_ENTITY_TO_CLASS( npc_xontroller, CNPC_Xontroller );

#line 159
BEGIN_DATADESC( CAI_XontrollerBase )
END_DATADESC()

#line 163

//-----------------------------------------------------------------------------
int CNPC_Xontroller::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( flDist < 64.0f )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > 6144.0f )
		return COND_TOO_FAR_TO_ATTACK;

	if ( flDot < 0.25881904f )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::IsHeavyDamage( const CTakeDamageInfo &info )
{
	return m_flAccumulatedDamage > sk_xontroller_health.GetFloat() * 0.3955078f;
}

//-----------------------------------------------------------------------------
IMotionEvent::simresult_e CNPC_Xontroller::Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular )
{
	if ( !pObject )
		return SIM_NOTHING;

	linear.Init();
	angular.Init();

	linear.z += 600.0f;
	linear.z += m_bIsTelekinesisActionDelayed ? 0.0f : m_flTelekinesisLiftForce;

	Vector vecVelocity;
	pObject->GetVelocity( &vecVelocity, NULL );
	linear.z -= vecVelocity.z;

	return SIM_GLOBAL_ACCELERATION;
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputTelekinesisTerminateAction( inputdata_t &inputdata )
{
	const Task_t *pTask = GetTask();
	m_bTelekinesisHasRequestedDeferredDrop = false;
	m_bTelekinesisHasRequestedDeferredDrop = m_bTelekinesisHasRequestedDeferredDrop || ( pTask->iTask == TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS );
	m_bTelekinesisHasRequestedDeferredDrop = m_bTelekinesisHasRequestedDeferredDrop || ( pTask->iTask == TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::ClearCondition( int iCondition )
{
	if ( iCondition == COND_HEAVY_DAMAGE )
	{
		m_flAccumulatedDamage = 0.0f;
	}

	BaseClass::ClearCondition( iCondition );
}

//-----------------------------------------------------------------------------
float CNPC_Xontroller::GetMaxSpeed( void )
{
	static ConVarRef sk_controller_max_linear_speed( "sk_controller_max_linear_speed" );
	return sk_controller_max_linear_speed.GetFloat();
}

//-----------------------------------------------------------------------------
Vector CNPC_Xontroller::GetLinearAccel( void )
{
	static ConVarRef sk_controller_max_linear_accel_f( "sk_controller_max_linear_accel_f" );
	static ConVarRef sk_controller_max_linear_accel_r( "sk_controller_max_linear_accel_r" );
	static ConVarRef sk_controller_max_linear_accel_u( "sk_controller_max_linear_accel_u" );
	return Vector( sk_controller_max_linear_accel_f.GetFloat(), sk_controller_max_linear_accel_r.GetFloat(), sk_controller_max_linear_accel_u.GetFloat() );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::IdleSound()
{
	EmitSound( "npc_sounds_alien_controller.Idle" );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sounds_alien_controller.Die" );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::Precache( void )
{
	if ( !GetModelName() )
	{
		SetModelName( MAKE_STRING( "models/xenians/xontroller.mdl" ) );
	}

	PropBreakablePrecacheAll( GetModelName() );

	PrecacheScriptSound( "npc_sounds_alien_controller.Idle" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Alert" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Pain" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Die" );
	PrecacheScriptSound( "npc_sounds_xontroller.TelekinesisBegin" );

	PrecacheParticleSystem( "controller_obj_lift" );

	UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_ELECTRIC_BALL ) );
	UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_ELECTROCLUSTER_PARENT ) );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputTelekinesisPushOverriddenTarget( inputdata_t &inputdata )
{
	m_strOverriddenTargetName = AllocPooledString( inputdata.value.String() );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::PainSound( const CTakeDamageInfo &info )
{
	if ( gpGlobals->curtime > m_flNextPainSoundTime )
	{
		EmitSound( "npc_sounds_alien_controller.Pain" );
		m_flNextPainSoundTime = gpGlobals->curtime + RandomFloat( 1.5f, 3.0f );
	}
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::OverrideMove( float flInterval )
{
	if ( !BaseClass::OverrideMove( flInterval ) )
		return false;

	if ( gpGlobals->curtime > m_flNextObstacleCheckTime )
	{
		m_flNextObstacleCheckTime = gpGlobals->curtime + RandomFloat( 0.125f, 0.5f );

		if ( GetSquad() )
		{
			AISquadIter_t iter;
			for ( CAI_BaseNPC *pMember = GetSquad()->GetFirstMember( &iter ); pMember; pMember = GetSquad()->GetNextMember( &iter ) )
			{
				if ( pMember->IsAlive() && pMember != this )
				{
#ifdef BMS_WIN32_SERVER
					float flRadius = pMember->CollisionProp()->BoundingRadius() * 1.125f;
					GetLocalNavigator()->AddObstacle( pMember->GetAbsOrigin() + pMember->GetAbsVelocity() * flInterval, flRadius, AIMST_AVOID_OBJECT );
#else
					float flRadius = pMember->CollisionProp()->BoundingRadius();
					GetLocalNavigator()->AddObstacle( pMember->GetAbsVelocity() * flInterval + pMember->GetAbsOrigin(), flRadius * 1.125f, AIMST_AVOID_OBJECT );
#endif
				}
			}
		}

		CBaseEntity *pEntity;
		for ( CEntitySphereQuery sphere( GetAbsOrigin(), 256.0f, FL_NPC | FL_FAKECLIENT | FL_CLIENT, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
		{
			CBaseCombatCharacter *pBCC = dynamic_cast<CBaseCombatCharacter *>( pEntity );
			if ( pBCC && pBCC != this && !pBCC->IsMarkedForDeletion() && IRelationType( pBCC ) != D_HT )
			{
#ifdef BMS_WIN32_SERVER
				float flRadius = pBCC->CollisionProp()->BoundingRadius() * 1.125f;
				GetLocalNavigator()->AddObstacle( pBCC->GetAbsOrigin() + pBCC->GetAbsVelocity() * flInterval, flRadius, AIMST_AVOID_OBJECT );
#else
				float flRadius = pBCC->CollisionProp()->BoundingRadius();
				GetLocalNavigator()->AddObstacle( pBCC->GetAbsVelocity() * flInterval + pBCC->GetAbsOrigin(), flRadius * 1.125f, AIMST_AVOID_OBJECT );
#endif
			}
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
int CNPC_Xontroller::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( dynamic_cast<CNPC_Xontroller *>( info.GetAttacker() ) )
		return 0;

	CTakeDamageInfo newInfo = info;
	int nEnergy = newInfo.GetDamageType() & ( DMG_SHOCK | DMG_SONIC | DMG_ENERGYBEAM );
	float flDmg = newInfo.GetDamage();
	if ( nEnergy )
	{
		newInfo.SetDamage( sk_xontroller_take_damage_energy_scale.GetFloat() * flDmg );
	}

	float flCurTime = gpGlobals->curtime;
	if ( flCurTime + m_flTakeDamageAccumulationDuration < m_flLastTakeDamageTime )
	{
		m_flAccumulatedDamage = 0.0f;
	}

	if ( HasCondition( COND_HEAVY_DAMAGE ) )
	{
		m_flAccumulatedDamage = 0.0f;
	}

	float flScale = 1.0f;
	if ( nEnergy )
	{
		flScale = 0.703125f;
	}
	m_flLastTakeDamageTime = flCurTime;
	m_flAccumulatedDamage += flScale * newInfo.GetDamage();

	return BaseClass::OnTakeDamage( newInfo );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::BehaviorTreeNodeInitialize( int iTaskId, float flTaskData, const string_t &strTaskData )
{
#ifdef _MSC_VER
	if ( iTaskId != TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_BY_NAME && iTaskId != TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS_BY_NAME )
	{
		BaseClass::BehaviorTreeNodeInitialize( iTaskId, flTaskData, strTaskData );
	}
#else
	switch ( iTaskId )
	{
	case TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_BY_NAME:
	case TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS_BY_NAME:
		break;

	default:
		BaseClass::BehaviorTreeNodeInitialize( iTaskId, flTaskData, strTaskData );
		break;
	}
#endif
}

//-----------------------------------------------------------------------------
BehaviorResult_e CNPC_Xontroller::BehaviorTreeNodeUpdate( int iTaskId, float flTaskData, const string_t &strTaskData )
{
	if ( iTaskId == TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_BY_NAME )
	{
		return TelekinesisSelectObjectsByName( strTaskData, m_selectedTelekinesisObjectsList, NULL, NULL ) ? BEHAVIOR_SUCCESS : BEHAVIOR_FAILURE;
	}
	else if ( iTaskId == TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS_BY_NAME )
	{
		return MindControlSelectPawnsByName( strTaskData, m_selectedPawnsList, NULL, NULL ) ? BEHAVIOR_SUCCESS : BEHAVIOR_FAILURE;
	}

	return BaseClass::BehaviorTreeNodeUpdate( iTaskId, flTaskData, strTaskData );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::BehaviorTreeNodeShutdown( int iTaskId, float flTaskData, const string_t &strTaskData, BehaviorResult_e result )
{
	switch ( iTaskId )
	{
	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HANDS:
		RemoveGesture( (Activity)ACT_XONTROLLER_ATTACK_HANDS );
		StopParticleEffects( this );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HEAD:
		RemoveGesture( (Activity)ACT_XONTROLLER_ATTACK_HEAD );
		StopParticleEffects( this );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS:
		TelekinesisDelayTerminate();
		RemoveGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH );
		TelekinesisEndWithSelectedObjects();
		StopParticleEffects( this );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS:
		TelekinesisDelayTerminate();
		RemoveGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW );
		TelekinesisEndWithSelectedObjects();
		StopParticleEffects( this );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_MIND_CONTROL_WAVE:
		RemoveGesture( (Activity)ACT_XONTROLLER_MIND_CONTROL );
		StopParticleEffects( this );
		return;

	default:
		BaseClass::BehaviorTreeNodeShutdown( iTaskId, flTaskData, strTaskData, result );
		return;
	}
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::ComputeIdealPosition( Vector &vecIdeal )
{
	vecIdeal.Invalidate();

	if ( GetNavigator() && GetNavigator()->IsGoalActive() )
	{
		BaseClass::ComputeIdealPosition( vecIdeal );
	}

	if ( !vecIdeal.IsValid() )
	{
		vecIdeal = GetAbsOrigin();
		vecIdeal.z += TableCos( gpGlobals->curtime * 8.0f ) * 192.0f;
	}
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::ReleasePawn( CNPC_Xort *pPawn )
{
	if ( !pPawn || !pPawn->IsAlive() )
		return false;

	for ( int i = m_controlledPawnsList.Count() - 1; i >= 0; i-- )
	{
		CNPC_Xort *pControlledPawn = m_controlledPawnsList[i];
		if ( pControlledPawn == pPawn )
		{
			pControlledPawn->NotifyAboutAlienControllerOwnerRelease( this );
			m_controlledPawnsList.Remove( i );
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::IsKillerPacifistic()
{
	return !IsAlive() && m_bPacifisticKiller && m_bHadSomeoneInPossession;
}

//-----------------------------------------------------------------------------
FORCEINLINE void CNPC_Xontroller::UpdateMovementGestureInline( Activity activity, float flWeight )
{
	if ( !IsPlayingGesture( activity ) )
	{
		int iLayer = AddGesture( activity, true );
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
		int iLayer = FindGestureLayer( activity );
		SetLayerCycle( iLayer, 0.0f );
		SetLayerWeight( iLayer, flWeight );
	}
}

void CNPC_Xontroller::UpdateMovementGesture( Activity activity, float flWeight )
{
	UpdateMovementGestureInline( activity, flWeight );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::UpdateMovementGestureWeights( void )
{
#ifdef _MSC_VER
	float flCurTime = gpGlobals->curtime;
	if ( flCurTime < m_flFlightWeightNextTimeUpdate )
		return;

	m_flFlightWeightNextTimeUpdate = m_flFlightWeightInterpolationDurationTime + flCurTime;
	m_flFlightWeightStartingTimeUpdate = flCurTime;
	m_flFlightForwardWeightPrevious = m_flFlightForwardWeightTarget;
	m_flFlightUpWeightPrevious = m_flFlightUpWeightTarget;

	bool bAttacking = IsPlayingGesture( (Activity)ACT_XONTROLLER_ATTACK_HANDS ) ||
		IsPlayingGesture( (Activity)ACT_XONTROLLER_ATTACK_HEAD ) ||
		IsPlayingGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW ) ||
		IsPlayingGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH ) ||
		IsPlayingGesture( (Activity)ACT_XONTROLLER_MIND_CONTROL );

	bool bNotMoving = true;
	switch ( GetActivity() )
	{
	case ACT_IDLE:
	case ACT_WALK:
	case ACT_RUN:
	case ACT_FLY:
		bNotMoving = false;
		break;
	}

	if ( bAttacking || bNotMoving )
	{
		m_flFlightForwardWeightTarget = 0.0f;
		m_flFlightUpWeightTarget = 0.0f;
		return;
	}

	Vector vecVelocity = GetAbsVelocity().Normalized();

	Vector vecForward, vecRight, vecUp;
	GetVectors( &vecForward, &vecRight, &vecUp );

	m_flFlightForwardWeightTarget = clamp( fabs( DotProduct( vecVelocity, vecForward ) ) - fabs( DotProduct( vecVelocity, vecRight ) ) * 0.5f, 0.0f, 1.0f );
	m_flFlightUpWeightTarget = fabs( DotProduct( vecVelocity, vecUp ) );
#else
	if ( gpGlobals->curtime < m_flFlightWeightNextTimeUpdate )
		return;

	m_flFlightWeightStartingTimeUpdate = gpGlobals->curtime;
	m_flFlightWeightNextTimeUpdate = m_flFlightWeightInterpolationDurationTime + gpGlobals->curtime;
	m_flFlightForwardWeightPrevious = m_flFlightForwardWeightTarget;
	m_flFlightUpWeightPrevious = m_flFlightUpWeightTarget;

	bool bAttacking = IsPlayingGesture( (Activity)ACT_XONTROLLER_ATTACK_HANDS ) ||
		IsPlayingGesture( (Activity)ACT_XONTROLLER_ATTACK_HEAD ) ||
		IsPlayingGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW ) ||
		IsPlayingGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH ) ||
		IsPlayingGesture( (Activity)ACT_XONTROLLER_MIND_CONTROL );

	switch ( GetActivity() )
	{
	case ACT_IDLE:
	case ACT_WALK:
	case ACT_RUN:
	case ACT_FLY:
		if ( !bAttacking )
			break;

	default:
		m_flFlightForwardWeightTarget = 0.0f;
		m_flFlightUpWeightTarget = 0.0f;
		return;
	}

	Vector vecVelocity = GetAbsVelocity();
	vecVelocity.NormalizeInPlace();

	Vector vecForward, vecRight, vecUp;
	GetVectors( &vecForward, &vecRight, &vecUp );

	m_flFlightUpWeightTarget = fabs( DotProduct( vecVelocity, vecUp ) );
	m_flFlightForwardWeightTarget = clamp( fabs( DotProduct( vecVelocity, vecForward ) ) - fabs( DotProduct( vecVelocity, vecRight ) ) * 0.5f, 0.0f, 1.0f );
#endif
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::UpdateAnimations( void )
{
	if ( GetActivity() == ACT_IDLE && GetNavigator() && GetNavigator()->IsGoalActive() && GetNavigator()->GetMovementActivity() != ACT_INVALID )
	{
		SetIdealActivity( GetNavigator()->GetMovementActivity() );
	}

	UpdateMovementGestureWeights();

	float flLerp = ( gpGlobals->curtime - m_flFlightWeightStartingTimeUpdate ) / m_flFlightWeightInterpolationDurationTime;
#ifdef _MSC_VER
	float flUpWeight = Lerp( flLerp, m_flFlightUpWeightPrevious, m_flFlightUpWeightTarget );
	float flForwardWeight = Lerp( flLerp, m_flFlightForwardWeightPrevious, m_flFlightForwardWeightTarget );
	UpdateMovementGesture( ACT_RUN, flForwardWeight );
	UpdateMovementGesture( (Activity)ACT_XONTROLLER_FLY_Z, flUpWeight );
#else
	float flForwardWeight = Lerp( flLerp, m_flFlightForwardWeightPrevious, m_flFlightForwardWeightTarget );
	float flUpWeight = Lerp( flLerp, m_flFlightUpWeightPrevious, m_flFlightUpWeightTarget );
	UpdateMovementGestureInline( ACT_RUN, flForwardWeight );
	UpdateMovementGesture( (Activity)ACT_XONTROLLER_FLY_Z, flUpWeight );
#endif
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::ShootEnergyBall( const char *pszAttachment, int bThunderball )
{
	Vector vecSrc;
	if ( !GetAttachment( pszAttachment, vecSrc ) )
		return;

#ifdef _MSC_VER
	BMDetenatorID iDetenatorID = !bThunderball ? DETENATOR_ELECTRIC_BALL : DETENATOR_ELECTROCLUSTER_PARENT;
	CBaseEntity *pEnemy = GetEnemy();
	Vector vecTarget;
	if ( pEnemy )
	{
		Vector vecPredicted, vecEnemyPredicted;
		UTIL_PredictedPosition( this, 0.5f, &vecPredicted );
		UTIL_PredictedPosition( pEnemy, 0.5f, &vecEnemyPredicted );
		vecTarget = pEnemy->BodyTarget( vecPredicted ) + ( vecEnemyPredicted - pEnemy->GetAbsOrigin() );
	}
	else
	{
		vecTarget = vecSrc + BodyDirection3D() * 65536.0f;
	}

	Vector vecDir = ( vecTarget - vecSrc ).Normalized() + RandomVector( -0.0625f, 0.0625f );

	QAngle angAngles;
	VectorAngles( vecDir, angAngles );

	AngularImpulse vecAngVelocity = RandomAngularImpulse( -720.0f, 720.0f );
#else
	BMDetenatorID iDetenatorID = bThunderball ? DETENATOR_ELECTROCLUSTER_PARENT : DETENATOR_ELECTRIC_BALL;
	CBaseEntity *pEnemy = GetEnemy();
	Vector vecTarget;
	if ( !pEnemy )
	{
		vecTarget = vecSrc + BodyDirection3D() * 65536.0f;
	}
	else
	{
		Vector vecPredicted, vecEnemyPredicted;
		UTIL_PredictedPosition( this, 0.5f, &vecPredicted );
		UTIL_PredictedPosition( pEnemy, 0.5f, &vecEnemyPredicted );
		Vector vecOrigin;
		vecOrigin = pEnemy->GetAbsOrigin();
		vecTarget = vecEnemyPredicted;
		vecTarget += pEnemy->BodyTarget( vecPredicted );
		vecTarget -= vecOrigin;
	}

	float rx = XONTROLLER_RANDOM( -0.0625f, 0.0625f );
	float ry = XONTROLLER_RANDOM( -0.0625f, 0.0625f );
	float rz = XONTROLLER_RANDOM( -0.0625f, 0.0625f );
	Vector vecDir = ( vecTarget - vecSrc ).Normalized() + Vector( rx, ry, rz );

	QAngle angAngles;
	VectorAngles( vecDir, angAngles );

	Vector vecAngVelocity;
	vecAngVelocity.x = XONTROLLER_RANDOM( -720.0f, 720.0f );
	vecAngVelocity.y = XONTROLLER_RANDOM( -720.0f, 720.0f );
	vecAngVelocity.z = XONTROLLER_RANDOM( -720.0f, 720.0f );
#endif

	Vector vecVelocity = vecDir * 48.0f;

	CBlackMesaBaseDetonator *pDetonator = CBlackMesaBaseDetonator::Create( iDetenatorID, vecSrc, angAngles, vecVelocity, vecAngVelocity, this );
	if ( pDetonator )
	{
		variant_t value;
		value.SetEntity( pEnemy );
		pDetonator->AcceptInput( "SetTarget", this, this, value, 0 );
	}
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::CanTakeOwnershipOverSelectedPawn( CNPC_Xort *pPawn ) const
{
	if ( pPawn )
	{
		if ( pPawn->IsAlive() && pPawn->GetXortState() != CNPC_Xort::XORT_STATE_POSSESSED )
#ifdef _MSC_VER
		{
			if ( m_controlledPawnsList.Count() < m_iMindControlMaximumControlledPawns )
				return true;
		}
#else
			return m_controlledPawnsList.Count() < m_iMindControlMaximumControlledPawns;
#endif
	}

	return false;
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::IsMassCenterOfPhysicsObjectVisibleAtOffset( const CBaseEntity *pViewer, const CBaseEntity *pObject, Vector vecOffset ) const
{
#ifdef BMS_WIN32_SERVER
	if ( !pViewer )
		return false;
	if ( !pObject )
#else
	if ( !pViewer || !pObject )
#endif
		return false;

	IPhysicsObject *pPhysics = pObject->VPhysicsGetObject();
	if ( !pPhysics )
		return false;

	Vector vecEye = pViewer->GetViewOffset() + pViewer->GetAbsOrigin();

	Vector vecMassCenter;
	pPhysics->LocalToWorld( &vecMassCenter, pPhysics->GetMassCenterLocalSpace() );

	Vector vecDir = vecMassCenter - vecEye;
#ifdef BMS_WIN32_SERVER
	trace_t tr;
	UTIL_TraceLine( vecEye, vecEye + vecDir.Normalized() * 65536.0f, MASK_VISIBLE_AND_NPCS, pViewer, COLLISION_GROUP_NONE, &tr );
	if ( tr.m_pEnt == pObject )
	{
		tr.endpos += vecOffset;
		trace_t trBack;
		UTIL_TraceLine( tr.endpos, tr.startpos, MASK_VISIBLE_AND_NPCS, pObject, COLLISION_GROUP_NONE, &trBack );
		return trBack.m_pEnt == pViewer;
	}
	return false;
#else
	VectorNormalize( vecDir );

	trace_t tr;
	UTIL_TraceLine( vecEye, vecEye + vecDir * 65536.0f, MASK_VISIBLE_AND_NPCS, pViewer, COLLISION_GROUP_NONE, &tr );
	if ( tr.m_pEnt != pObject )
		return false;

	trace_t trBack;
	UTIL_TraceLine( tr.endpos + vecOffset, tr.startpos, MASK_VISIBLE_AND_NPCS, pObject, COLLISION_GROUP_NONE, &trBack );
	return trBack.m_pEnt == pViewer;
#endif
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::IsPhysicsObjectAvailableToBeSelected( const CNPC_Xontroller *pSelector, const CBaseEntity *pObject, float flRadius ) const
{
	if ( !pSelector )
		return false;

	if ( !pObject )
		return false;

	if ( !pObject->VPhysicsGetObject() )
		return false;

	bool bFound = false;
	CBaseEntity *pEntity;
	for ( CEntitySphereQuery sphere( pSelector->GetAbsOrigin(), flRadius, FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); !bFound && ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		CNPC_Xontroller *pOther = dynamic_cast<CNPC_Xontroller *>( pEntity );
		if ( !pOther )
			continue;

		for ( int i = 0; !bFound && i < pOther->m_selectedTelekinesisObjectsList.Count(); i++ )
		{
			bFound = ( pOther->m_selectedTelekinesisObjectsList[i] == pObject );
		}
	}

	return !bFound;
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::TelekinesisBeginWithSelectedObjects( void )
{
	if ( !m_pPhysicsMotionController )
	{
		m_pPhysicsMotionController = physenv->CreateMotionController( this );
	}

	for ( int i = m_selectedTelekinesisObjectsList.Count() - 1; i >= 0; i-- )
	{
		CBaseEntity *pObject = m_selectedTelekinesisObjectsList[i];
		if ( !pObject )
		{
			m_selectedTelekinesisObjectsList.Remove( i );
			continue;
		}

		pObject->EmitSound( "npc_sounds_xontroller.TelekinesisBegin" );
		m_pPhysicsMotionController->AttachObject( pObject->VPhysicsGetObject(), true );
		m_pPhysicsMotionController->WakeObjects();
		DispatchParticleEffect( "controller_obj_lift", PATTACH_ABSORIGIN_FOLLOW, pObject );
	}
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::TelekinesisDelayRequest( void )
{
	if ( m_bIsTelekinesisActionDelayed )
		return;

	int iThrowLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW );
	int iSmashLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH );
#ifdef _MSC_VER
	int iLayer = IsValidLayer( iThrowLayer ) ? iThrowLayer : iSmashLayer;

	if ( IsValidLayer( iLayer ) )
	{
		m_flTelekinesisDelayRequestTime = gpGlobals->curtime;
		m_bIsTelekinesisActionDelayed = true;
		SetLayerPlaybackRate( iLayer, 0.0f );
	}
#else
	int iLayer = !IsValidLayer( iThrowLayer ) ? iSmashLayer : iThrowLayer;

	if ( IsValidLayer( iLayer ) )
	{
		float flCurTime = gpGlobals->curtime;
		m_bIsTelekinesisActionDelayed = true;
		m_flTelekinesisDelayRequestTime = flCurTime;
		SetLayerPlaybackRate( iLayer, 0.0f );
	}
#endif
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::TelekinesisDelayUpdate( void )
{
#ifdef _MSC_VER
	if ( m_bIsTelekinesisActionDelayed && !( m_flTelekinesisDelayRequestDuration + m_flTelekinesisDelayRequestTime > gpGlobals->curtime ) )
#else
	if ( m_bIsTelekinesisActionDelayed && m_flTelekinesisDelayRequestTime + m_flTelekinesisDelayRequestDuration <= gpGlobals->curtime )
#endif
	{
		TelekinesisDelayTerminate();
	}
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::TelekinesisDelayTerminate( void )
{
	m_flTelekinesisDelayRequestDuration = 0.0f;

	if ( !m_bIsTelekinesisActionDelayed )
		return;

	int iThrowLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW );
	int iSmashLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH );
#ifdef _MSC_VER
	int iLayer = IsValidLayer( iThrowLayer ) ? iThrowLayer : iSmashLayer;
#else
	int iLayer = !IsValidLayer( iThrowLayer ) ? iSmashLayer : iThrowLayer;
#endif

	if ( IsValidLayer( iLayer ) )
	{
		SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
	}

	m_bIsTelekinesisActionDelayed = false;
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::TelekinesisEndWithSelectedObjects( void )
{
	for ( int i = m_selectedTelekinesisObjectsList.Count() - 1; i >= 0; i-- )
	{
		CBaseEntity *pObject = m_selectedTelekinesisObjectsList[i];
		if ( pObject )
		{
			StopParticleEffects( pObject );
		}
	}

	m_selectedTelekinesisObjectsList.RemoveAll();

	if ( m_pPhysicsMotionController )
	{
		m_pPhysicsMotionController->ClearObjects();
		physenv->DestroyMotionController( m_pPhysicsMotionController );
		m_pPhysicsMotionController = NULL;
	}
}

//-----------------------------------------------------------------------------
Vector CNPC_Xontroller::GetTelekinesisTargetPosition( void )
{
	Vector vecEye = GetAbsOrigin() + GetViewOffset();
	CBaseEntity *pEnemy = GetEnemy();

	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, STRING( m_strOverriddenTargetName ) );
	Vector vecTarget;
	if ( pTarget )
	{
		vecTarget = pTarget->GetAbsOrigin() + pTarget->GetViewOffset();
	}
	else if ( pEnemy )
	{
#ifdef _MSC_VER
		vecTarget = pEnemy->GetViewOffset() + pEnemy->GetAbsOrigin();
#else
		vecTarget = pEnemy->GetAbsOrigin() + pEnemy->GetViewOffset();
#endif
	}
	else
	{
		vecTarget = vecEye + BodyDirection3D() * 65536.0f;
	}

	vecTarget.z += 64.0f;
	return vecTarget;
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::TelekinesisThrowSelectedObjects( bool bSmash )
{
	Vector vecEye = GetAbsOrigin() + GetViewOffset();
	Vector vecTarget = GetTelekinesisTargetPosition();
	m_strOverriddenTargetName = NULL_STRING;

	for ( int i = m_selectedTelekinesisObjectsList.Count() - 1; i >= 0; i-- )
	{
		CBaseEntity *pObject = m_selectedTelekinesisObjectsList[i];
		if ( !pObject )
			continue;

		if ( bSmash )
		{
			vecTarget = pObject->CollisionProp()->WorldSpaceCenter();
			vecTarget.z -= 65536.0f;
		}

		Vector vecVelocity = ( vecTarget - pObject->CollisionProp()->WorldSpaceCenter() ).Normalized() * m_flTelekinesisThrowOrSmashImpulse;

		CBreakableProp *pProp = dynamic_cast<CBreakableProp *>( pObject );
		if ( pProp )
		{
			pProp->OnPhysGunDrop( NULL, LAUNCHED_BY_CANNON );
			pProp->SetInteraction( PROPINTER_PHYSGUN_FIRST_BREAK );
		}

		IPhysicsObject *pPhysics = pObject->VPhysicsGetObject();
		if ( pPhysics )
		{
			pPhysics->EnableDrag( false );
			pPhysics->SetVelocityInstantaneous( &vecVelocity, NULL );
			pPhysics->ApplyTorqueCenter( vecVelocity * ( 500.0f / ( pPhysics->GetMass() + 0.00012207031f ) ) );
		}
	}
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::ExecuteAvoidanceInDirection( const Vector &vecDirection )
{
	if ( gpGlobals->curtime < m_flNextDodgeAvailableTime )
		return;

	m_flNextDodgeAvailableTime = gpGlobals->curtime + sk_xontroller_dodge_span_abosolute_minimum.GetFloat();

	Vector vecDir = ( vecDirection + m_vecLastAvoidanceDirection * 0.5f ).Normalized();
	m_vecLastAvoidanceDirection = vecDir;

	vecDir *= ( GetMaxSpeed() * 1.5f );
	ApplyAbsVelocityImpulse( vecDir );

#ifdef BMS_WIN32_SERVER
	QAngle angVelocity = GetLocalAngularVelocity();
	angVelocity += QAngle( vecDir.y, vecDir.z, vecDir.x );
#else
	QAngle angVelocity = GetLocalAngularVelocity() + QAngle( vecDir.y, vecDir.z, vecDir.x );
#endif
	Vector2D vecPitchLimit = GetThetaPitchLimit();
	Vector2D vecRollLimit = GetThetaRollLimit();
	angVelocity.x = Clamp( angVelocity.x, vecPitchLimit.x, vecPitchLimit.y );
	angVelocity.y = Clamp( angVelocity.y, -90.0f, 90.0f );
	angVelocity.z = Clamp( angVelocity.z, vecRollLimit.x, vecRollLimit.y );
	SetLocalAngularVelocity( angVelocity );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::UpdateEnemyGunDirectionAvoidance( void )
{
	float flCurTime = gpGlobals->curtime;
	if ( flCurTime < m_flNextDodgeCheckTime )
		return;

	float flMinSpan = sk_xontroller_dodge_span_randomization_minimum.GetFloat();
	float flMaxSpan = sk_xontroller_dodge_span_randomization_maximum.GetFloat();
	m_flNextDodgeCheckTime = flCurTime + RandomFloat( flMinSpan, flMaxSpan );

	if ( sk_xontroller_dodge_chance.GetFloat() < RandomFloat( 0.0f, 1.0f ) )
		return;

	CBaseEntity *pEnemy = GetEnemyCombatCharacterPointer();
	if ( !pEnemy )
		pEnemy = UTIL_GetLocalPlayer();
	if ( !pEnemy )
		return;

#ifdef _MSC_VER
	Vector vecToMe = ( EyePosition() - pEnemy->EyePosition() ).Normalized();

	Vector vecForward, vecRight, vecUp;
	AngleVectors( pEnemy->EyeAngles(), &vecForward, &vecRight, &vecUp );

	if ( DotProduct( vecForward, vecToMe ) >= 0.9659258f && pEnemy->FVisible( this, MASK_BLOCKLOS ) )
	{
		Vector vecAvoidDir = ( vecRight * RandomFloat( -2.0f, 2.0f ) + vecUp * RandomFloat( -1.0f, 1.0f ) ).Normalized();
		ExecuteAvoidanceInDirection( vecAvoidDir );
	}
#else
	Vector vecToMe = EyePosition() - pEnemy->EyePosition();
#if defined( __GNUC__ ) && defined( __i386__ ) && !defined( DEBUG )
	// Retail GCC normalizes the Y, Z, X components in that order.
	float flInvLength;
	_SSE_RSqrtInline( vecToMe.y * vecToMe.y + vecToMe.z * vecToMe.z + vecToMe.x * vecToMe.x + 1.0e-10f, &flInvLength );
	vecToMe *= flInvLength;
#else
	vecToMe.NormalizeInPlace();
#endif
#line 1010

	Vector vecForward, vecRight, vecUp;
	AngleVectors( pEnemy->EyeAngles(), &vecForward, &vecRight, &vecUp );

	if ( DotProduct( vecToMe, vecForward ) >= 0.9659258f && pEnemy->FVisible( this, MASK_BLOCKLOS ) )
	{
		ExecuteAvoidanceInDirection( ( vecRight * RandomFloat( -2.0f, 2.0f ) + vecUp * RandomFloat( -1.0f, 1.0f ) ).Normalized() );
	}
#endif
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::GatherConditions( void )
{
	float flRadius = sk_xontroller_mind_control_radius.GetFloat();
	Vector vecOrigin = GetAbsOrigin();

	for ( int i = m_controlledPawnsList.Count() - 1; i >= 0; i-- )
	{
		CNPC_Xort *pPawn = m_controlledPawnsList[i];
		if ( !pPawn || !pPawn->IsAlive() )
		{
			m_controlledPawnsList.Remove( i );
			m_bPacifisticKiller = false;
		}

		if ( flRadius > 0.0f )
		{
			if ( pPawn )
			{
				if ( vecOrigin.DistTo( pPawn->GetAbsOrigin() ) > flRadius )
				{
					ReleasePawn( pPawn );
				}
			}
		}
	}

	UpdateEnemyGunDirectionAvoidance();

	BaseClass::GatherConditions();
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::NotifyAboutTelekinesisObject( const CBaseEntity *pObject, const Vector &vecTarget )
{
	CSoundEnt::InsertSound( SOUND_DANGER | SOUND_PHYSICS_DANGER | SOUND_MOVE_AWAY, GetAbsOrigin(), (int)( GetMaxSpeed() * 1.5f ), m_flTelekinesisAvoidanceCheckSpan * 4.0f, this );

	Vector vecObjectDir = ( vecTarget - pObject->WorldSpaceCenter() ).Normalized();
	Vector vecToMe = ( EyePosition() - pObject->WorldSpaceCenter() ).Normalized();

	QAngle angObject;
	VectorAngles( vecObjectDir, angObject );

	Vector vecRight, vecUp;
	AngleVectors( angObject, NULL, &vecRight, &vecUp );

	Vector vecSide = ( vecRight * RandomFloat( -1.0f, 1.0f ) + vecUp * RandomFloat( -1.0f, 1.0f ) ).Normalized();
#ifdef BMS_WIN32_SERVER
	Vector vecAway = vecToMe - vecObjectDir;
	VectorNormalize( vecAway );
#else
	Vector vecAway = ( vecToMe - vecObjectDir ).Normalized();
#endif

	ExecuteAvoidanceInDirection( RandomFloat( 0.0f, 1.0f ) < 0.5f ? vecAway : vecSide );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::UpdateTelekinesisAvoidanceBroadcast( void )
{
#ifdef _MSC_VER
	float flCurTime = gpGlobals->curtime;
	if ( m_flNextTelekinesisAvoidanceCheckTime > flCurTime + m_flTelekinesisAvoidanceCheckSpan )
		return;

	int iThrowLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW );
	int iSmashLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH );
	int iLayer = IsValidLayer( iThrowLayer ) ? iThrowLayer : iSmashLayer;

	if ( !IsValidLayer( iLayer ) )
		return;

	m_flNextTelekinesisAvoidanceCheckTime = flCurTime;
#else
	if ( m_flNextTelekinesisAvoidanceCheckTime > gpGlobals->curtime + m_flTelekinesisAvoidanceCheckSpan )
		return;

	int iThrowLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW );
	int iSmashLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH );
	int iLayer = !IsValidLayer( iThrowLayer ) ? iSmashLayer : iThrowLayer;

	if ( !IsValidLayer( iLayer ) )
		return;

	m_flNextTelekinesisAvoidanceCheckTime = gpGlobals->curtime;
#endif

	Vector vecTarget = GetTelekinesisTargetPosition();
	for ( int i = m_selectedTelekinesisObjectsList.Count() - 1; i >= 0; i-- )
	{
		CBaseEntity *pObject = m_selectedTelekinesisObjectsList[i];
		if ( !pObject )
			continue;

		Vector vecOrigin = pObject->GetAbsOrigin();
		Vector vecMins, vecMaxs;
		pObject->CollisionProp()->WorldSpaceSurroundingBounds( &vecMins, &vecMaxs );
#ifdef _MSC_VER
		vecMins -= vecOrigin;
		vecMaxs -= vecOrigin;
		vecMins -= Vector( 24.0f, 24.0f, 24.0f );
		vecMaxs += Vector( 24.0f, 24.0f, 24.0f );
#else
		vecMins = vecMins - vecOrigin - Vector( 24.0f, 24.0f, 24.0f );
		vecMaxs = vecMaxs + Vector( 24.0f, 24.0f, 24.0f ) - vecOrigin;
#endif

		trace_t tr;
		UTIL_TraceHull( vecOrigin, vecTarget, vecMins, vecMaxs, MASK_VISIBLE_AND_NPCS, pObject, COLLISION_GROUP_NONE, &tr );
		if ( tr.m_pEnt && !tr.m_pEnt->IsWorld() )
		{
			CNPC_Xontroller *pXontroller = dynamic_cast<CNPC_Xontroller *>( tr.m_pEnt );
			if ( pXontroller )
			{
				pXontroller->NotifyAboutTelekinesisObject( pObject, vecTarget );
			}
		}
	}
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HANDS:
		if ( !IsPlayingGesture( (Activity)ACT_XONTROLLER_ATTACK_HANDS ) )
			TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HEAD:
		if ( !IsPlayingGesture( (Activity)ACT_XONTROLLER_ATTACK_HEAD ) )
			TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS:
		if ( m_bTelekinesisHasRequestedDeferredDrop )
		{
			m_bTelekinesisHasRequestedDeferredDrop = false;
			TaskFail( NO_TASK_FAILURE );
			break;
		}
		TelekinesisDelayUpdate();
		UpdateTelekinesisAvoidanceBroadcast();
		if ( !IsPlayingGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW ) )
			TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS:
		if ( m_bTelekinesisHasRequestedDeferredDrop )
		{
			m_bTelekinesisHasRequestedDeferredDrop = false;
			TaskFail( NO_TASK_FAILURE );
			break;
		}
		TelekinesisDelayUpdate();
		if ( !IsPlayingGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH ) )
			TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_MIND_CONTROL_WAVE:
		if ( !IsPlayingGesture( (Activity)ACT_XONTROLLER_MIND_CONTROL ) )
			TaskComplete();
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::MindControlSelectPawns( int nCount, float flRadius )
{
	if ( m_controlledPawnsList.Count() >= m_iMindControlMaximumControlledPawns )
		return false;

#ifdef _MSC_VER
	nCount = Min( m_iMindControlMaximumControlledPawns - m_controlledPawnsList.Count(), nCount );
	if ( nCount <= 0 )
		return false;
#else
	int nSelect = MIN( nCount, m_iMindControlMaximumControlledPawns - m_controlledPawnsList.Count() );
	if ( nSelect <= 0 )
		return false;
#endif

	CHandle<CNPC_Xort> pawns[XONTROLLER_MAX_SELECTED];
	int nPawns = 0;

	CBaseEntity *pEntity;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), flRadius, FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		CNPC_Xort *pPawn = dynamic_cast<CNPC_Xort *>( pEntity );
		if ( !pPawn )
			continue;

		if ( !FVisible( pPawn, MASK_BLOCKLOS ) || pPawn->GetXortState() == CNPC_Xort::XORT_STATE_POSSESSED || !pPawn->IsAlive() )
			continue;

		bool bInclude = true;
		if ( m_bShouldSelectPreferredPawnsOnly )
		{
			string_t *pEnd = m_strPreferredPawnsGroups + m_iPreferredPawnsGroupsCount;
			bInclude = ( std::find_if( m_strPreferredPawnsGroups, pEnd, [=]( string_t strGroup ) { return !V_stricmp( STRING( pPawn->GetEntityName() ), STRING( strGroup ) ); } ) != pEnd );
		}
		if ( !bInclude )
			continue;

		pawns[nPawns] = pPawn;
		nPawns++;
	}

#ifdef _MSC_VER
	if ( nPawns <= 0 )
		return false;
#else
	if ( !nPawns )
		return false;
#endif

	if ( !m_iPreferredPawnsGroupsCount )
	{
		std::random_shuffle( pawns, pawns + nPawns );
	}
	else
	{
		CHandle<CNPC_Xort> *pPawnsEnd = pawns + nPawns;
		string_t *pBegin = m_strPreferredPawnsGroups;
		string_t *pEnd = m_strPreferredPawnsGroups + m_iPreferredPawnsGroupsCount;
		std::sort( pawns, pPawnsEnd, [=]( CHandle<CNPC_Xort> hFirst, CHandle<CNPC_Xort> hSecond )
		{
#ifdef _MSC_VER
			size_t iFirst = std::find_if( pBegin, pEnd, [=]( string_t strGroup ) { return !V_stricmp( STRING( hFirst->GetEntityName() ), STRING( strGroup ) ); } ) - pBegin;
			size_t iSecond = std::find_if( pBegin, pEnd, [=]( string_t strGroup ) { return !V_stricmp( STRING( hSecond->GetEntityName() ), STRING( strGroup ) ); } ) - pBegin;
			if ( iFirst == iSecond )
			{
				return ( GetAbsOrigin() - hFirst->GetAbsOrigin() ).LengthSqr() < ( GetAbsOrigin() - hSecond->GetAbsOrigin() ).LengthSqr();
			}

			return iFirst < iSecond;
#else
			string_t *pFirst = std::find_if( pBegin, pEnd, [=]( string_t strGroup ) { return !V_stricmp( STRING( hFirst->GetEntityName() ), STRING( strGroup ) ); } );
			string_t *pSecond = std::find_if( pBegin, pEnd, [=]( string_t strGroup ) { return !V_stricmp( STRING( hSecond->GetEntityName() ), STRING( strGroup ) ); } );
			if ( pFirst != pSecond )
				return pFirst < pSecond;

			return ( GetAbsOrigin() - hFirst->GetAbsOrigin() ).LengthSqr() < ( GetAbsOrigin() - hSecond->GetAbsOrigin() ).LengthSqr();
#endif
		} );
	}

#ifdef _MSC_VER
	m_selectedPawnsList.AddMultipleToTail( MIN( nCount, nPawns ), pawns );
#else
	m_selectedPawnsList.AddMultipleToTail( MIN( nSelect, nPawns ), pawns );
#endif
	return true;
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::TelekinesisSelectObjects( int nCount, float flMinimumWeight, float flMaximumWeight, float flRadius, bool bVisibleToEnemy )
{
	CHandle<CBaseEntity> objects[XONTROLLER_MAX_SELECTED];
	int nObjects = 0;

	CBaseEntity *pObject;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), flRadius, 0, PARTITION_ENGINE_SOLID_EDICTS ); ( pObject = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		if ( pObject->GetMoveType() != MOVETYPE_VPHYSICS )
			continue;

		IPhysicsObject *pPhysics = pObject->VPhysicsGetObject();
		if ( !pPhysics )
			continue;

		float flMass = pPhysics->GetMass();
		if ( flMass >= flMinimumWeight && flMass <= flMaximumWeight )
		{
			if ( !IsMassCenterOfPhysicsObjectVisibleAtOffset( this, pObject, Vector( 0.0f, 0.0f, 0.0f ) ) )
				continue;

			if ( bVisibleToEnemy && !IsMassCenterOfPhysicsObjectVisibleAtOffset( GetEnemy(), pObject, Vector( 0.0f, 0.0f, 256.0f ) ) )
				continue;

			if ( !IsPhysicsObjectAvailableToBeSelected( this, pObject, flRadius * 1.5f ) )
				continue;

			objects[nObjects] = pObject;
			nObjects++;
		}
	}

	m_selectedTelekinesisObjectsList.RemoveAll();
	if ( nObjects > 0 )
	{
		std::random_shuffle( objects, objects + nObjects );
		m_selectedTelekinesisObjectsList.AddMultipleToTail( MIN( nCount, nObjects ), objects );
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
#ifdef _MSC_VER
void CNPC_Xontroller::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_XEN_CONTROLLER_MATERIAL_GLOWING_ENABLE:
		m_bIsGlowing = true;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_MATERIAL_GLOWING_DISABLE:
		m_bIsGlowing = false;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_ENERGY_PROJECTILES_ENABLED:
		if ( m_bIsAttackModeEnergyProjectilesEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_CLUSTER_PROJECTILES_ENABLED:
		if ( m_bIsAttackModeClusterProjectilesEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_MIND_CONTROL_ENABLED:
		if ( m_bIsAttackModeMindControlEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_THROW_ENABLED:
		if ( m_bIsAttackModeTelekinesisThrowEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_SMASH_ENABLED:
		if ( m_bIsAttackModeTelekinesisSmashEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_SUCCESS:
		m_outputEventOnScriptedTelekinesisSuccess.FireOutput( this, this );
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_FAILURE:
		m_outputEventOnScriptedTelekinesisFailure.FireOutput( this, this );
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_SUCCESS:
		m_outputEventOnScriptedMindControlSuccess.FireOutput( this, this );
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_FAILURE:
		m_outputEventOnScriptedMindControlFailure.FireOutput( this, this );
		TaskComplete();
		return;

	case TASK_ANNOUNCE_ATTACK:
		CSoundEnt::InsertSound( SOUND_COMBAT | SOUND_DANGER | SOUND_MOVE_AWAY, GetAbsOrigin(), 256, 2.5f, this );
		EmitSound( "npc_sounds_alien_controller.Alert" );
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HANDS:
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_ATTACK_HANDS );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( NO_TASK_FAILURE );
				return;
			}

			SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );
		}
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HEAD:
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_ATTACK_HEAD );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( NO_TASK_FAILURE );
				return;
			}

			SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );
		}
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS:
		if ( m_selectedTelekinesisObjectsList.Count() )
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW, true );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( NO_TASK_FAILURE );
				return;
			}
			SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );
			m_flTelekinesisDelayRequestDuration = pTask->flTaskData;
			DevMsg( "TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS: %f\n", m_flTelekinesisDelayRequestDuration );
			return;
		}

		TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS:
		if ( m_selectedTelekinesisObjectsList.Count() )
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH, true );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( NO_TASK_FAILURE );
				return;
			}
			SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );
			m_flTelekinesisDelayRequestDuration = pTask->flTaskData;
			DevMsg( "TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS: %f\n", m_flTelekinesisDelayRequestDuration );
			return;
		}

		TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_MINIMUM_WEIGHT:
		m_flTelekinesisMinimumWeight = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_MAXIMUM_WEIGHT:
		m_flTelekinesisMaximumWeight = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_SEARCH_RADIUS:
		m_flTelekinesisSearchRadius = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_LIFT_FORCE:
		m_flTelekinesisLiftForce = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_THROW_OR_SMASH_IMPULSE:
		m_flTelekinesisThrowOrSmashImpulse = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_THROW:
		if ( TelekinesisSelectObjects( (int)pTask->flTaskData, m_flTelekinesisMinimumWeight, m_flTelekinesisMaximumWeight, m_flTelekinesisSearchRadius, true ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_SMASH:
		if ( TelekinesisSelectObjects( (int)pTask->flTaskData, m_flTelekinesisMinimumWeight, m_flTelekinesisMaximumWeight, m_flTelekinesisSearchRadius, false ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SET_SEARCH_RADIUS:
		m_flMindControlSearchRadius = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SET_MAXIMUM_CONTROLLED_PAWNS:
		m_iMindControlMaximumControlledPawns = (int)pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS:
		if ( MindControlSelectPawns( (int)pTask->flTaskData, m_flTelekinesisSearchRadius ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_MIND_CONTROL_WAVE:
		if ( m_selectedPawnsList.Count() )
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_MIND_CONTROL, true );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( NO_TASK_FAILURE );
				return;
			}
			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );
			return;
		}

		TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_HAS_OWNERSHIP_OVER_PAWNS:
		if ( m_controlledPawnsList.Count() )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	default:
		BaseClass::StartTask( pTask );
		return;
	}
}

#else
void CNPC_Xontroller::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_ENERGY_PROJECTILES_ENABLED:
		if ( m_bIsAttackModeEnergyProjectilesEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_CLUSTER_PROJECTILES_ENABLED:
		if ( m_bIsAttackModeClusterProjectilesEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_MIND_CONTROL_ENABLED:
		if ( m_bIsAttackModeMindControlEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_THROW_ENABLED:
		if ( m_bIsAttackModeTelekinesisThrowEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_SMASH_ENABLED:
		if ( m_bIsAttackModeTelekinesisSmashEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_SUCCESS:
		m_outputEventOnScriptedTelekinesisSuccess.FireOutput( this, this );
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_FAILURE:
		m_outputEventOnScriptedTelekinesisFailure.FireOutput( this, this );
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_SUCCESS:
		m_outputEventOnScriptedMindControlSuccess.FireOutput( this, this );
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_FAILURE:
		m_outputEventOnScriptedMindControlFailure.FireOutput( this, this );
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_MATERIAL_GLOWING_ENABLE:
		if ( !m_bIsGlowing )
			m_bIsGlowing = true;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_MATERIAL_GLOWING_DISABLE:
		if ( m_bIsGlowing )
			m_bIsGlowing = false;
		TaskComplete();
		return;

	case TASK_ANNOUNCE_ATTACK:
		CSoundEnt::InsertSound( SOUND_COMBAT | SOUND_DANGER | SOUND_MOVE_AWAY, GetAbsOrigin(), 256, 2.5f, this );
		EmitSound( "npc_sounds_alien_controller.Alert" );
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HANDS:
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_ATTACK_HANDS );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( NO_TASK_FAILURE );
				return;
			}

			SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );
		}
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HEAD:
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_ATTACK_HEAD );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( NO_TASK_FAILURE );
				return;
			}

			SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );
		}
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_MINIMUM_WEIGHT:
		m_flTelekinesisMinimumWeight = pTask->flTaskData;
		break;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_MAXIMUM_WEIGHT:
		m_flTelekinesisMaximumWeight = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_SEARCH_RADIUS:
		m_flTelekinesisSearchRadius = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_LIFT_FORCE:
		m_flTelekinesisLiftForce = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_THROW_OR_SMASH_IMPULSE:
		m_flTelekinesisThrowOrSmashImpulse = pTask->flTaskData;
		break;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_THROW:
		if ( TelekinesisSelectObjects( (int)pTask->flTaskData, m_flTelekinesisMinimumWeight, m_flTelekinesisMaximumWeight, m_flTelekinesisSearchRadius, true ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_SMASH:
		if ( TelekinesisSelectObjects( (int)pTask->flTaskData, m_flTelekinesisMinimumWeight, m_flTelekinesisMaximumWeight, m_flTelekinesisSearchRadius, false ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS:
		if ( m_selectedTelekinesisObjectsList.Count() )
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW, true );
			if ( IsValidLayer( iLayer ) )
			{
				SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
				SetLayerWeight( iLayer, 1.0f );
				SetLayerPriority( iLayer, 1 );
				m_flTelekinesisDelayRequestDuration = pTask->flTaskData;
				DevMsg( "TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS: %f\n", m_flTelekinesisDelayRequestDuration );
				return;
			}
		}

		TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS:
		if ( m_selectedTelekinesisObjectsList.Count() )
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH, true );
			if ( IsValidLayer( iLayer ) )
			{
				SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
				SetLayerWeight( iLayer, 1.0f );
				SetLayerPriority( iLayer, 1 );
				m_flTelekinesisDelayRequestDuration = pTask->flTaskData;
				DevMsg( "TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS: %f\n", m_flTelekinesisDelayRequestDuration );
				return;
			}
		}

		TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SET_SEARCH_RADIUS:
		m_flMindControlSearchRadius = pTask->flTaskData;
		TaskComplete();
		return;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SET_MAXIMUM_CONTROLLED_PAWNS:
		m_iMindControlMaximumControlledPawns = (int)pTask->flTaskData;
		break;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS:
		if ( MindControlSelectPawns( (int)pTask->flTaskData, m_flTelekinesisSearchRadius ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_MIND_CONTROL_WAVE:
		if ( m_selectedPawnsList.Count() )
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_MIND_CONTROL, true );
			if ( IsValidLayer( iLayer ) )
			{
				SetLayerWeight( iLayer, 1.0f );
				SetLayerPriority( iLayer, 1 );
				return;
			}
		}

		TaskFail( NO_TASK_FAILURE );
		return;

	case TASK_XEN_CONTROLLER_CHECK_HAS_OWNERSHIP_OVER_PAWNS:
		if ( !m_controlledPawnsList.Count() )
			TaskFail( NO_TASK_FAILURE );
		else
			TaskComplete();
		return;

	default:
		BaseClass::StartTask( pTask );
		return;
	}
	TaskComplete();
}

#endif
//-----------------------------------------------------------------------------
void CNPC_Xontroller::TakeOwnershipOverSelectedPawns( void )
{
	for ( int i = m_selectedPawnsList.Count() - 1; i >= 0; i-- )
	{
		CNPC_Xort *pPawn = m_selectedPawnsList[i];
		if ( CanTakeOwnershipOverSelectedPawn( pPawn ) )
		{
			pPawn->SetAlienControllerOwner( this );
			m_controlledPawnsList.AddToTail( pPawn );
			m_bHadSomeoneInPossession = true;
		}
	}

	m_selectedPawnsList.RemoveAll();
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( nEvent == AE_XONTROLLER_SPAWN_SMALL_ENERGY_BALL )
	{
		ShootEnergyBall( pEvent->options, false );
	}
	else if ( nEvent == AE_XONTROLLER_SPAWN_THUNDERBALL )
	{
		ShootEnergyBall( pEvent->options, true );
	}
	else if ( nEvent == AE_XONTROLLER_LIFT_SELECTED_OBJECTS )
	{
		TelekinesisBeginWithSelectedObjects();
	}
	else if ( nEvent == AE_XONTROLLER_TELEKINESIS_DELAY )
	{
		TelekinesisDelayRequest();
	}
	else if ( nEvent == AE_XONTROLLER_THROW_SELECTED_OBJECTS )
	{
		TelekinesisThrowSelectedObjects( false );
		TelekinesisEndWithSelectedObjects();
	}
	else if ( nEvent == AE_XONTROLLER_SMASH_SELECTED_OBJECTS )
	{
		TelekinesisThrowSelectedObjects( true );
		TelekinesisEndWithSelectedObjects();
	}
	else if ( nEvent == AE_XONTROLLER_MIND_CONTROL_WAVE )
	{
		TakeOwnershipOverSelectedPawns();
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::MindControlSelectPawnsByName( const string_t &strName, CUtlVector< CHandle<CNPC_Xort> > &pawns, CBaseEntity *pActivator, CBaseEntity *pCaller )
{
	pawns.RemoveAll();
	if ( strName != NULL_STRING )
	{
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = gEntList.FindEntityByName( pEntity, strName, this, pActivator, pCaller ) ) != NULL )
		{
			CNPC_Xort *pPawn = dynamic_cast<CNPC_Xort *>( pEntity );
			if ( pPawn )
			{
				pawns.AddToTail( pPawn );
			}
		}
	}

	return pawns.Count() != 0;
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputMindControlRelease( inputdata_t &inputdata )
{
	CUtlVector< CHandle<CNPC_Xort> > pawns;
	if ( !MindControlSelectPawnsByName( inputdata.value.StringID(), pawns, inputdata.pActivator, inputdata.pCaller ) )
		return;

	for ( int i = pawns.Count() - 1; i >= 0; i-- )
	{
		ReleasePawn( pawns[i] );
	}
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::TelekinesisSelectObjectsByName( const string_t &strName, CUtlVector<EHANDLE> &objects, CBaseEntity *pActivator, CBaseEntity *pCaller )
{
	objects.RemoveAll();
	if ( strName != NULL_STRING )
	{
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = gEntList.FindEntityByName( pEntity, strName, this, pActivator, pCaller ) ) != NULL )
		{
			if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS && pEntity->VPhysicsGetObject() )
			{
				objects.AddToTail( pEntity );
			}
		}
	}

	return objects.Count() != 0;
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputTelekinesisDeferredObjectsAppend( inputdata_t &inputdata )
{
	CUtlVector<EHANDLE> objects;
	if ( !TelekinesisSelectObjectsByName( inputdata.value.StringID(), objects, inputdata.pActivator, inputdata.pCaller ) )
		return;

	m_deferredTelekinesisObjectsList.AddVectorToTail( objects );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::Activate( void )
{
	BaseClass::Activate();

	string_t *pBegin = m_strPreferredPawnsGroups;
	string_t *pEnd = m_strPreferredPawnsGroups + ARRAYSIZE( m_strPreferredPawnsGroups );
	std::stable_sort( pBegin, pEnd, []( string_t strFirst, string_t strSecond ) { return strFirst != NULL_STRING; } );
	m_iPreferredPawnsGroupsCount = std::find( pBegin, pEnd, NULL_STRING ) - pBegin;
}

#ifdef _MSC_VER
static const char s_pszTelekinesisThrowScript[] =
#else
static const char *s_pszTelekinesisThrowScript =
#endif
	"\"Root\"\n{\n\"Sequence\"\n{\n\"Succeeder\"\n{\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_TELEKINESIS_SET_LIFT_FORCE\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_TELEKINESIS_SET_THROW_OR_SMASH_IMPULSE\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_ANNOUNCE_ATTACK\"\n\"Data\" \"0.0\"\n}\n"
	"\"Selector\"\n{\n\"Interrupter\"\n{\n\"CheckAgainst\"\n\"COND_HEAVY_DAMAGE\"\n\"ClearOnInterrupted\" \"COND_HEAVY_DAMAGE\"\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_SUCCESS\"\n\"Data\" \"0.0\"\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_FAILURE\"\n\"Data\" \"0.0\"\n}\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_RESET_TO_MAIN_BEHAVIOR_TREE\"\n\"Data\" \"0.0\"\n}\n}\n}\n";

#ifdef _MSC_VER
static const char s_pszTelekinesisSmashScript[] =
#else
static const char *s_pszTelekinesisSmashScript =
#endif
	"\"Root\"\n{\n\"Sequence\"\n{\n\"Succeeder\"\n{\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_TELEKINESIS_SET_LIFT_FORCE\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_TELEKINESIS_SET_THROW_OR_SMASH_IMPULSE\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_ANNOUNCE_ATTACK\"\n\"Data\" \"0.0\"\n}\n"
	"\"Selector\"\n{\n\"Interrupter\"\n{\n\"CheckAgainst\"\n\"COND_HEAVY_DAMAGE\"\n\"ClearOnInterrupted\" \"COND_HEAVY_DAMAGE\"\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_SUCCESS\"\n\"Data\" \"0.0\"\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_FAILURE\"\n\"Data\" \"0.0\"\n}\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_RESET_TO_MAIN_BEHAVIOR_TREE\"\n\"Data\" \"0.0\"\n}\n}\n}\n";

#ifdef _MSC_VER
static const char s_pszMindControlScript[] =
#else
static const char *s_pszMindControlScript =
#endif
	"\"Root\"\n{\n\"Sequence\"\n{\n\"Succeeder\"\n{\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_ANNOUNCE_ATTACK\"\n\"Data\" \"0.0\"\n}\n"
	"\"Selector\"\n{\n\"Interrupter\"\n{\n\"CheckAgainst\"\n\"COND_HEAVY_DAMAGE\"\n\"ClearOnInterrupted\" \"COND_HEAVY_DAMAGE\"\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_ATTACK_OVERLAY_MIND_CONTROL_WAVE\"\n\"Data\" \"0.0\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_SUCCESS\"\n\"Data\" \"0.0\"\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_FAILURE\"\n\"Data\" \"0.0\"\n}\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_RESET_TO_MAIN_BEHAVIOR_TREE\"\n\"Data\" \"0.0\"\n}\n}\n}\n";

//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputTelekinesisThrowObjects( inputdata_t &inputdata )
{
	CUtlVector<EHANDLE> objects;
	if ( !TelekinesisSelectObjectsByName( inputdata.value.StringID(), objects, inputdata.pActivator, inputdata.pCaller ) )
		return;

	m_selectedTelekinesisObjectsList = objects;

	char szScript[8192];
	V_memset( szScript, 0, sizeof( szScript ) );
	V_snprintf( szScript, sizeof( szScript ), s_pszTelekinesisThrowScript, m_flPreparedLiftForce, m_flPreparedThrowOrSmashImpulse, m_flPreparedDelayDuration );

	KeyValues *pKeyValues = new KeyValues( "InputScript" );
	pKeyValues->LoadFromBuffer( "InputScript", szScript );
	SwitchToSecondaryBehaviorTreeScript( pKeyValues );
	pKeyValues->deleteThis();
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputTelekinesisSmashObjects( inputdata_t &inputdata )
{
	CUtlVector<EHANDLE> objects;
	if ( !TelekinesisSelectObjectsByName( inputdata.value.StringID(), objects, inputdata.pActivator, inputdata.pCaller ) )
		return;

	m_selectedTelekinesisObjectsList = objects;

	char szScript[8192];
	V_memset( szScript, 0, sizeof( szScript ) );
	V_snprintf( szScript, sizeof( szScript ), s_pszTelekinesisSmashScript, m_flPreparedLiftForce, m_flPreparedThrowOrSmashImpulse, m_flPreparedDelayDuration );

	KeyValues *pKeyValues = new KeyValues( "InputScript" );
	pKeyValues->LoadFromBuffer( "InputScript", szScript );
	SwitchToSecondaryBehaviorTreeScript( pKeyValues );
	pKeyValues->deleteThis();
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputTelekinesisDeferredObjectsThrow( inputdata_t &inputdata )
{
	if ( !m_deferredTelekinesisObjectsList.Count() )
		return;

	m_selectedTelekinesisObjectsList = m_deferredTelekinesisObjectsList;
	m_deferredTelekinesisObjectsList.RemoveAll();

	char szScript[8192];
	V_memset( szScript, 0, sizeof( szScript ) );
	V_snprintf( szScript, sizeof( szScript ), s_pszTelekinesisThrowScript, m_flPreparedLiftForce, m_flPreparedThrowOrSmashImpulse, m_flPreparedDelayDuration );

	KeyValues *pKeyValues = new KeyValues( "InputScript" );
	pKeyValues->LoadFromBuffer( "InputScript", szScript );
	SwitchToSecondaryBehaviorTreeScript( pKeyValues );
	pKeyValues->deleteThis();
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputTelekinesisDeferredObjectsSmash( inputdata_t &inputdata )
{
	if ( !m_deferredTelekinesisObjectsList.Count() )
		return;

	m_selectedTelekinesisObjectsList = m_deferredTelekinesisObjectsList;
	m_deferredTelekinesisObjectsList.RemoveAll();

	char szScript[8192];
	V_memset( szScript, 0, sizeof( szScript ) );
	V_snprintf( szScript, sizeof( szScript ), s_pszTelekinesisSmashScript, m_flPreparedLiftForce, m_flPreparedThrowOrSmashImpulse, m_flPreparedDelayDuration );

	KeyValues *pKeyValues = new KeyValues( "InputScript" );
	pKeyValues->LoadFromBuffer( "InputScript", szScript );
	SwitchToSecondaryBehaviorTreeScript( pKeyValues );
	pKeyValues->deleteThis();
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputMindControlTake( inputdata_t &inputdata )
{
	CUtlVector< CHandle<CNPC_Xort> > pawns;
	if ( !MindControlSelectPawnsByName( inputdata.value.StringID(), pawns, inputdata.pActivator, inputdata.pCaller ) )
		return;

	m_selectedPawnsList = pawns;

	KeyValues *pKeyValues = new KeyValues( "InputScript" );
	pKeyValues->LoadFromBuffer( "InputScript", s_pszMindControlScript );
	SwitchToSecondaryBehaviorTreeScript( pKeyValues );
	pKeyValues->deleteThis();
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::Spawn( void )
{
	Precache();
	SetModel( STRING( GetModelName() ) );

	BaseClass::Spawn();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetHullType( HULL_WIDE_HUMAN );
	SetHullSizeNormal();
	SetDefaultEyeOffset();
	m_flFieldOfView = -0.7f;
	SetBloodColor( BLOOD_COLOR_GREEN );
	m_iHealth = sk_xontroller_health.GetInt();
	m_flNextAttack = 0.0f;
	SetSpeed( 450.0f );
	AddSpawnFlags( SF_NPC_LONG_RANGE );
	CapabilitiesAdd( bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_FRIENDLY_DMG_IMMUNE | bits_CAP_SQUAD | bits_CAP_NO_HIT_SQUADMATES );
	CollisionProp()->SetSurroundingBoundsType( USE_ROTATION_EXPANDED_SEQUENCE_BOUNDS );

	NPCInit();

	SetDistLook( 4096.0f );
	m_bIsGlowing = false;
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::Event_Killed( const CTakeDamageInfo &info )
{
	for ( int i = m_controlledPawnsList.Count() - 1; i >= 0; i-- )
	{
		CNPC_Xort *pPawn = m_controlledPawnsList[i];
		if ( pPawn && pPawn->IsAlive() )
		{
			pPawn->NotifyAboutAlienControllerOwnerRelease( this );
		}
	}

	m_controlledPawnsList.RemoveAll();
	TelekinesisEndWithSelectedObjects();
	StopParticleEffects( this );
	m_bIsGlowing = false;

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
#line 2142

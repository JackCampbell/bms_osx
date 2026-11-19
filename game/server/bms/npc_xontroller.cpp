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
#include "npc_xort.h"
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

#define XONTROLLER_PREFERRED_PAWNS_GROUPS	16
#define XONTROLLER_MAX_SELECTED				512

#define XONTROLLER_RANDOM( flMin, flMax )	( ( flMin ) + ( ( flMax ) - ( flMin ) ) * rand() / (float)RAND_MAX )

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

//-----------------------------------------------------------------------------
class CAI_XontrollerBase : public CAI_BaseFlyer
{
	DECLARE_CLASS( CAI_XontrollerBase, CAI_BaseFlyer );
	DECLARE_DATADESC();
};

typedef CAI_BehaviorTreeHost<CAI_XontrollerBase> CNPC_Xontroller_BehaviorTreeHost;

//-----------------------------------------------------------------------------
// sizeof 0x1044; IMotionEvent at 0xeac
//-----------------------------------------------------------------------------
class CNPC_Xontroller : public CNPC_Xontroller_BehaviorTreeHost, public IMotionEvent
{
	DECLARE_CLASS( CNPC_Xontroller, CNPC_Xontroller_BehaviorTreeHost );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	enum
	{
		TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HANDS = BaseClass::NEXT_TASK,
		TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HEAD,
		TASK_XEN_CONTROLLER_TELEKINESIS_SET_MINIMUM_WEIGHT,
		TASK_XEN_CONTROLLER_TELEKINESIS_SET_MAXIMUM_WEIGHT,
		TASK_XEN_CONTROLLER_TELEKINESIS_SET_SEARCH_RADIUS,
		TASK_XEN_CONTROLLER_TELEKINESIS_SET_LIFT_FORCE,
		TASK_XEN_CONTROLLER_TELEKINESIS_SET_THROW_OR_SMASH_IMPULSE,
		TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_THROW,
		TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_SMASH,
		TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_BY_NAME,
		TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS,
		TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS,
		TASK_XEN_CONTROLLER_MIND_CONTROL_SET_SEARCH_RADIUS,
		TASK_XEN_CONTROLLER_MIND_CONTROL_SET_MAXIMUM_CONTROLLED_PAWNS,
		TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS,
		TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS_BY_NAME,
		TASK_XEN_CONTROLLER_ATTACK_OVERLAY_MIND_CONTROL_WAVE,
		TASK_XEN_CONTROLLER_CHECK_HAS_OWNERSHIP_OVER_PAWNS,
		TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_SUCCESS,
		TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_FAILURE,
		TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_SUCCESS,
		TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_FAILURE,
		TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_ENERGY_PROJECTILES_ENABLED,
		TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_CLUSTER_PROJECTILES_ENABLED,
		TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_MIND_CONTROL_ENABLED,
		TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_THROW_ENABLED,
		TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_SMASH_ENABLED,
		TASK_XEN_CONTROLLER_MATERIAL_GLOWING_ENABLE,
		TASK_XEN_CONTROLLER_MATERIAL_GLOWING_DISABLE,
		NEXT_TASK,
	};

	CNPC_Xontroller()
		: m_flPreparedLiftForce( 128.0f ),
		m_flPreparedThrowOrSmashImpulse( 1024.0f ),
		m_flPreparedDelayDuration( 0.0f ),
		m_bTelekinesisHasRequestedDeferredDrop( false ),
		m_strOverriddenTargetName( NULL_STRING ),
		m_flFlightForwardWeightTarget( 0.0f ),
		m_flFlightUpWeightTarget( 0.0f ),
		m_flFlightForwardWeightPrevious( 0.0f ),
		m_flFlightUpWeightPrevious( 0.0f ),
		m_flFlightWeightInterpolationDurationTime( 0.1875f ),
		m_flFlightWeightStartingTimeUpdate( 0.0f ),
		m_flFlightWeightNextTimeUpdate( 0.0f ),
		m_flTelekinesisMinimumWeight( 10.0f ),
		m_flTelekinesisMaximumWeight( 30000.0f ),
		m_flTelekinesisSearchRadius( 512.0f ),
		m_flTelekinesisThrowOrSmashImpulse( 1024.0f ),
		m_flMindControlSearchRadius( 512.0f ),
		m_iMindControlMaximumControlledPawns( 4 ),
		m_flNextPainSoundTime( 0.0f ),
		m_bIsTelekinesisActionDelayed( false ),
		m_flTelekinesisDelayRequestTime( 0.0f ),
		m_flTelekinesisDelayRequestDuration( 0.0f ),
		m_flTelekinesisLiftForce( 128.0f ),
		m_flLastTakeDamageTime( 0.0f ),
		m_flTakeDamageAccumulationDuration( 0.109375f ),
		m_flAccumulatedDamage( 0.0f ),
		m_flNextTelekinesisAvoidanceCheckTime( 0.0f ),
		m_flTelekinesisAvoidanceCheckSpan( 0.125f ),
		m_vecLastAvoidanceDirection( 0.0f, 0.0f, 1.0f ),
		m_iPreferredPawnsGroupsCount( 0 ),
		m_bShouldSelectPreferredPawnsOnly( false ),
		m_bIsAttackModeEnergyProjectilesEnabled( true ),
		m_bIsAttackModeClusterProjectilesEnabled( true ),
		m_bIsAttackModeMindControlEnabled( true ),
		m_bIsAttackModeTelekinesisThrowEnabled( true ),
		m_bIsAttackModeTelekinesisSmashEnabled( true ),
		m_bAreOtherAttacksDisabledDuringMindControl( false ),
		m_flNextDodgeAvailableTime( 0.0f ),
		m_flNextDodgeCheckTime( 0.0f ),
		m_flNextObstacleCheckTime( 0.0f ),
		m_pPhysicsMotionController( NULL ),
		m_bHadSomeoneInPossession( false ),
		m_bPacifisticKiller( true )
	{
	}

	virtual void		Spawn( void );
	virtual void		Precache( void );
	virtual void		Activate( void );
	virtual Class_T		Classify()						{ return CLASS_ALIEN_CONTROLLER; }
	virtual int			OnTakeDamage( const CTakeDamageInfo &info );
	virtual void		Event_Killed( const CTakeDamageInfo &info );
	virtual void		HandleAnimEvent( animevent_t *pEvent );
	virtual void		GatherConditions( void );
	virtual void		StartTask( const Task_t *pTask );
	virtual void		RunTask( const Task_t *pTask );
	virtual void		ClearCondition( int iCondition );
	virtual int			GetSoundInterests()				{ return SOUND_WORLD | SOUND_COMBAT | SOUND_PLAYER | SOUND_DANGER | SOUND_PHYSICS_DANGER | SOUND_BULLET_IMPACT | SOUND_MOVE_AWAY | SOUND_CARCASS; }
	virtual void		DeathSound( const CTakeDamageInfo &info );
	virtual void		IdleSound( void );
	virtual void		PainSound( const CTakeDamageInfo &info );
	virtual bool		OverrideMove( float flInterval );
	virtual int			RangeAttack1Conditions( float flDot, float flDist );
	virtual bool		IsHeavyDamage( const CTakeDamageInfo &info );

	virtual float		GetCeilingDistance( void )		{ return 96.0f; }
	virtual float		GetGroundDistance( void )		{ return 64.0f; }
	virtual void		ComputeIdealPosition( Vector &vecIdeal );
	virtual void		UpdateAnimations( void );
	virtual float		GetMaxSpeed( void );
	virtual Vector		GetLinearAccel( void );
	virtual Vector2D	GetThetaPitchLimit( void )		{ return Vector2D( -11.25f, 22.5f ); }
	virtual Vector2D	GetThetaRollLimit( void )		{ return Vector2D( -22.5f, 15.0f ); }
	virtual Vector		GetMaxAngularAccel( void )		{ return Vector( 112.5f, 270.0f, 112.5f ); }

	virtual void		BehaviorTreeNodeInitialize( int iTaskId, float flTaskData, const string_t &strTaskData );
	virtual BehaviorResult_e BehaviorTreeNodeUpdate( int iTaskId, float flTaskData, const string_t &strTaskData );
	virtual void		BehaviorTreeNodeShutdown( int iTaskId, float flTaskData, const string_t &strTaskData, BehaviorResult_e result );

	virtual simresult_e	Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular );

	bool				IsKillerPacifistic();

	void				InputTelekinesisPrepareLiftForce( inputdata_t &inputdata )				{ m_flPreparedLiftForce = inputdata.value.Float(); }
	void				InputTelekinesisPrepareThrowOrSmashImpulse( inputdata_t &inputdata )	{ m_flPreparedThrowOrSmashImpulse = inputdata.value.Float(); }
	void				InputTelekinesisPrepareDelayDuration( inputdata_t &inputdata )			{ m_flPreparedDelayDuration = inputdata.value.Float(); }
	void				InputTelekinesisThrowObjects( inputdata_t &inputdata );
	void				InputTelekinesisSmashObjects( inputdata_t &inputdata );
	void				InputTelekinesisTerminateDelay( inputdata_t &inputdata )				{ TelekinesisDelayTerminate(); }
	void				InputTelekinesisTerminateAction( inputdata_t &inputdata );
	void				InputTelekinesisPushOverriddenTarget( inputdata_t &inputdata );
	void				InputTelekinesisDeferredObjectsClear( inputdata_t &inputdata )			{ m_deferredTelekinesisObjectsList.RemoveAll(); }
	void				InputTelekinesisDeferredObjectsAppend( inputdata_t &inputdata );
	void				InputTelekinesisDeferredObjectsThrow( inputdata_t &inputdata );
	void				InputTelekinesisDeferredObjectsSmash( inputdata_t &inputdata );
	void				InputMindControlTake( inputdata_t &inputdata );
	void				InputMindControlRelease( inputdata_t &inputdata );
	void				InputSetAttackModeEnergyProjectilesEnabled( inputdata_t &inputdata )	{ m_bIsAttackModeEnergyProjectilesEnabled = inputdata.value.Bool(); }
	void				InputSetAttackModeClusterProjectilesEnabled( inputdata_t &inputdata )	{ m_bIsAttackModeClusterProjectilesEnabled = inputdata.value.Bool(); }
	void				InputSetAttackModeMindControlEnabled( inputdata_t &inputdata )			{ m_bIsAttackModeMindControlEnabled = inputdata.value.Bool(); }
	void				InputSetAttackModeTelekinesisThrowEnabled( inputdata_t &inputdata )		{ m_bIsAttackModeTelekinesisThrowEnabled = inputdata.value.Bool(); }
	void				InputSetAttackModeTelekinesisSmashEnabled( inputdata_t &inputdata )		{ m_bIsAttackModeTelekinesisSmashEnabled = inputdata.value.Bool(); }

	DEFINE_CUSTOM_AI;	// schedule loader 0xeb0

private:
	void				UpdateMovementGesture( Activity activity, float flWeight );
	void				UpdateMovementGestureWeights( void );
	void				ShootEnergyBall( const char *pszAttachment, int bThunderball );

	bool				CanTakeOwnershipOverSelectedPawn( CNPC_Xort *pPawn ) const
	{
		if ( !pPawn || !pPawn->IsAlive() || pPawn->GetXortState() == CNPC_Xort::XORT_STATE_POSSESSED )
			return false;

		return m_controlledPawnsList.Count() < m_iMindControlMaximumControlledPawns;
	}

	bool				MindControlSelectPawns( int nCount, float flRadius );
	bool				MindControlSelectPawnsByName( const string_t &strName, CUtlVector< CHandle<CNPC_Xort> > &pawns, CBaseEntity *pActivator, CBaseEntity *pCaller );
	void				TakeOwnershipOverSelectedPawns( void );
	bool				ReleasePawn( CNPC_Xort *pPawn );

	bool				IsMassCenterOfPhysicsObjectVisibleAtOffset( const CBaseEntity *pViewer, const CBaseEntity *pObject, Vector vecOffset ) const;
	bool				IsPhysicsObjectAvailableToBeSelected( const CNPC_Xontroller *pSelector, const CBaseEntity *pObject, float flRadius ) const;
	bool				TelekinesisSelectObjects( int nCount, float flMinimumWeight, float flMaximumWeight, float flRadius, bool bVisibleToEnemy );
	bool				TelekinesisSelectObjectsByName( const string_t &strName, CUtlVector<EHANDLE> &objects, CBaseEntity *pActivator, CBaseEntity *pCaller );
	void				TelekinesisBeginWithSelectedObjects( void );
	void				TelekinesisDelayRequest( void );
	void				TelekinesisDelayUpdate( void );
	void				TelekinesisDelayTerminate( void );
	void				TelekinesisEndWithSelectedObjects( void );
	Vector				GetTelekinesisTargetPosition( void );
	void				TelekinesisThrowSelectedObjects( bool bSmash );

	void				ExecuteAvoidanceInDirection( const Vector &vecDirection );
	void				UpdateEnemyGunDirectionAvoidance( void );
	void				NotifyAboutTelekinesisObject( const CBaseEntity *pObject, const Vector &vecTarget );
	void				UpdateTelekinesisAvoidanceBroadcast( void );

	float		m_flPreparedLiftForce;						// 0xeb4
	float		m_flPreparedThrowOrSmashImpulse;			// 0xeb8
	float		m_flPreparedDelayDuration;					// 0xebc
	bool		m_bTelekinesisHasRequestedDeferredDrop;		// 0xec0
	string_t	m_strOverriddenTargetName;					// 0xec4
	float		m_flFlightForwardWeightTarget;				// 0xec8
	float		m_flFlightUpWeightTarget;					// 0xecc
	float		m_flFlightForwardWeightPrevious;			// 0xed0
	float		m_flFlightUpWeightPrevious;					// 0xed4
	float		m_flFlightWeightInterpolationDurationTime;	// 0xed8
	float		m_flFlightWeightStartingTimeUpdate;			// 0xedc
	float		m_flFlightWeightNextTimeUpdate;				// 0xee0
	float		m_flTelekinesisMinimumWeight;				// 0xee4
	float		m_flTelekinesisMaximumWeight;				// 0xee8
	float		m_flTelekinesisSearchRadius;				// 0xeec
	float		m_flTelekinesisThrowOrSmashImpulse;			// 0xef0
	float		m_flMindControlSearchRadius;				// 0xef4
	int			m_iMindControlMaximumControlledPawns;		// 0xef8
	float		m_flNextPainSoundTime;						// 0xefc
	bool		m_bIsTelekinesisActionDelayed;				// 0xf00
	float		m_flTelekinesisDelayRequestTime;			// 0xf04
	float		m_flTelekinesisDelayRequestDuration;		// 0xf08
	float		m_flTelekinesisLiftForce;					// 0xf0c
	float		m_flLastTakeDamageTime;						// 0xf10
	float		m_flTakeDamageAccumulationDuration;			// 0xf14
	float		m_flAccumulatedDamage;						// 0xf18
	float		m_flNextTelekinesisAvoidanceCheckTime;		// 0xf1c
	float		m_flTelekinesisAvoidanceCheckSpan;			// 0xf20
	Vector		m_vecLastAvoidanceDirection;				// 0xf24
	string_t	m_strPreferredPawnsGroups[XONTROLLER_PREFERRED_PAWNS_GROUPS];	// 0xf30
	int			m_iPreferredPawnsGroupsCount;				// 0xf70
	bool		m_bShouldSelectPreferredPawnsOnly;			// 0xf74
	bool		m_bIsAttackModeEnergyProjectilesEnabled;	// 0xf75
	bool		m_bIsAttackModeClusterProjectilesEnabled;	// 0xf76
	bool		m_bIsAttackModeMindControlEnabled;			// 0xf77
	bool		m_bIsAttackModeTelekinesisThrowEnabled;		// 0xf78
	bool		m_bIsAttackModeTelekinesisSmashEnabled;		// 0xf79
	bool		m_bAreOtherAttacksDisabledDuringMindControl;	// 0xf7a
	float		m_flNextDodgeAvailableTime;					// 0xf7c
	float		m_flNextDodgeCheckTime;						// 0xf80
	float		m_flNextObstacleCheckTime;					// 0xf84
	CNetworkVar( bool, m_bIsGlowing );						// 0xf88
	COutputEvent	m_outputEventOnScriptedTelekinesisSuccess;	// 0xf8c
	COutputEvent	m_outputEventOnScriptedTelekinesisFailure;	// 0xfa4
	COutputEvent	m_outputEventOnScriptedMindControlSuccess;	// 0xfbc
	COutputEvent	m_outputEventOnScriptedMindControlFailure;	// 0xfd4
	IPhysicsMotionController	*m_pPhysicsMotionController;	// 0xfec
	CUtlVector<EHANDLE>				m_selectedTelekinesisObjectsList;	// 0xff0
	CUtlVector<EHANDLE>				m_deferredTelekinesisObjectsList;	// 0x1004
	CUtlVector< CHandle<CNPC_Xort> >	m_selectedPawnsList;		// 0x1018
	CUtlVector< CHandle<CNPC_Xort> >	m_controlledPawnsList;		// 0x102c
	bool		m_bHadSomeoneInPossession;					// 0x1040
	bool		m_bPacifisticKiller;						// 0x1041
};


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

BEGIN_DATADESC( CAI_XontrollerBase )
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_xontroller, CNPC_Xontroller );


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
	if ( !m_bIsTelekinesisActionDelayed )
		linear.z += m_flTelekinesisLiftForce;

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
	m_bTelekinesisHasRequestedDeferredDrop = ( pTask->iTask == TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS || pTask->iTask == TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS );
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
	BaseClass::OverrideMove( flInterval );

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
					float flRadius = pMember->CollisionProp()->BoundingRadius();
					GetLocalNavigator()->AddObstacle( pMember->GetAbsVelocity() * flInterval + pMember->GetAbsOrigin(), flRadius * 1.125f, AIMST_AVOID_OBJECT );
				}
			}
		}

		for ( CEntitySphereQuery sphere( GetAbsOrigin(), 256.0f, FL_NPC | FL_FAKECLIENT | FL_CLIENT ); sphere.GetCurrentEntity(); sphere.NextEntity() )
		{
			CBaseCombatCharacter *pBCC = dynamic_cast<CBaseCombatCharacter *>( sphere.GetCurrentEntity() );
			if ( pBCC && pBCC != this && !pBCC->IsMarkedForDeletion() && IRelationType( pBCC ) != D_HT )
			{
				float flRadius = pBCC->CollisionProp()->BoundingRadius();
				GetLocalNavigator()->AddObstacle( pBCC->GetAbsVelocity() * flInterval + pBCC->GetAbsOrigin(), flRadius * 1.125f, AIMST_AVOID_OBJECT );
			}
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
int CNPC_Xontroller::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( info.GetAttacker() && dynamic_cast<CNPC_Xontroller *>( info.GetAttacker() ) )
		return 0;

	CTakeDamageInfo newInfo = info;
	bool bEnergy = ( info.GetDamageType() & ( DMG_SHOCK | DMG_SONIC | DMG_ENERGYBEAM ) ) != 0;
	if ( bEnergy )
	{
		newInfo.ScaleDamage( sk_xontroller_take_damage_energy_scale.GetFloat() );
	}

	if ( gpGlobals->curtime + m_flTakeDamageAccumulationDuration < m_flLastTakeDamageTime )
	{
		m_flAccumulatedDamage = 0.0f;
	}

	float flPrevious = HasCondition( COND_HEAVY_DAMAGE ) ? 0.0f : m_flAccumulatedDamage;
	m_flLastTakeDamageTime = gpGlobals->curtime;
	m_flAccumulatedDamage = flPrevious + newInfo.GetDamage() * ( bEnergy ? 0.703125f : 1.0f );

	return BaseClass::OnTakeDamage( newInfo );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::BehaviorTreeNodeInitialize( int iTaskId, float flTaskData, const string_t &strTaskData )
{
	if ( iTaskId == TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_BY_NAME || iTaskId == TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS_BY_NAME )
		return;

	BaseClass::BehaviorTreeNodeInitialize( iTaskId, flTaskData, strTaskData );
}

//-----------------------------------------------------------------------------
BehaviorResult_e CNPC_Xontroller::BehaviorTreeNodeUpdate( int iTaskId, float flTaskData, const string_t &strTaskData )
{
	switch ( iTaskId )
	{
	case TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_BY_NAME:
		return TelekinesisSelectObjectsByName( strTaskData, m_selectedTelekinesisObjectsList, NULL, NULL ) ? BEHAVIOR_SUCCESS : BEHAVIOR_FAILURE;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS_BY_NAME:
		return MindControlSelectPawnsByName( strTaskData, m_selectedPawnsList, NULL, NULL ) ? BEHAVIOR_SUCCESS : BEHAVIOR_FAILURE;
	}

	return BaseClass::BehaviorTreeNodeUpdate( iTaskId, flTaskData, strTaskData );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::BehaviorTreeNodeShutdown( int iTaskId, float flTaskData, const string_t &strTaskData, BehaviorResult_e result )
{
	Activity activity;
	switch ( iTaskId )
	{
	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HANDS:
		activity = (Activity)ACT_XONTROLLER_ATTACK_HANDS;
		break;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HEAD:
		activity = (Activity)ACT_XONTROLLER_ATTACK_HEAD;
		break;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS:
		TelekinesisDelayTerminate();
		RemoveGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW );
		TelekinesisEndWithSelectedObjects();
		StopParticleEffects( this );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS:
		TelekinesisDelayTerminate();
		RemoveGesture( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH );
		TelekinesisEndWithSelectedObjects();
		StopParticleEffects( this );
		return;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_MIND_CONTROL_WAVE:
		activity = (Activity)ACT_XONTROLLER_MIND_CONTROL;
		break;

	default:
		BaseClass::BehaviorTreeNodeShutdown( iTaskId, flTaskData, strTaskData, result );
		return;
	}

	RemoveGesture( activity );
	StopParticleEffects( this );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::ComputeIdealPosition( Vector &vecIdeal )
{
	vecIdeal.Invalidate();

	if ( GetNavigator() && GetNavigator()->IsGoalActive() )
	{
		BaseClass::ComputeIdealPosition( vecIdeal );
	}

	if ( !vecIdeal.IsValid() || vecIdeal == Vector( FLT_MAX, FLT_MAX, FLT_MAX ) )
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
		if ( m_controlledPawnsList[i] == pPawn )
		{
			pPawn->NotifyAboutAlienControllerOwnerRelease( this );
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
void CNPC_Xontroller::UpdateMovementGesture( Activity activity, float flWeight )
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

//-----------------------------------------------------------------------------
void CNPC_Xontroller::UpdateMovementGestureWeights( void )
{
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
	float flForwardWeight = Lerp( flLerp, m_flFlightForwardWeightPrevious, m_flFlightForwardWeightTarget );
	float flUpWeight = Lerp( flLerp, m_flFlightUpWeightPrevious, m_flFlightUpWeightTarget );
	UpdateMovementGesture( ACT_RUN, flForwardWeight );
	UpdateMovementGesture( (Activity)ACT_XONTROLLER_FLY_Z, flUpWeight );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::ShootEnergyBall( const char *pszAttachment, int bThunderball )
{
	Vector vecSrc;
	if ( !GetAttachment( pszAttachment, vecSrc ) )
		return;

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
		Vector vecOffset = vecEnemyPredicted - pEnemy->GetAbsOrigin();
		vecTarget = pEnemy->BodyTarget( vecPredicted ) + vecOffset;
	}

	Vector vecDir = vecTarget - vecSrc;
	VectorNormalize( vecDir );
	vecDir.x += XONTROLLER_RANDOM( -0.0625f, 0.0625f );
	vecDir.y += XONTROLLER_RANDOM( -0.0625f, 0.0625f );
	vecDir.z += XONTROLLER_RANDOM( -0.0625f, 0.0625f );

	QAngle angAngles;
	VectorAngles( vecDir, angAngles );

	Vector vecAngVelocity;
	vecAngVelocity.x = XONTROLLER_RANDOM( -720.0f, 720.0f );
	vecAngVelocity.y = XONTROLLER_RANDOM( -720.0f, 720.0f );
	vecAngVelocity.z = XONTROLLER_RANDOM( -720.0f, 720.0f );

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
bool CNPC_Xontroller::IsMassCenterOfPhysicsObjectVisibleAtOffset( const CBaseEntity *pViewer, const CBaseEntity *pObject, Vector vecOffset ) const
{
	if ( !pViewer || !pObject )
		return false;

	IPhysicsObject *pPhysics = pObject->VPhysicsGetObject();
	if ( !pPhysics )
		return false;

	Vector vecEye = pViewer->GetAbsOrigin() + pViewer->GetViewOffset();

	Vector vecMassCenter;
	pPhysics->LocalToWorld( &vecMassCenter, pPhysics->GetMassCenterLocalSpace() );

	Vector vecDir = vecMassCenter - vecEye;
	VectorNormalize( vecDir );

	trace_t tr;
	UTIL_TraceLine( vecEye, vecEye + vecDir * 65536.0f, MASK_VISIBLE_AND_NPCS, pViewer, COLLISION_GROUP_NONE, &tr );
	if ( tr.m_pEnt == pObject )
	{
		trace_t trBack;
		UTIL_TraceLine( tr.endpos + vecOffset, tr.startpos, MASK_VISIBLE_AND_NPCS, pObject, COLLISION_GROUP_NONE, &trBack );
		return trBack.m_pEnt == pViewer;
	}

	return false;
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::IsPhysicsObjectAvailableToBeSelected( const CNPC_Xontroller *pSelector, const CBaseEntity *pObject, float flRadius ) const
{
	if ( !pSelector || !pObject || !pObject->VPhysicsGetObject() )
		return false;

	for ( CEntitySphereQuery sphere( pSelector->GetAbsOrigin(), flRadius, FL_NPC ); sphere.GetCurrentEntity(); sphere.NextEntity() )
	{
		CNPC_Xontroller *pOther = dynamic_cast<CNPC_Xontroller *>( sphere.GetCurrentEntity() );
		if ( !pOther )
			continue;

		for ( int i = 0; i < pOther->m_selectedTelekinesisObjectsList.Count(); i++ )
		{
			if ( pOther->m_selectedTelekinesisObjectsList[i] == pObject )
				return false;
		}
	}

	return true;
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
	int iLayer = IsValidLayer( iThrowLayer ) ? iThrowLayer : iSmashLayer;

	if ( IsValidLayer( iLayer ) )
	{
		m_bIsTelekinesisActionDelayed = true;
		m_flTelekinesisDelayRequestTime = gpGlobals->curtime;
		SetLayerPlaybackRate( iLayer, 0.0f );
	}
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::TelekinesisDelayUpdate( void )
{
	if ( m_bIsTelekinesisActionDelayed && m_flTelekinesisDelayRequestTime + m_flTelekinesisDelayRequestDuration <= gpGlobals->curtime )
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
	int iLayer = IsValidLayer( iThrowLayer ) ? iThrowLayer : iSmashLayer;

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
		vecTarget = pEnemy->GetAbsOrigin() + pEnemy->GetViewOffset();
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

		float flImpulse = m_flTelekinesisThrowOrSmashImpulse;
		Vector vecVelocity = vecTarget - pObject->CollisionProp()->WorldSpaceCenter();
		vecVelocity.NormalizeInPlace();
		vecVelocity *= flImpulse;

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

	Vector vecDir = vecDirection + m_vecLastAvoidanceDirection * 0.5f;
	VectorNormalize( vecDir );
	m_vecLastAvoidanceDirection = vecDir;

	Vector vecImpulse = vecDir * ( GetMaxSpeed() * 1.5f );
	ApplyAbsVelocityImpulse( vecImpulse );

	QAngle angVelocity = GetLocalAngularVelocity() + QAngle( vecImpulse.y, vecImpulse.z, vecImpulse.x );
	Vector2D vecPitchLimit = GetThetaPitchLimit();
	Vector2D vecRollLimit = GetThetaRollLimit();
	angVelocity.x = clamp( angVelocity.x, vecPitchLimit.x, vecPitchLimit.y );
	angVelocity.y = clamp( angVelocity.y, -90.0f, 90.0f );
	angVelocity.z = clamp( angVelocity.z, vecRollLimit.x, vecRollLimit.y );
	SetLocalAngularVelocity( angVelocity );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::UpdateEnemyGunDirectionAvoidance( void )
{
	if ( gpGlobals->curtime < m_flNextDodgeCheckTime )
		return;

	m_flNextDodgeCheckTime = gpGlobals->curtime + RandomFloat( sk_xontroller_dodge_span_randomization_minimum.GetFloat(), sk_xontroller_dodge_span_randomization_maximum.GetFloat() );

	if ( RandomFloat( 0.0f, 1.0f ) > sk_xontroller_dodge_chance.GetFloat() )
		return;

	CBaseEntity *pEnemy = GetEnemyCombatCharacterPointer();
	if ( !pEnemy )
	{
		pEnemy = UTIL_GetLocalPlayer();
		if ( !pEnemy )
			return;
	}

	Vector vecToMe = EyePosition() - pEnemy->EyePosition();
	VectorNormalize( vecToMe );

	Vector vecForward, vecRight, vecUp;
	AngleVectors( pEnemy->EyeAngles(), &vecForward, &vecRight, &vecUp );

	if ( DotProduct( vecToMe, vecForward ) >= 0.9659258f && pEnemy->FVisible( this, MASK_BLOCKLOS ) )
	{
		float flUp = RandomFloat( -1.0f, 1.0f );
		float flRight = RandomFloat( -2.0f, 2.0f );
		Vector vecDodge = vecRight * flRight + vecUp * flUp;
		VectorNormalize( vecDodge );
		ExecuteAvoidanceInDirection( vecDodge );
	}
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

		if ( flRadius > 0.0f && pPawn && ( vecOrigin - pPawn->GetAbsOrigin() ).Length() > flRadius )
		{
			ReleasePawn( pPawn );
		}
	}

	UpdateEnemyGunDirectionAvoidance();

	BaseClass::GatherConditions();
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::NotifyAboutTelekinesisObject( const CBaseEntity *pObject, const Vector &vecTarget )
{
	CSoundEnt::InsertSound( SOUND_DANGER | SOUND_PHYSICS_DANGER | SOUND_MOVE_AWAY, GetAbsOrigin(), (int)( GetMaxSpeed() * 1.5f ), m_flTelekinesisAvoidanceCheckSpan * 4.0f, this );

	Vector vecObjectDir = vecTarget - pObject->WorldSpaceCenter();
	VectorNormalize( vecObjectDir );

	Vector vecToMe = EyePosition() - pObject->WorldSpaceCenter();
	VectorNormalize( vecToMe );

	QAngle angObject;
	VectorAngles( vecObjectDir, angObject );

	Vector vecRight, vecUp;
	AngleVectors( angObject, NULL, &vecRight, &vecUp );

	float flUp = RandomFloat( -1.0f, 1.0f );
	float flRight = RandomFloat( -1.0f, 1.0f );
	Vector vecSide = vecRight * flRight + vecUp * flUp;
	VectorNormalize( vecSide );

	Vector vecAway = vecToMe - vecObjectDir;
	VectorNormalize( vecAway );

	ExecuteAvoidanceInDirection( RandomFloat( 0.0f, 1.0f ) < 0.5f ? vecAway : vecSide );
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::UpdateTelekinesisAvoidanceBroadcast( void )
{
	if ( m_flNextTelekinesisAvoidanceCheckTime > gpGlobals->curtime + m_flTelekinesisAvoidanceCheckSpan )
		return;

	int iThrowLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_THROW );
	int iSmashLayer = FindGestureLayer( (Activity)ACT_XONTROLLER_TELEKINESIS_SMASH );
	int iLayer = IsValidLayer( iThrowLayer ) ? iThrowLayer : iSmashLayer;

	if ( !IsValidLayer( iLayer ) )
		return;

	m_flNextTelekinesisAvoidanceCheckTime = gpGlobals->curtime;

	Vector vecTarget = GetTelekinesisTargetPosition();
	for ( int i = m_selectedTelekinesisObjectsList.Count() - 1; i >= 0; i-- )
	{
		CBaseEntity *pObject = m_selectedTelekinesisObjectsList[i];
		if ( !pObject )
			continue;

		Vector vecOrigin = pObject->GetAbsOrigin();
		Vector vecMins, vecMaxs;
		pObject->CollisionProp()->WorldSpaceSurroundingBounds( &vecMins, &vecMaxs );
		vecMins = vecMins - vecOrigin - Vector( 24.0f, 24.0f, 24.0f );
		vecMaxs = vecMaxs + Vector( 24.0f, 24.0f, 24.0f ) - vecOrigin;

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
			return;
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
			return;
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

	int nSelect = MIN( nCount, m_iMindControlMaximumControlledPawns - m_controlledPawnsList.Count() );
	if ( nSelect <= 0 )
		return false;

	CHandle<CNPC_Xort> pawns[XONTROLLER_MAX_SELECTED];
	int nPawns = 0;

	for ( CEntitySphereQuery sphere( GetAbsOrigin(), flRadius, FL_NPC ); sphere.GetCurrentEntity(); sphere.NextEntity() )
	{
		CNPC_Xort *pPawn = dynamic_cast<CNPC_Xort *>( sphere.GetCurrentEntity() );
		if ( !pPawn )
			continue;

		if ( !FVisible( pPawn, MASK_BLOCKLOS ) || pPawn->GetXortState() == CNPC_Xort::XORT_STATE_POSSESSED || !pPawn->IsAlive() )
			continue;

		if ( m_bShouldSelectPreferredPawnsOnly )
		{
			string_t *pEnd = m_strPreferredPawnsGroups + m_iPreferredPawnsGroupsCount;
			if ( std::find_if( m_strPreferredPawnsGroups, pEnd, [&]( string_t strGroup ) { return !V_stricmp( STRING( pPawn->GetEntityName() ), STRING( strGroup ) ); } ) == pEnd )
				continue;
		}

		pawns[nPawns++] = pPawn;
	}

	if ( !nPawns )
		return false;

	if ( !m_iPreferredPawnsGroupsCount )
	{
		std::random_shuffle( pawns, pawns + nPawns );
	}
	else
	{
		string_t *pBegin = m_strPreferredPawnsGroups;
		string_t *pEnd = m_strPreferredPawnsGroups + m_iPreferredPawnsGroupsCount;
		std::sort( pawns, pawns + nPawns, [=]( CHandle<CNPC_Xort> hFirst, CHandle<CNPC_Xort> hSecond )
		{
			int iFirst = std::find_if( pBegin, pEnd, [&]( string_t strGroup ) { return !V_stricmp( STRING( hFirst->GetEntityName() ), STRING( strGroup ) ); } ) - pBegin;
			int iSecond = std::find_if( pBegin, pEnd, [&]( string_t strGroup ) { return !V_stricmp( STRING( hSecond->GetEntityName() ), STRING( strGroup ) ); } ) - pBegin;
			if ( iFirst != iSecond )
				return iFirst < iSecond;

			return ( GetAbsOrigin() - hFirst->GetAbsOrigin() ).LengthSqr() < ( GetAbsOrigin() - hSecond->GetAbsOrigin() ).LengthSqr();
		} );
	}

	m_selectedPawnsList.AddMultipleToTail( MIN( nSelect, nPawns ), pawns );
	return true;
}

//-----------------------------------------------------------------------------
bool CNPC_Xontroller::TelekinesisSelectObjects( int nCount, float flMinimumWeight, float flMaximumWeight, float flRadius, bool bVisibleToEnemy )
{
	CHandle<CBaseEntity> objects[XONTROLLER_MAX_SELECTED];
	int nObjects = 0;

	for ( CEntitySphereQuery sphere( GetAbsOrigin(), flRadius ); sphere.GetCurrentEntity(); sphere.NextEntity() )
	{
		CBaseEntity *pObject = sphere.GetCurrentEntity();
		if ( pObject->GetMoveType() != MOVETYPE_VPHYSICS )
			continue;

		IPhysicsObject *pPhysics = pObject->VPhysicsGetObject();
		if ( !pPhysics )
			continue;

		float flMass = pPhysics->GetMass();
		if ( flMass > flMaximumWeight || flMass < flMinimumWeight )
			continue;

		if ( !IsMassCenterOfPhysicsObjectVisibleAtOffset( this, pObject, vec3_origin ) )
			continue;

		if ( bVisibleToEnemy && !IsMassCenterOfPhysicsObjectVisibleAtOffset( GetEnemy(), pObject, Vector( 0.0f, 0.0f, 256.0f ) ) )
			continue;

		if ( !IsPhysicsObjectAvailableToBeSelected( this, pObject, flRadius * 1.5f ) )
			continue;

		objects[nObjects++] = pObject;
	}

	m_selectedTelekinesisObjectsList.RemoveAll();
	if ( !nObjects )
		return false;

	std::random_shuffle( objects, objects + nObjects );
	m_selectedTelekinesisObjectsList.AddMultipleToTail( MIN( nCount, nObjects ), objects );
	return true;
}

//-----------------------------------------------------------------------------
void CNPC_Xontroller::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_ANNOUNCE_ATTACK:
		CSoundEnt::InsertSound( SOUND_COMBAT | SOUND_DANGER | SOUND_MOVE_AWAY, GetAbsOrigin(), 256, 2.5f, this );
		EmitSound( "npc_sounds_alien_controller.Alert" );
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HANDS:
	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HEAD:
		{
			int iLayer = AddGesture( (Activity)( pTask->iTask == TASK_XEN_CONTROLLER_ATTACK_OVERLAY_HANDS ? ACT_XONTROLLER_ATTACK_HANDS : ACT_XONTROLLER_ATTACK_HEAD ) );
			if ( !IsValidLayer( iLayer ) )
			{
				TaskFail( NO_TASK_FAILURE );
				break;
			}

			SetLayerPlaybackRate( iLayer, sk_xontroller_aggression_scale.GetFloat() );
			SetLayerWeight( iLayer, 1.0f );
			SetLayerPriority( iLayer, 1 );
		}
		break;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_MINIMUM_WEIGHT:
		m_flTelekinesisMinimumWeight = pTask->flTaskData;
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_MAXIMUM_WEIGHT:
		m_flTelekinesisMaximumWeight = pTask->flTaskData;
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_SEARCH_RADIUS:
		m_flTelekinesisSearchRadius = pTask->flTaskData;
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_LIFT_FORCE:
		m_flTelekinesisLiftForce = pTask->flTaskData;
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SET_THROW_OR_SMASH_IMPULSE:
		m_flTelekinesisThrowOrSmashImpulse = pTask->flTaskData;
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_THROW:
	case TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_SMASH:
		if ( TelekinesisSelectObjects( (int)pTask->flTaskData, m_flTelekinesisMinimumWeight, m_flTelekinesisMaximumWeight, m_flTelekinesisSearchRadius, pTask->iTask == TASK_XEN_CONTROLLER_TELEKINESIS_SELECT_OBJECTS_TO_THROW ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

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
				DevMsg( "TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS: %f\n", pTask->flTaskData );
				break;
			}
		}

		TaskFail( NO_TASK_FAILURE );
		break;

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
				DevMsg( "TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS: %f\n", pTask->flTaskData );
				break;
			}
		}

		TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SET_SEARCH_RADIUS:
		m_flMindControlSearchRadius = pTask->flTaskData;
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SET_MAXIMUM_CONTROLLED_PAWNS:
		m_iMindControlMaximumControlledPawns = (int)pTask->flTaskData;
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_MIND_CONTROL_SELECT_PAWNS:
		if ( MindControlSelectPawns( (int)pTask->flTaskData, m_flTelekinesisSearchRadius ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_XEN_CONTROLLER_ATTACK_OVERLAY_MIND_CONTROL_WAVE:
		if ( m_selectedPawnsList.Count() )
		{
			int iLayer = AddGesture( (Activity)ACT_XONTROLLER_MIND_CONTROL, true );
			if ( IsValidLayer( iLayer ) )
			{
				SetLayerWeight( iLayer, 1.0f );
				SetLayerPriority( iLayer, 1 );
				break;
			}
		}

		TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_XEN_CONTROLLER_CHECK_HAS_OWNERSHIP_OVER_PAWNS:
		if ( m_controlledPawnsList.Count() )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_SUCCESS:
		m_outputEventOnScriptedTelekinesisSuccess.FireOutput( this, this );
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_FAILURE:
		m_outputEventOnScriptedTelekinesisFailure.FireOutput( this, this );
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_SUCCESS:
		m_outputEventOnScriptedMindControlSuccess.FireOutput( this, this );
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_MIND_CONTROL_FAILURE:
		m_outputEventOnScriptedMindControlFailure.FireOutput( this, this );
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_ENERGY_PROJECTILES_ENABLED:
		if ( m_bIsAttackModeEnergyProjectilesEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_CLUSTER_PROJECTILES_ENABLED:
		if ( m_bIsAttackModeClusterProjectilesEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_MIND_CONTROL_ENABLED:
		if ( m_bIsAttackModeMindControlEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_THROW_ENABLED:
		if ( m_bIsAttackModeTelekinesisThrowEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_XEN_CONTROLLER_CHECK_IS_ATTACK_MODE_TELEKINESIS_SMASH_ENABLED:
		if ( m_bIsAttackModeTelekinesisSmashEnabled && !m_bAreOtherAttacksDisabledDuringMindControl )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_XEN_CONTROLLER_MATERIAL_GLOWING_ENABLE:
		m_bIsGlowing = true;
		TaskComplete();
		break;

	case TASK_XEN_CONTROLLER_MATERIAL_GLOWING_DISABLE:
		m_bIsGlowing = false;
		TaskComplete();
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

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
	if ( strName == NULL_STRING )
		return false;

	for ( CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, strName, this, pActivator, pCaller ); pEntity; pEntity = gEntList.FindEntityByName( pEntity, strName, this, pActivator, pCaller ) )
	{
		CNPC_Xort *pPawn = dynamic_cast<CNPC_Xort *>( pEntity );
		if ( pPawn )
		{
			pawns.AddToTail( pPawn );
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
	if ( strName == NULL_STRING )
		return false;

	for ( CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, strName, this, pActivator, pCaller ); pEntity; pEntity = gEntList.FindEntityByName( pEntity, strName, this, pActivator, pCaller ) )
	{
		if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS && pEntity->VPhysicsGetObject() )
		{
			objects.AddToTail( pEntity );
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

	std::stable_sort( std::begin( m_strPreferredPawnsGroups ), std::end( m_strPreferredPawnsGroups ), []( string_t strFirst, string_t strSecond ) { return strFirst != NULL_STRING; } );
	m_iPreferredPawnsGroupsCount = std::find( std::begin( m_strPreferredPawnsGroups ), std::end( m_strPreferredPawnsGroups ), NULL_STRING ) - std::begin( m_strPreferredPawnsGroups );
}

static const char *s_pszTelekinesisThrowScript =
	"\"Root\"\n{\n\"Sequence\"\n{\n\"Succeeder\"\n{\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_TELEKINESIS_SET_LIFT_FORCE\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_TELEKINESIS_SET_THROW_OR_SMASH_IMPULSE\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_ANNOUNCE_ATTACK\"\n\"Data\" \"0.0\"\n}\n"
	"\"Selector\"\n{\n\"Interrupter\"\n{\n\"CheckAgainst\"\n\"COND_HEAVY_DAMAGE\"\n\"ClearOnInterrupted\" \"COND_HEAVY_DAMAGE\"\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_ATTACK_OVERLAY_THROW_SELECTED_OBJECTS\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_SUCCESS\"\n\"Data\" \"0.0\"\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_FAILURE\"\n\"Data\" \"0.0\"\n}\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_RESET_TO_MAIN_BEHAVIOR_TREE\"\n\"Data\" \"0.0\"\n}\n}\n}\n";

static const char *s_pszTelekinesisSmashScript =
	"\"Root\"\n{\n\"Sequence\"\n{\n\"Succeeder\"\n{\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_TELEKINESIS_SET_LIFT_FORCE\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_TELEKINESIS_SET_THROW_OR_SMASH_IMPULSE\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_ANNOUNCE_ATTACK\"\n\"Data\" \"0.0\"\n}\n"
	"\"Selector\"\n{\n\"Interrupter\"\n{\n\"CheckAgainst\"\n\"COND_HEAVY_DAMAGE\"\n\"ClearOnInterrupted\" \"COND_HEAVY_DAMAGE\"\n\"Sequence\"\n{\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_ATTACK_OVERLAY_SMASH_SELECTED_OBJECTS\"\n\"Data\" \"%f\"\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_SUCCESS\"\n\"Data\" \"0.0\"\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_XEN_CONTROLLER_FIRE_OUTPUT_SCRIPTED_TELEKINESIS_FAILURE\"\n\"Data\" \"0.0\"\n}\n}\n}\n}\n"
	"\"Task\"\n{\n\"ID\"\n\"TASK_RESET_TO_MAIN_BEHAVIOR_TREE\"\n\"Data\" \"0.0\"\n}\n}\n}\n";

static const char *s_pszMindControlScript =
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

	char szScript[8192];
	V_memset( szScript, 0, sizeof( szScript ) );
	m_deferredTelekinesisObjectsList.RemoveAll();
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

	char szScript[8192];
	V_memset( szScript, 0, sizeof( szScript ) );
	m_deferredTelekinesisObjectsList.RemoveAll();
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

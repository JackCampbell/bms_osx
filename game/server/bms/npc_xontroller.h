//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Alien controller: flies, throws physics objects and takes control
//			of Xorts. Runs on a behavior tree.
//
//=============================================================================//

#ifndef NPC_XONTROLLER_H
#define NPC_XONTROLLER_H
#ifdef _WIN32
#pragma once
#endif

#include "vphysics_interface.h"
#include "ai_baseflyer.h"
#include "ai_behaviortreehost.h"
#include "npc_xort.h"

#define XONTROLLER_PREFERRED_PAWNS_GROUPS	16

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

	bool				ReleasePawn( CNPC_Xort *pPawn );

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

#endif // NPC_XONTROLLER_H

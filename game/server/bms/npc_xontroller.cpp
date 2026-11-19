//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Alien controller: flies, throws physics objects and takes control
//			of Xorts. Runs on a behavior tree.
//
//=============================================================================//

#include "cbase.h"
#include "vphysics_interface.h"
#include "physics_saverestore.h"
#include "ai_squad.h"
#include "ai_baseflyer.h"
#include "ai_behaviortreehost.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CNPC_Xort;

ConVar sk_xontroller_health( "sk_xontroller_health", "165.0", 0 );
ConVar sk_xontroller_aggression_scale( "sk_xontroller_aggression_scale", "1.5", 0 );
ConVar sk_xontroller_take_damage_energy_scale( "sk_xontroller_take_damage_energy_scale", "1.0", 0 );
ConVar sk_xontroller_mind_control_radius( "sk_xontroller_mind_control_radius", "0.0", 0 );
ConVar sk_xontroller_dodge_chance( "sk_xontroller_dodge_chance", "1.0", 0 );
ConVar sk_xontroller_dodge_span_abosolute_minimum( "sk_xontroller_dodge_span_abosolute_minimum", "0.1875", 0 );
ConVar sk_xontroller_dodge_span_randomization_minimum( "sk_xontroller_dodge_span_randomization_minimum", "0.375", 0 );
ConVar sk_xontroller_dodge_span_randomization_maximum( "sk_xontroller_dodge_span_randomization_maximum", "1.125", 0 );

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
		m_flUnknownEE4( 10.0f ),
		m_flUnknownEE8( 30000.0f ),
		m_flUnknownEEC( 512.0f ),
		m_flUnknownEF0( 1024.0f ),
		m_flUnknownEF4( 512.0f ),
		m_iUnknownEF8( 4 ),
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

	virtual Class_T		Classify()						{ return CLASS_ALIEN_CONTROLLER; }
	virtual int			GetSoundInterests()				{ return SOUND_WORLD | SOUND_COMBAT | SOUND_PLAYER | SOUND_DANGER | SOUND_PHYSICS_DANGER | SOUND_BULLET_IMPACT | SOUND_MOVE_AWAY | SOUND_CARCASS | SOUND_MEAT; }
	virtual void		ClearCondition( int iCondition );
	virtual void		IdleSound();
	virtual void		DeathSound( const CTakeDamageInfo &info );
	virtual int			RangeAttack1Conditions( float flDot, float flDist );
	virtual bool		IsHeavyDamage( const CTakeDamageInfo &info );

	virtual float		GetCeilingDistance( void )		{ return 96.0f; }
	virtual float		GetGroundDistance( void )		{ return 64.0f; }
	virtual Vector2D	GetThetaPitchLimit( void )		{ return Vector2D( -11.25f, 22.5f ); }
	virtual Vector2D	GetThetaRollLimit( void )		{ return Vector2D( -22.5f, 15.0f ); }
	virtual Vector		GetMaxAngularAccel( void )		{ return Vector( 112.5f, 270.0f, 112.5f ); }

	virtual simresult_e	Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular );

	bool				IsKillerPacifistic();

	void				InputTelekinesisPrepareLiftForce( inputdata_t &inputdata )				{ m_flPreparedLiftForce = inputdata.value.Float(); }
	void				InputTelekinesisPrepareThrowOrSmashImpulse( inputdata_t &inputdata )	{ m_flPreparedThrowOrSmashImpulse = inputdata.value.Float(); }
	void				InputTelekinesisPrepareDelayDuration( inputdata_t &inputdata )			{ m_flPreparedDelayDuration = inputdata.value.Float(); }
	void				InputTelekinesisThrowObjects( inputdata_t &inputdata );
	void				InputTelekinesisSmashObjects( inputdata_t &inputdata );
	void				InputTelekinesisTerminateDelay( inputdata_t &inputdata );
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
	float		m_flUnknownEE4;								// 0xee4, StartTask
	float		m_flUnknownEE8;								// 0xee8, StartTask
	float		m_flUnknownEEC;								// 0xeec, StartTask
	float		m_flUnknownEF0;								// 0xef0, StartTask, HandleAnimEvent, TelekinesisThrowSelectedObjects
	float		m_flUnknownEF4;								// 0xef4, StartTask
	int			m_iUnknownEF8;								// 0xef8, mind control pawn count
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
	// TODO: retail (180 bytes) lifts the telekinesis objects
	return SIM_NOTHING;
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
bool CNPC_Xontroller::IsKillerPacifistic()
{
	if ( IsAlive() )
		return false;

	return m_bPacifisticKiller && m_bHadSomeoneInPossession;
}

//-----------------------------------------------------------------------------
// TODO: the telekinesis and mind-control inputs (retail 96..727 bytes each)
//-----------------------------------------------------------------------------
void CNPC_Xontroller::InputTelekinesisThrowObjects( inputdata_t &inputdata ) {}
void CNPC_Xontroller::InputTelekinesisSmashObjects( inputdata_t &inputdata ) {}
void CNPC_Xontroller::InputTelekinesisTerminateDelay( inputdata_t &inputdata ) {}
void CNPC_Xontroller::InputTelekinesisTerminateAction( inputdata_t &inputdata ) {}
void CNPC_Xontroller::InputTelekinesisPushOverriddenTarget( inputdata_t &inputdata ) {}
void CNPC_Xontroller::InputTelekinesisDeferredObjectsAppend( inputdata_t &inputdata ) {}
void CNPC_Xontroller::InputTelekinesisDeferredObjectsThrow( inputdata_t &inputdata ) {}
void CNPC_Xontroller::InputTelekinesisDeferredObjectsSmash( inputdata_t &inputdata ) {}
void CNPC_Xontroller::InputMindControlTake( inputdata_t &inputdata ) {}
void CNPC_Xontroller::InputMindControlRelease( inputdata_t &inputdata ) {}

//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( npc_xontroller, CNPC_Xontroller )
AI_END_CUSTOM_NPC()

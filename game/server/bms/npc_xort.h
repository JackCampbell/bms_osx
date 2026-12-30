//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_xort, the Xen vortigaunt that alien controllers can possess. How it fights is in npc_xort.cpp.
//
//=============================================================================//

#ifndef NPC_XORT_H
#define NPC_XORT_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_baseactor.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_follow.h"
#include "ai_behavior_force_leap.h"

//-----------------------------------------------------------------------------
// sizeof 0x13cc
//-----------------------------------------------------------------------------
#define HINT_XORT_FEAR_NODE		1202
#define HINT_XORT_HEAL_NODE		1204

class CNPC_Xort : public CAI_BaseActor
{
	DECLARE_CLASS( CNPC_Xort, CAI_BaseActor );
	DEFINE_CUSTOM_AI;

public:
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	enum XORT_STATE_TYPE
	{
		XORT_STATE_NEUTRAL = 0,							// attacks nobody
		XORT_STATE_EVIL,
		XORT_STATE_POSSESSED,							// a controller has it: 1.1 times damage, 0.8 times cooldowns and attack animation time
		XORT_STATE_DISPEL,								// only a value for the sk_xort_state_override cvar, not a real state
	};

	CNPC_Xort();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	Activate( void );
	virtual void	OnRestore( void );
	virtual Class_T	Classify( void );
	virtual void	TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	Touch( CBaseEntity *pOther );
	virtual void	StopLoopingSounds( void );
	virtual Vector	BodyTarget( const Vector &posSrc, bool bNoisy = true );
	virtual float	SequenceDuration( CStudioHdr *pStudioHdr, int iSequence );
	virtual int		SelectWeightedSequence( Activity activity );
	virtual void	HandleAnimEvent( animevent_t *pEvent );
	virtual Activity NPC_TranslateActivity( Activity eNewActivity );
	virtual int		OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual int		OnTakeDamage_Dying( const CTakeDamageInfo &info );
	virtual int		OnTakeDamage_Dead( const CTakeDamageInfo &info );
	virtual Disposition_t IRelationType( CBaseEntity *pTarget );
	virtual Vector	GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget );
	virtual void	NPCThink( void );
	virtual void	GatherConditions( void );
	virtual void	PrescheduleThink( void );
	virtual void	OnScheduleChange( void );
	virtual int		SelectSchedule( void );
	virtual int		SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode );
	virtual int		TranslateSchedule( int scheduleType );
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );
	virtual bool	IsInterruptable( void );
	virtual bool	CanFlinch( void );
	virtual void	DeathSound( const CTakeDamageInfo &info );
	virtual void	AlertSound( void );
	virtual void	IdleSound( void );
	virtual void	PainSound( const CTakeDamageInfo &info );
	virtual bool	ShouldPlayIdleSound( void );
	virtual float	MaxYawSpeed( void );
	virtual Vector	FacingPosition( void );
	virtual int		RangeAttack1Conditions( float flDot, float flDist );
	virtual int		MeleeAttack1Conditions( float flDot, float flDist );
	virtual int		MeleeAttack2Conditions( float flDot, float flDist );
	virtual float	InnateRange1MaxRange( void );
	virtual bool	FValidateHintType( CAI_Hint *pHint )
	{
		if ( pHint->HintType() == HINT_XORT_FEAR_NODE || pHint->HintType() == HINT_XORT_HEAL_NODE )
			return true;

		return BaseClass::FValidateHintType( pHint );
	}
	virtual bool	InnateWeaponLOSCondition( const Vector &ownerPos, const Vector &targetPos, bool bSetConditions );
	virtual bool	CreateBehaviors( void );

	void	InputEnableHealing( inputdata_t &inputdata );
	void	InputDisableHealing( inputdata_t &inputdata );
	void	InputStartScriptedFearSchedule( inputdata_t &inputdata );
	void	InputInduceAfraidFromControllers( inputdata_t &inputdata );
	void	InputChangeXortState( inputdata_t &inputdata );
	void	InputAddFearPoints( inputdata_t &inputdata );

	void	ChangeXortState( XORT_STATE_TYPE eState, bool bForce );
	XORT_STATE_TYPE GetXortState( void ) const	{ return (XORT_STATE_TYPE)m_nXortState.Get(); }
	void	SetAlienControllerOwner( const CBaseEntity *pOwner );
	void	NotifyAboutAlienControllerOwnerRelease( const CBaseEntity *pOwner );

	void	AddFearPoints( int nPoints );
	int		SelectCombatSchedule( void );
	int		SelectCombatScheduleNeutral( void );
	int		SelectCombatScheduleEvil( void );
	int		SelectCombatScheduleEvil_Brave( void );
	int		SelectCombatScheduleEvil_Afraid( void );
	int		SelectCombatScheduleEvilPossessed( void );
	int		TestAndSelectSideStepRandomly( void );
	bool	TestSideStepDodge( Vector vecStart, Vector vecEnd );
	CAI_Hint *FindFearNode( float flRadius );
	CAI_Hint *FindHealNode( float flRadius );
	void	ZapBeam( void );
	void	DispelAttack( void );
	void	IamInDangerCall( CBaseEntity *pAttacker, bool bDamage, bool bEveryone, float flRadius );
	void	CallForHelp( CBaseEntity *pAttacker, bool bDamage, bool bEveryone, float flRadius );
	void	AliveDeadXortsInRadius( int &nAlive, int &nDead );

	class CBreakGlassFilter : public ITraceFilter
	{
	public:
		CBreakGlassFilter( Ray_t &ray, CBaseEntity *pOwner, bool bDamageGlass );
		virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask );
		virtual TraceType_t GetTraceType() const;

	private:
		bool		m_bDamageGlass;
		EHANDLE		m_hOwner;
		Ray_t		*m_pRay;
	};

private:
	enum
	{
		SCHED_XORT_RANGE_ATTACK = BaseClass::NEXT_SCHEDULE,
		SCHED_XORT_MELEE_ATTACK1,
		SCHED_XORT_TAKE_COVER,
		SCHED_XORT_TAKE_COVER_STRAFE,
		SCHED_XORT_DISPEL_ATTACK,
		SCHED_XORT_DISPEL_ATTACK_NOFACING,
		SCHED_XORT_CHASE_ENEMY,
		SCHED_XORT_CHASE_ENEMY_STRAFE,
		SCHED_XORT_STRAFE_LEFT,
		SCHED_XORT_STRAFE_RIGHT,
		SCHED_XORT_RUN_TO_FEAR_HINT_NODE,
		SCHED_XORT_RUN_TO_FEAR_HINT_NODE_LOOPED,
		SCHED_XORT_RUN_TO_FEAR_HINT_NODE_SCRIPTED_LOOPED,
		SCHED_XORT_RUN_TO_HEAL_NODE,
		SCHED_XORT_STAY_FOR_HEAL,
		SCHED_XORT_POSSESS_ENTER,
		SCHED_XORT_POSSESS_TRYING_TO_EXIT,
		SCHED_XORT_POSSESS_EXIT,
		SCHED_XORT_SIDESTEP_LEFT,
		SCHED_XORT_SIDESTEP_RIGHT,
		SCHED_XORT_WET_MY_PANTS,
		SCHED_XORT_TELEPORT,
		NEXT_SCHEDULE,

		TASK_XORT_STRAFE_LEFT = BaseClass::NEXT_TASK,
		TASK_XORT_STRAFE_RIGHT,
		TASK_XORT_FIND_FEAR_NODE,
		TASK_XORT_FIND_HEAL_NODE,
		TASK_XORT_HEALING_IDLE,
		TASK_XORT_POSSESSED_ENTER,
		TASK_XORT_POSSESSED_TRY_TO_EXIT,
		TASK_XORT_POSSESSED_EXIT,
		TASK_XORT_CALL_FOR_HELP,
		TASK_XORT_CHECK_SIDESTEP,
		TASK_XORT_CHECK_POSSESS_BREAK,
		TASK_XORT_DODGE_LEFT,
		TASK_XORT_DODGE_RIGHT,
		NEXT_TASK,

		COND_XORT_SEARCH_FEAR_NODE = BaseClass::NEXT_CONDITION,	// never set
		COND_XORT_CORNERED,								// never set
		COND_XORT_FORCE_DISPEL,
		COND_XORT_INTERRUPT_FEAR,
		COND_XORT_INTERRUPT_FEAR_SCRIPTED,
		COND_XORT_INTERRUPT_RUN_TO_HEAL,
		COND_XORT_INTERRUPT_HEALING,
		COND_XORT_CAN_SEARCH_FOR_HEAL,
		COND_XORT_CAN_SIDESTEP,							// never set
		NEXT_CONDITION,

		SQUAD_SLOT_XORT_ZAP_ATTACK_1 = LAST_SHARED_SQUADSLOT,
		SQUAD_SLOT_XORT_ZAP_ATTACK_2,
		SQUAD_SLOT_XORT_ZAP_ATTACK_3,
		SQUAD_SLOT_XORT_ZAP_ATTACK_4,
		SQUAD_SLOT_XORT_ZAP_ATTACK_5,
		SQUAD_SLOT_XORT_ZAP_ATTACK_6,
		SQUAD_SLOT_XORT_ZAP_ATTACK_7,
		SQUAD_SLOT_XORT_ZAP_ATTACK_8,
		SQUAD_SLOT_XORT_ZAP_ATTACK_9,
		SQUAD_SLOT_XORT_ZAP_ATTACK_10,
		NEXT_SQUADSLOT,
	};

	float					m_flNextIdleSoundTime;			// 0x1064
	int						m_BodyTargetBone;				// 0x1068

	CAI_ActBusyBehavior		m_ActBusyBehavior;
	CAI_StandoffBehavior	m_StandoffBehavior;
	CAI_AssaultBehavior		m_AssaultBehavior;
	CAI_FollowBehavior		m_FollowBehavior;
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;

	Vector					m_vShotDirection;				// 0x12f4
	int						m_nLightningSprite;				// 0x1300
	float					m_flNextPainSoundTime;			// 0x1304
	int						m_nRunZapSequence;				// 0x1308
	int						m_nXortStateInitial;			// 0x130c	// the state it spawned with; saved but not used
	CNetworkVar( int, m_nXortState );						// 0x1310
	CNetworkHandle( CBaseEntity, m_hXontrollerOwner );		// 0x1314
	bool					m_arrHateRelationOverrides[27];	// 0x1318	// indexed by Class_T; only the CLASS_PLAYER entry matters
	int						m_nFearLevel;					// 0x1334
	float					m_flDistToEnemy;
	float					m_flUnknown133c;
	float					m_flUnknown1340;			// always -999
	float					m_flNextDispelTime;
	float					m_flUnknown1348;
	float					m_flUnknown134c;
	float					m_flNextZapTime;
	int						m_nDamageCall_IgnoreRadius;		// 0x1354
	float					m_fDamageCallRadius;			// 0x1358
	float					m_flNextDamageCallTime;
	bool					m_bAlertCallDone;
	bool					m_bDeathCallDone;
	int						m_nAlertCallEveryone;			// 0x1364
	float					m_fAlertCallRadius;				// 0x1368
	float					m_flUnknown136c;
	float					m_flCooldownScale;
	float					m_flDamageScale;
	float					m_flAnimRateScale;
	bool					m_bUnknown137c;				// nothing reads it; cleared when a zap fires
	bool					m_bHealingEnabled;
	float					m_flHealthRegenAccum;
	int						m_nHealSearchThreshold;
	int						m_nHealBreakThreshold;
	bool					m_bAfraidOfControllers;
	bool					m_bSquadCalled;
	bool					m_bHasFearNodes;
	int						m_nFearPoints;					// 0x1390	// what m_nFearLevel is worked out from
	int						m_nUnknown1394;
	float					m_fPossesBreakAttempTime;		// 0x1398
	float					m_fPossesBreakCooldownOVerride;	// 0x139c
	bool					m_bPlayTeleportAnimOnSpawn;		// 0x13a0
	bool					m_bMakeThemStationary;			// 0x13a1
	bool					m_bDisableSpells;				// 0x13a2
	bool					m_bCanFindHealingNodes;			// 0x13a3
	bool					m_bCanFindFearNodes;			// 0x13a4
	string_t				m_szFearNodeGrpName;			// 0x13a8
	string_t				m_szHealNodeGrpName;			// 0x13ac
	CAI_Hint				*m_pXortHint;					// 0x13b0
	COutputEvent			m_OnKilledByPlayer;				// 0x13b4
};

#endif // NPC_XORT_H

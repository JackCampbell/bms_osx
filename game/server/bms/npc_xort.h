//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen alien slave (vortigaunt) that alien controllers can possess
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
class CNPC_Xort : public CAI_BaseActor
{
	DECLARE_CLASS( CNPC_Xort, CAI_BaseActor );
	DEFINE_CUSTOM_AI;

public:
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	enum XORT_STATE_TYPE
	{
		XORT_STATE_NEUTRAL = 0,
		XORT_STATE_EVIL,
		XORT_STATE_POSSESSED,
		XORT_STATE_DISPEL,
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
	virtual bool	FValidateHintType( CAI_Hint *pHint );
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
	bool	TestAndSelectSideStepRandomly( void );
	bool	TestSideStepDodge( Vector vecStart, Vector vecEnd );
	CAI_Hint *FindFearNode( float flRadius );
	CAI_Hint *FindHealNode( float flRadius );
	void	ZapBeam( void );
	void	DispelAttack( void );
	void	IamInDangerCall( CBaseEntity *pAttacker, bool bDamage, bool bEveryone, float flRadius );
	void	CallForHelp( CBaseEntity *pAttacker, bool bDamage, bool bEveryone, float flRadius );
	void	AliveDeadXortsInRadius( int &nAlive, int &nDead );

	class CBreakGlassFilter : public CTraceFilter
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
	int						m_nXortStateInitial;			// 0x130c
	CNetworkVar( int, m_nXortState );						// 0x1310
	EHANDLE					m_hXontrollerOwner;				// 0x1314
	bool					m_arrHateRelationOverrides[27];	// 0x1318
	int						m_nFearLevel;					// 0x1334
	float					m_flDistToEnemy;
	float					m_flUnknown133c;
	float					m_flUnknown1340;
	float					m_flNextDispelTime;
	float					m_flUnknown1348;
	float					m_flUnknown134c;
	float					m_flNextZapTime;
	int						m_nDamageCall_IgnoreRadius;		// 0x1354
	float					m_fDamageCallRadius;			// 0x1358
	float					m_flUnknown135c;
	bool					m_bUnknown1360;
	bool					m_bDeathCallDone;
	int						m_nAlertCallEveryone;			// 0x1364
	float					m_fAlertCallRadius;				// 0x1368
	float					m_flUnknown136c;
	float					m_flUnknown1370;
	float					m_flUnknown1374;
	float					m_flAnimRateScale;
	bool					m_bUnknown137c;
	bool					m_bHealingEnabled;
	float					m_flHealthRegenAccum;
	int						m_nHealSearchThreshold;
	int						m_nHealBreakThreshold;
	bool					m_bUnknown138c;
	bool					m_bHasFearNodes;
	int						m_nFearPoints;					// 0x1390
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
	int						m_nUnknown13b0;
	COutputEvent			m_OnKilledByPlayer;				// 0x13b4
};

#endif // NPC_XORT_H

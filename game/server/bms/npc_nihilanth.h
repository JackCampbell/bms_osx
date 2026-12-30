//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The Nihilanth.
//
//=============================================================================//

#ifndef NPC_NIHILANTH_H
#define NPC_NIHILANTH_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_baseflyer.h"
#include "vphysics_interface.h"
#include "npc_nihi_Shield.h"
#include "attackcomponent_psychokinesis.h"
#include "attackcomponent_blastrain.h"
#include "bms_shareddefs.h"

class CNPC_NihilanthPylon;
class CNewLightPoint;
class CDynamicProp;

enum NIHILANT_STATE_T
{
	NH_STATE_IDLE = 0,
	NH_STATE_PHASE1,
	NH_STATE_PHASE2,
	NH_STATE_PHASE3,
	NH_STATE_PHASE4,
	NH_STATE_HEAL,
	NH_STATE_ZAP1,
	NH_STATE_ZAP2,
	NH_STATE_FINALFLASH,
	NH_STATE_BALLZ1,
	NH_STATE_BALLZ2,
	NH_STATE_BALLZ3,
	NH_STATE_SHOCKWAVE,
	NH_STATE_MORTAR,
	NH_STATE_MORTAR_2,
	NH_STATE_MORTAR_3,
	NH_STATE_SUMMON,
	NH_STATE_VORTEXSHIELD,
	NH_STATE_TELE_PROPS,
	NH_STATE_BALLZOUT,
	NH_STATE_DROPMOON,
	NH_STATE_BEAMSWIPE,
	NH_STATE_TELEKENESIS,
	NH_STATE_SUMMON_2,
	NH_STATE_SUMMON_3,
	NH_STATE_TELEPROPS_2,
	NH_STATE_TELEPROPS_3,
	NH_STATE_ROCKBARRIER1,
	NH_STATE_ROCKBARRIER2,
};

enum NIHI_WT_TYPES_T
{
	NIHI_WT_BALLZ = 0,
	NIHI_WT_ZAP,
	NIHI_WT_MORTAR,
	NIHI_WT_SUMMON,
	NIHI_WT_SHOCKWAVE,
	NIHI_WT_HEALING,
	NIHI_WT_VORTEXSHIELD,
	NIHI_WT_TELEKINESIS,
	NIHI_WT_TELEPROPS,
	NIHI_WT_CAMP,
	NIHI_WT_BARRIERS,
	NIHI_WT_BEAMSWIPE,

	NIHI_WT_COUNT
};

struct NIHI_ATTACK_WT_t
{
	float	fNextTime;
	CUtlVectorFixed<float, 100> listTimes;
	float	fCoolDownMin;
	float	fCoolDown;
	int		nCount;

	void Reset( void )
	{
		fCoolDownMin = -1.0f;
		fNextTime = 0;
		listTimes.RemoveAll();
	}

#ifdef _MSC_VER
	__declspec(noinline) void RemoveExpiredTimes( float flTime );
	__declspec(noinline) bool CanAttack( float flTime ) const;
#else
	void RemoveExpiredTimes( float flTime )
	{
		int nExpired;
		for ( nExpired = 0; nExpired < listTimes.Count(); nExpired++ )
		{
			if ( listTimes[nExpired] > flTime )
				break;
		}

		if ( nExpired > 0 )
		{
			listTimes.RemoveMultipleFromHead( nExpired );
		}
	}

	bool CanAttack( float flTime ) const
	{
		return flTime > fNextTime && ( listTimes.Count() < nCount || nCount == 0 );
	}
#endif

	void DoAttack( float flDelay = 0.0f )
	{
		fNextTime = gpGlobals->curtime + fCoolDownMin;
		listTimes.AddToTail( gpGlobals->curtime + fCoolDown + flDelay );
	}
};

struct NIHIParams_t
{
	float	distToEnemy;
	int		zone;
	int		lastsched;
	bool	bLatScheduleWasRelief;
	float	hpLostTracker;
	float	lastHpLostTime;
	float	shieldDmgTracker;
	float	lastShieldDmgTime;
	float	playerCampingMeter;
	bool	bPlayerInHealingPool;
	float	playerHealingTime;
	bool	bPlayerDamaged;
	float	lastPlayerDmgTime;
	float	lastPlayerHP;
	float	lastPlayerHPTime;
	float	nextFlinchTime;
	bool	bCanFlinch;
	NIHI_ATTACK_WT_t arrAtks[NIHI_WT_COUNT];
	float	nextAttackTime;
	int		arrAtksBlocked[NIHI_WT_COUNT];
	int		_debug_AIP[NIHI_WT_COUNT];
	int		arrAtksPRobBuff[NIHI_WT_COUNT];

	void Reset( void )
	{
		distToEnemy = 0.0f;
		zone = 0;
		lastsched = 0;
		hpLostTracker = 0.0f;
		lastHpLostTime = 0.0f;
		bLatScheduleWasRelief = false;
		shieldDmgTracker = 0.0f;
		lastShieldDmgTime = 0.0f;
		playerCampingMeter = 0.0f;
		bPlayerInHealingPool = false;
		playerHealingTime = 0.0f;
		bPlayerDamaged = false;
		lastPlayerDmgTime = -10.0f;
		lastPlayerHP = -1.0f;
		lastPlayerHPTime = 0.0f;
		nextFlinchTime = -10.0f;
		bCanFlinch = true;
		nextAttackTime = 0.0f;

		for ( int i = 0; i < NIHI_WT_COUNT; i++ )
		{
			arrAtks[i].Reset();
			arrAtksBlocked[i] = 0;
			_debug_AIP[i] = 0;
			arrAtksPRobBuff[i] = 0;
		}
	}

	void RemoveExpiredTimes( float flTime )
	{
		for ( int i = 0; i < NIHI_WT_COUNT; i++ )
		{
			arrAtks[i].RemoveExpiredTimes( flTime );
		}
	}

	void NotifyAttackInternal( NIHI_WT_TYPES_T type, bool bStarted )
	{
		float flDelta;
		if ( bStarted )
		{
			_debug_AIP[type]++;
			flDelta = 1.0f;
		}
		else
		{
			flDelta = -1.0f;
			if ( --_debug_AIP[type] < 0 )
			{
				_debug_AIP[type] = 0;
				return;
			}
		}

		switch ( type )
		{
		case NIHI_WT_BALLZ:
			arrAtksBlocked[NIHI_WT_BALLZ] += flDelta;
			break;
		case NIHI_WT_ZAP:
			arrAtksBlocked[NIHI_WT_ZAP] += flDelta;
			break;
		case NIHI_WT_MORTAR:
#ifdef _MSC_VER
		case NIHI_WT_SHOCKWAVE:
			arrAtksBlocked[NIHI_WT_MORTAR] += flDelta;
			arrAtksBlocked[NIHI_WT_SHOCKWAVE] += flDelta;
			break;
#else
			arrAtksBlocked[NIHI_WT_MORTAR] += flDelta;
			arrAtksBlocked[NIHI_WT_SHOCKWAVE] += flDelta;
			return;
		case NIHI_WT_SHOCKWAVE:
			arrAtksBlocked[NIHI_WT_MORTAR] += flDelta;
			arrAtksBlocked[NIHI_WT_SHOCKWAVE] += flDelta;
			return;
#endif
		case NIHI_WT_SUMMON:
			arrAtksBlocked[NIHI_WT_SUMMON] += flDelta;
			break;
		case NIHI_WT_VORTEXSHIELD:
			arrAtksBlocked[NIHI_WT_VORTEXSHIELD] += flDelta;
			break;
		case NIHI_WT_TELEKINESIS:
#ifdef _MSC_VER
		case NIHI_WT_TELEPROPS:
			arrAtksBlocked[NIHI_WT_TELEKINESIS] += flDelta;
			arrAtksBlocked[NIHI_WT_TELEPROPS] += flDelta;
			break;
#else
			arrAtksBlocked[NIHI_WT_TELEKINESIS] += flDelta;
			arrAtksBlocked[NIHI_WT_TELEPROPS] += flDelta;
			return;
		case NIHI_WT_TELEPROPS:
			arrAtksBlocked[NIHI_WT_TELEKINESIS] += flDelta;
			arrAtksBlocked[NIHI_WT_TELEPROPS] += flDelta;
			return;
#endif
		case NIHI_WT_BEAMSWIPE:
			arrAtksBlocked[NIHI_WT_BEAMSWIPE] += flDelta;
			break;
		}
	}
};

// One kind of prop the Nihilanth teleports in
struct NIHI_TELEPROP_PROP_VARIANT_t
{
	NIHI_TELEPROP_PROP_VARIANT_t() { fWeight = 0.0f; }
	NIHI_TELEPROP_PROP_VARIANT_t( float flWeight, string_t iszModelName, string_t iszPortalModelName, float flPortalScale ) { fWeight = flWeight; iszModel = iszModelName; iszPortalModel = iszPortalModelName; fPortalScale = flPortalScale; }
	NIHI_TELEPROP_PROP_VARIANT_t( const NIHI_TELEPROP_PROP_VARIANT_t &src ) { fWeight = src.fWeight; iszModel = src.iszModel; iszPortalModel = src.iszPortalModel; fPortalScale = src.fPortalScale; }

	float		fWeight;
	string_t	iszModel;
	string_t	iszPortalModel;
	float		fPortalScale;
};

struct NIHI_TELEPROP_SPAWN_t
{
	NIHI_TELEPROP_SPAWN_t() {}
	NIHI_TELEPROP_SPAWN_t( const NIHI_TELEPROP_SPAWN_t &src ) { vecPos = src.vecPos; variant = src.variant; fForceScale = src.fForceScale; }

	Vector		vecPos;
	float		fForceScale;
	NIHI_TELEPROP_PROP_VARIANT_t variant;
};

struct NIHI_TELEPROP_DATA_t
{
	inline void	Reset( void )
	{
		bNodesGathered = false;
		fRadius = FLT_MAX;
		nMin = 0;
		nMax = 0;
		fTimeBetweenSpawns = 0;
		fTimeToActivate = 0;
		listVariants.RemoveAll();
		listNodesOnFace.RemoveAll();
		listNodes.RemoveAll();
		listSpawnQueue.RemoveAll();
		fNextSpawnTime = 0;
		fCountOnFaceRatio = 0;
	}

	bool		bNodesGathered;
	float		fRadius;
	int			nMin;
	int			nMax;
	float		fTimeBetweenSpawns;
	float		fTimeToActivate;
	CUtlVectorFixed<NIHI_TELEPROP_PROP_VARIANT_t, 100> listVariants;
	CUtlVectorFixed<Vector, 1000> listNodes;
	CUtlVectorFixed<Vector, 1000> listNodesOnFace;
	CUtlVectorFixed<NIHI_TELEPROP_SPAWN_t, 100> listSpawnQueue;
	float		fNextSpawnTime;
	float		fCountOnFaceRatio;
};

struct NIHI_SUMMON_NPC_CLASS_t
{
	float		fWeight = 0.0f;
	string_t	iszClassname;
};

struct NIHI_SUMMON_NPC_TYPE_t
{
	NIHI_SUMMON_NPC_TYPE_t()
	{
		fMultiPushDist = 0.0f;
		bAir = false;
		fRadMin = 0.0f;
		fRadMax = 0.0f;
		nMin = 0;
		nMax = 0;
		nPerNode = 0;
	}
	NIHI_SUMMON_NPC_TYPE_t( const NIHI_SUMMON_NPC_TYPE_t &src )
	{
		listClasses = src.listClasses;
		fMultiPushDist = src.fMultiPushDist;
		bAir = src.bAir;
		fRadMin = src.fRadMin;
		fRadMax = src.fRadMax;
		nMin = src.nMin;
		nMax = src.nMax;
		nPerNode = src.nPerNode;
	}

	CUtlVectorFixed<NIHI_SUMMON_NPC_CLASS_t, 5> listClasses;
	float		fMultiPushDist;
	bool		bAir;
	float		fRadMin;
	float		fRadMax;
	int			nMin;
	int			nMax;
	int			nPerNode;
};

struct NIHI_SUMMON_SPAWN_NODE_t
{
	NIHI_SUMMON_SPAWN_NODE_t() { vecPos = vec3_origin; fPushDist = 0.0f; }
	NIHI_SUMMON_SPAWN_NODE_t( const NIHI_SUMMON_SPAWN_NODE_t &src ) { *this = src; }

	Vector		vecPos;
	float		fPushDist;
	CUtlVectorFixed<string_t, 5> listTypes;
};

//-----------------------------------------------------------------------------
class CNPC_Nihilanth : public CAI_BaseFlyer, protected CEntityWithNihiShield, public IMotionEvent, public IPsychokinesisEventListener
{
	DECLARE_CLASS( CNPC_Nihilanth, CAI_BaseFlyer );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	friend class CPropNihilanthShield;

public:
	CNPC_Nihilanth();
	virtual ~CNPC_Nihilanth();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual Class_T	Classify( void ) { return CLASS_ALIEN_MONSTER; }
	virtual void	TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual bool	FVisible( CBaseEntity *pEntity, int traceMask = MASK_BLOCKLOS, CBaseEntity **ppBlocker = NULL );
	virtual void	HandleAnimEvent( animevent_t *pEvent );
	virtual void	PopulatePoseParameters( void );
	virtual int		OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual int		OnTakeDamage_Dying( const CTakeDamageInfo &info );
	virtual int		OnTakeDamage_Dead( const CTakeDamageInfo &info );
	virtual void	Event_Dying( const CTakeDamageInfo &info );
	virtual void	NPCThink( void );
	virtual void	GatherConditions( void );
	virtual void	PrescheduleThink( void );
	virtual int		SelectSchedule( void );
	virtual int		TranslateSchedule( int scheduleType );
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );
	virtual void	BuildScheduleTestBits( void );
	virtual void	OnChangeActivity( Activity eNewActivity );
	virtual float	MaxYawSpeed( void );
	virtual int		RangeAttack1Conditions( float flDot, float flDist );
	virtual bool	FValidateHintType( CAI_Hint *pHint );

	virtual void	OnPsychokinesisObjectLifted( CBaseEntity *pObject, bool bSummoned );
	virtual void	OnPsychokinesisObjectLaunched( CBaseEntity *pObject, bool bSummoned );
	virtual simresult_e Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular );
	virtual bool	OnShieldDead( void );
	virtual int		OnShieldDamage( const CTakeDamageInfo &info );
	virtual void	OnHoleDamage( const CTakeDamageInfo &info );

	void	RegisterPylon( CNPC_NihilanthPylon *pPylon );
	void	UnRegisterPylon( CNPC_NihilanthPylon *pPylon );

	void	InputSetDamageThreshold( inputdata_t &inputdata );
	void	InputSetDamageThresholdPercent( inputdata_t &inputdata );
	void	InputChangeInternalState( inputdata_t &inputdata );
	void	InputOnPhaseEnd( inputdata_t &inputdata );
	void	InputOnSpawnedMinionDead( inputdata_t &inputdata );
	void	InputRegisterPylon( inputdata_t &inputdata );
	void	InputUnRegisterPylon( inputdata_t &inputdata );
	void	InputSetGodMode( inputdata_t &inputdata );
	void	InputEnableForcedIDLE( inputdata_t &inputdata );
	void	InputDisableForcedIDLE( inputdata_t &inputdata );
	void	InputSetRockBarrier1( inputdata_t &inputdata );
	void	InputSetRockBarrier2( inputdata_t &inputdata );
	void	InputPlayerHealingPoolEnter( inputdata_t &inputdata );
	void	InputPlayerHealingPoolExit( inputdata_t &inputdata );
	void	InputNotifyXenShieldIsDestroyed( inputdata_t &inputdata );

	void	SetupStateData( void );
	void	SetupSummonData( NIHILANT_STATE_T state );
	void	OnPhaseEnd( NIHILANT_STATE_T state );

	int		SelectCombatSchedule( void );
	int		SelectCombatSchedule_Default( void );
	int		SelectCombatSchedule_Phase1( void );
	int		SelectCombatSchedule_Phase2( void );
	int		SelectCombatSchedule_Phase3( void );
	int		SelectCombatSchedule_Phase4( void );
	void	SelectCombatSchedule_Phase4_Think( void );

	bool	CanHeal( void );
	bool	IsThereAPylonWithOkCrystals( void );
	bool	HealingEnter( void );
	bool	HealingEnd( void );
	int		ExecuteHealingFromPylons( void );

	void	LaunchRockBarrier1( void );
	void	LaunchRockBarrier2( void );
	void	LaunchBarriers( void );
	void	LaunchEnergyBall( int iAttachment, BMDetenatorID iID );
	void	LaunchEnergyBallzPhase3( int iAttachment, int iIndex );
	void	LaunchBallzOut( void );
	void	DispelAttack( void );
	void	Zap1Start( void );
	void	Zap1End( void );
	void	Zap2Start( void );
	void	Zap2End( void );
	void	Zap4Start( void );
	void	Zap4End( void );
	void	LaunchZapBeam( void );
	void	LaunchZapBeamStorm( float flAccuracy );
	void	LaunchBeamSwipe( void );
	void	LaunchFinalFlash( void );
	void	LaunchShockwave( void );
	bool	LaunchVortexSheild( void );

	bool	TelePropGatherNodes( void );
	bool	TelePropGetNodesForCurrentAttack( Vector vecCenter, float flRadius, int nCount, CUtlVector<Vector> &list );
	bool	TelePropGetNodesForCurrentAttackOnFace( Vector vecCenter, float flRadius, int nCount, CUtlVector<Vector> &list );
	bool	TelePropWave( int nCount, int nMax, float flRadius, NIHI_TELEPROP_DATA_t &data );
	void	LaunchTelePropAttack( void );
	bool	TelePropProcessSpawnQueue( bool bForce );
	bool	SpawnAPortalEffect( Vector vecOrigin );

	bool	SummonGatherNodes( int nMin, float flRadius );
	bool	SummonGatherNodesAir( int nMin, float flRadius );
	bool	SummonGetNodesForCurrentAttack( Vector vecCenter, float flRadMin, float flRadMax, int nCount, CUtlVector<Vector> &list );
	bool	SummonGetNodesForCurrentAttackAir( Vector vecCenter, float flRadMin, float flRadMax, int nCount, CUtlVector<Vector> &list );
	void	SummonWaveNPC( int nType, int nNodes, int nCount, const NIHI_SUMMON_NPC_TYPE_t &type );
	void	LaunchSummon( void );
#ifndef _MSC_VER
	inline
#endif
	void	LaunchTeleProps( void );
	void	SummonClearData( void );
	bool	SummonProcessSpawnQueue( void );
	bool	SummonCanDoNextAttack( float flDelay );

	void	LaunchMortars( void );
	void	LaunchMortarsInternal( Vector vecCenter, float flRadius, float flInnerVariance, float flOuterVariance, float flDamageRadius, int nType, CUtlVector<Vector> &list );
	void	MortarsInternalSpawnSimple( Vector vecOrigin );

	void	LaunchTelekinesis( void );
	bool	IsMassCenterOfPhysicsObjectVisibleAtOffset( const CBaseEntity *pViewer, const CBaseEntity *pObject, Vector vecOffset ) const;
	bool	IsPhysicsObjectAvailableToBeSelected( const CBaseEntity *pObject, float flMaxDist ) const;
	int		IsThereTelekinesisPropsInMap( const string_t &strName );
	bool	TelekinesisGatherPropsByName( const string_t &strName, int nMax, CUtlVector<EHANDLE> &list, bool bAppend );
	bool	TelekinesisSelectObjects( int nMax, float flMinMass, float flMaxMass, float flMaxDist, bool bCheckVisible );
	Vector	GetTelekinesisTargetPosition( void );
	void	TelekinesisBeginWithSelectedObjects( void );
	void	TelekinesisThrowSelectedObjects( bool bForce );
	void	TelekinesisEndWithSelectedObjects( void );

	DEFINE_CUSTOM_AI;

	enum
	{
		SCHED_NIHILANTH_ENERGY_BALL_ATTACK = BaseClass::NEXT_SCHEDULE,
		SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P2,
		SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P3,
		SCHED_NIHILANTH_BALLZ_OUT,
		SCHED_NIHILANTH_ZAP,
		SCHED_NIHILANTH_ZAP_P2,
		SCHED_NIHILANTH_FINAL_FLASH,
		SCHED_NIHILANTH_FINAL_FLASH_WAIT,
		SCHED_NIHILANTH_BEAM_SWIPE,
		SCHED_NIHILANTH_BEAM_SWIPE_WAIT,
		SCHED_NIHILANTH_SHOCKWAVE_ATTACK,
		SCHED_NIHILANTH_SHOCKWAVE_ATTACK_WAIT,
		SCHED_NIHILANTH_MORTAR_SIMPLE,
		SCHED_NIHILANTH_MORTAR_SIMPLE_NOWAIT,
		SCHED_NIHILANTH_MORTAR_SIMPLE_WAIT,
		SCHED_NIHILANTH_MORTAR_SIMPLE_2,
		SCHED_NIHILANTH_SUMMON,
		SCHED_NIHILANTH_VORTEX_SHIELD,
		SCHED_NIHILANTH_TELE_PROP,
		SCHED_NIHILANTH_TELE_PROP_QUICK,
		SCHED_NIHILANTH_DROP_MOON,
		SCHED_NIHILANTH_TELEKINESIS,
		SCHED_NIHILANTH_SUMMON_AND_HEAL,
		SCHED_NIHILANTH_DRAW_HEALTH,
		SCHED_NIHILANTH_DRAW_HEALTH_INTERRUPT,
		SCHED_NIHILANTH_RELIEF_ANGER,
		SCHED_NIHILANTH_RELIEF_FLINCH,
		SCHED_NIHILANTH_RELIEF_SCARED,
		SCHED_NIHILANTH_AGONY,
		SCHED_NIHILANTH_RELIEF_FLINCH_LIGHT,	// not defined in retail
		SCHED_NIHILANTH_RELIEF_TAUNT,
		SCHED_NIHILANTH_RELIEF_LAUGH,
		SCHED_NIHILANTH_RELIEF_QUICK_BREAK1,
		SCHED_NIHILANTH_RELIEF_QUICK_BREAK2,
		SCHED_NIHILANTH_FORCED_IDLE,

		TASK_NIHILANTH_ZAP_P1_START = LAST_SHARED_TASK,
		TASK_NIHILANTH_ZAP_P1_END,
		TASK_NIHILANTH_ZAP_P2_START,
		TASK_NIHILANTH_ZAP_P2_END,
		TASK_NIHILANTH_ZAP_FF_START,
		TASK_NIHILANTH_ZAP_FF_END,
		TASK_NIHILANTH_BEAM_SWIPE_START,
		TASK_NIHILANTH_BEAM_SWIPE_END,
		TASK_NIHILANTH_HEALING_FIND_DICKS,
		TASK_NIHILANTH_HEALING_EXECUTE,
		TASK_NIHILANTH_HEALING_END,
		TASK_NIHILANTH_VORTEX_SHIELD_CREATE,
		TASK_NIHILANTH_SUMMON,
		TASK_NIHILANTH_SUMMON_ONLY_GATHER,
		TASK_NIHILANTH_TELE_PROP,
		TASK_NIHILANTH_WAIT_TILL_DEATHS_EMBRACE,

		COND_NIHILANTH_PYLON_KILLED = BaseClass::NEXT_CONDITION,
		COND_NIHI_ZONE_CHANGED,
		COND_ATK_AVAILABLE,
		COND_ATK_BALLZ,
		COND_ATK_ZAP,
		COND_ATK_MORTAR,
		COND_ATK_SUMMON,
		COND_ATK_SHOCKWAVE,
		COND_ATK_HEALING,
		COND_ATK_VORTEX_SHIELD,
		COND_ATK_VORTEX_SHIELD_URGENT,
		COND_ATK_TELEKENESIS,
		COND_ATK_TELEPORT_PROPS,
		COND_ATK_CAMPING_COUNTER,
		COND_ATK_BEAMSWIPE,
		COND_SHIELD_DAMAGED_LIGHT,
		COND_SHIELD_DAMAGED_HEAVY,
		COND_NIHI_INTERRUPT_NEED_HEAL_URGENT,
		COND_NIHI_INTERRUPT_STATE_CHANGED,
		COND_NIHI_INTERRUPT_HEAVY_DAMAGE,
		COND_NIHI_P3_READY_FOR_NEXT_ATTACK,
		COND_NIHI_TAUNT,
		COND_NIHI_BREAK_FORCED_IDLE,
	};

public:
	NIHI_TELEPROP_DATA_t m_TelePropData;
	struct NIHI_SUMMON_DATA_t
	{
		CUtlVectorFixed<NIHI_SUMMON_NPC_TYPE_t, 5> m_listSummonTypes;
		CUtlVectorFixed<Vector, 1024> m_listSummonNodes;
		CUtlVectorFixed<Vector, 1024> m_listSummonNodesAir;
		float	m_fSummonNextSpawnTime;
		float	m_fSummonTimeBetweenSpawns;
		int		m_nSummonPerSpawn;
		int		m_nSummonSpawnSteps;
		CUtlVectorFixed<NIHI_SUMMON_SPAWN_NODE_t, 1024> m_listSummonSpawnQueue;
		int		m_nSummonQueued;
		int		m_nSummonMaxBeforeNextAttack;
		float	m_fSummonTimeDelayToIgnoreNPCCount;
		float	m_fSummonIgnoreCountTime;

		NIHI_SUMMON_DATA_t()
		{
			m_fSummonNextSpawnTime = 0.0f;
			m_fSummonTimeBetweenSpawns = 0.0f;
			m_nSummonPerSpawn = 0;
			m_nSummonSpawnSteps = 0;
			m_nSummonQueued = 0;
		}

		void Reset( void )
		{
			m_listSummonNodes.RemoveAll();
			m_listSummonNodesAir.RemoveAll();
			m_fSummonNextSpawnTime = 0;
			m_nSummonPerSpawn = 0;
			m_nSummonSpawnSteps = 0;
			m_listSummonSpawnQueue.RemoveAll();
		}
		void ResetAll( void )
		{
			m_listSummonTypes.RemoveAll();
#ifdef _MSC_VER
			m_listSummonNodes.RemoveAll();
			m_listSummonNodesAir.RemoveAll();
			m_fSummonNextSpawnTime = 0;
			m_nSummonPerSpawn = 0;
			m_nSummonSpawnSteps = 0;
			m_listSummonSpawnQueue.RemoveAll();
#else
			Reset();
#endif
			m_nSummonQueued = 0;
			m_nSummonMaxBeforeNextAttack = 0;
			m_fSummonTimeDelayToIgnoreNPCCount = 0;
			m_fSummonIgnoreCountTime = 0;
		}
	} m_SummonData;

	IPhysicsMotionController *m_pPhysicsMotionController;
	CUtlVector<EHANDLE> m_selectedTelekinesisObjectsList;
	bool	m_bTelekinesisActive;
	float	m_fTelekinesisMinMass;
	float	m_flTelekinesisThrowImpulse;
	float	m_flTelekinesisPhysicsDamageScale;
	float	m_flTelekinesisPhysicsDamageLimit;

	int		m_nLightningSprite;
	float	m_nextZapAttackTime;
	float	m_ZapAccuracy;
	int		m_nZapType;
	Vector	m_vecBeamSwipe_EndOffset;
	Vector	m_vecBeamSwipe_Velocity;
	bool	m_bCanMortar;
	bool	m_bCanMortar2;
	bool	m_bCanMortar3;
	COutputEvent m_OnMortarPhasee3;
	COutputEvent m_OnFirstShockWave;
	bool	m_bFirstShockwave;
	COutputEvent m_OnBarrierRequest;
	bool	m_bCanUseVortexShield;
	bool	m_bVortexSpawned;
	bool	m_bHealing;
	float	m_fHealTime;
	float	m_fHealDefendersTime;
	bool	m_bFirstHealInPhase2;
	CUtlVectorFixed<CNPC_NihilanthPylon *, 9> m_listPylons;
	CDynamicProp *m_pRockBarrier1;
	CDynamicProp *m_pRockBarrier2;
	COutputEvent m_OnPhase2Enter;
	COutputEvent m_OnPhase3Enter;
	COutputEvent m_OnPhase4Enter;
	bool	m_bNeedDamageThresholdEvent;
	float	m_fDamageThreshold;
	COutputEvent m_OnDamageThreshold;
	bool	m_bGodMode;
	bool	m_bForceIdle;

	NIHIParams_t myParams;

	int		m_tNHState;
	CNewLightPoint *m_pLightL;
	CNewLightPoint *m_pLightR;
	int		m_arrBeamIndex[9];
	float	m_flNextPossibleHealingRequestTime;
	float	m_flLastHealingRequestTime;
	bool	m_bIsXenShieldDestoyed;
	COutputEvent m_OnEverythingMustPerish;
	CAttackComponentPsychokinesis m_AttackPsychokinesis;
	CAttackComponentBlastRain m_AttackBlastRain;
};

#endif // NPC_NIHILANTH_H

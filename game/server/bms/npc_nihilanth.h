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

class CNPC_NihilanthPylon;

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
	NIHI_WT_BEAMSWIPE,
	NIHI_WT_BARRIERS,

	NIHI_WT_COUNT
};

struct NIHI_ATTACK_WT_t
{
	int		nWeight;
	CUtlVectorFixed<float, 100> listTimes;
	float	fLastTime;
	float	fCoolDown;
	int		nCount;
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
			if ( --_debug_AIP[type] < 0 )
			{
				_debug_AIP[type] = 0;
				return;
			}
			flDelta = -1.0f;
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
		case NIHI_WT_SHOCKWAVE:
			arrAtksBlocked[NIHI_WT_MORTAR] += flDelta;
			arrAtksBlocked[NIHI_WT_SHOCKWAVE] += flDelta;
			return;
		case NIHI_WT_SUMMON:
			arrAtksBlocked[NIHI_WT_SUMMON] += flDelta;
			break;
		case NIHI_WT_VORTEXSHIELD:
			arrAtksBlocked[NIHI_WT_VORTEXSHIELD] += flDelta;
			break;
		case NIHI_WT_TELEKINESIS:
		case NIHI_WT_TELEPROPS:
			arrAtksBlocked[NIHI_WT_TELEKINESIS] += flDelta;
			arrAtksBlocked[NIHI_WT_TELEPROPS] += flDelta;
			return;
		case NIHI_WT_BARRIERS:
			arrAtksBlocked[NIHI_WT_BARRIERS] += flDelta;
			break;
		default:
			break;
		}
	}
};

// One kind of prop the Nihilanth teleports in
struct NIHI_TELEPROP_PROP_VARIANT_t
{
	float		fMass;
	const char	*pszModel;
	const char	*pszPortalModel;
	float		fPortalScale;
};

struct NIHI_TELEPROP_SPAWN_t
{
	Vector		vecPos;
	float		fForceScale;
	NIHI_TELEPROP_PROP_VARIANT_t variant;
};

struct NIHI_TELEPROP_DATA_t
{
	bool		bUseFaceNodes;
	float		fCountOnFace;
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
	const char	*pszClassname;
	int			nWeight;
};

struct NIHI_SUMMON_NPC_TYPE_t
{
	CUtlVectorFixed<NIHI_SUMMON_NPC_CLASS_t, 5> listClasses;
	float		fRadMin;
	bool		bAir;
	float		fRadMax;
	int			nMin;
	int			nMax;
	int			nPerNode;
	float		fMultiPushDist;
};

struct NIHI_SUMMON_SPAWN_NODE_t
{
	Vector		vecPos;
	float		fSpawnTime;
	CUtlVectorFixed<int, 5> listTypes;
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

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual Class_T	Classify( void );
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

	DEFINE_CUSTOM_AI;

public:
	NIHI_TELEPROP_DATA_t m_TelePropData;
	CUtlVectorFixed<NIHI_SUMMON_NPC_TYPE_t, 5> m_listSummonTypes;
	CUtlVectorFixed<Vector, 1024> m_listSummonNodes;
	CUtlVectorFixed<Vector, 1024> m_listSummonNodesAir;
	float	m_fSummonNextSpawnTime;
	float	m_fSummonEndTime;
	int		m_nSummonSpawned;
	int		m_nSummonAlive;
	CUtlVectorFixed<NIHI_SUMMON_SPAWN_NODE_t, 1024> m_listSummonSpawnQueue;
	int		m_nSummonQueued;
	Vector	m_vecSummonCenter;

	IPhysicsMotionController *m_pPhysicsMotionController;
	CUtlVector<EHANDLE> m_selectedTelekinesisObjectsList;
	bool	m_bTelekinesisActive;
	float	m_fTelekinesisMinMass;
	float	m_fTelekinesisMaxMass;
	float	m_fTelekinesisLiftSpeed;
	float	m_fTelekinesisLiftHeight;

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
	CBaseEntity *m_pRockBarrier1;
	CBaseEntity *m_pRockBarrier2;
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
	CBaseEntity *m_pLightL;
	CBaseEntity *m_pLightR;
	int		m_arrBeamIndex[9];
	float	m_flNextPossibleHealingRequestTime;
	float	m_flLastHealingRequestTime;
	bool	m_bIsXenShieldDestoyed;
	COutputEvent m_OnEverythingMustPerish;
	CAttackComponentPsychokinesis m_AttackPsychokinesis;
	CAttackComponentBlastRain m_AttackBlastRain;
};

#endif // NPC_NIHILANTH_H

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_alien_slave_dummy, an older alien slave (vortigaunt). npc_alien_slave itself is created by
//			npc_xortEB.cpp, the slaves that controllers possess are npc_xort.
//
//=============================================================================//

#ifndef NPC_ALIEN_SLAVE_H
#define NPC_ALIEN_SLAVE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_baseactor.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_follow.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_force_leap.h"

class CNPC_AlienSlave : public CAI_BaseActor
{
public:
	CNPC_AlienSlave();
	DECLARE_CLASS( CNPC_AlienSlave, CAI_BaseActor );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void OnRestore();
	virtual Class_T Classify();
	virtual void TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 );
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void Touch( CBaseEntity* a0 );
	virtual void StopLoopingSounds();
	virtual Vector BodyTarget( Vector const& a0, bool a1 );
	virtual float SequenceDuration( CStudioHdr* a0, int a1 );
	virtual int SelectWeightedSequence( Activity a0 );
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Activity NPC_TranslateActivity( Activity a0 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual Disposition_t IRelationType( CBaseEntity* a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual void OnScheduleChange();
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int a0, int a1, AI_TaskFailureCode_t a2 );
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool IsInterruptable();
	virtual bool CanFlinch();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool ShouldPlayIdleSound();
	virtual float MaxYawSpeed();
	virtual Vector FacingPosition();
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual float InnateRange1MaxRange();
	virtual bool InnateWeaponLOSCondition( Vector const& a0, Vector const& a1, bool a2 );
	virtual bool CreateBehaviors();

	enum
	{
		SCHED_VORTIGAUNT_RANGE_ATTACK = LAST_SHARED_SCHEDULE,
		SCHED_ALIENSLAVE_UNUSED_89,
		SCHED_VORTIGAUNT_TAKE_COVER,
		SCHED_VORTIGAUNT_DISPEL_ATTACK,
		SCHED_VORTIGAUNT_CHASE_ENEMY,
		SCHED_VORT_TELEPORT,
	};

	bool IsPossessed() const;
	void SetAlienControllerOwner( const CBaseEntity *pOwner );
	void NotifyAboutAlienControllerOwnerRelease( const CBaseEntity *pOwner );

	// Next time any slave may dispel (one timer for all of them)
	static float m_flDispelTestTime;

	DEFINE_CUSTOM_AI;

	// Lets the zap go through func_breakable_surf glass and bullseyes. bDamageGlass: also break the glass.
	class CBreakGlassFilter : public ITraceFilter
	{
	public:
		CBreakGlassFilter( Ray_t &ray, CBaseEntity *pOwner, bool bDamageGlass );
		virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask );
		virtual TraceType_t GetTraceType() const { return TRACE_EVERYTHING; }

	private:
		bool		m_bDamageGlass;
		EHANDLE		m_hOwner;
		Ray_t		*m_pRay;
	};

private:
	void ZapBeam();
	void DispelAttack();

	float	m_flNextIdleSoundTime;	// 0x1064
	int	m_BodyTargetBone;	// 0x1068
	CAI_ActBusyBehavior		m_ActBusyBehavior;	// 0x106c
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x10e4
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x11b0
	CAI_FollowBehavior		m_FollowBehavior;	// 0x11e4
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;	// 0x12d0
	Vector	m_vShotDirection;	// 0x12f4
	int	m_nLightningSprite;	// 0x1300
	float	m_flNextPainSoundTime;	// 0x1304
	int	m_nRunZapSequence;	// 0x1308
	CNetworkVar( bool, m_bIsPossessed );	// 0x130c
	bool	m_bIsInitiallyPassive;	// 0x130d
	// Indexed by Class_T: kinds of attackers that hurt it or a slave it could see
	bool	m_bIsInFearOfClass[27];	// 0x130e
	CNetworkHandle( CBaseEntity, m_hAlienControllerOwner );	// 0x132c
	int	m_nAngryMessagePoints;	// 0x1330
	bool	m_bPlayTeleportAnimOnSpawn;	// 0x1334
	// sizeof 4920 (0x1338)
};

#endif // NPC_ALIEN_SLAVE_H

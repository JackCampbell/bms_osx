//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BASEMARINE_H
#define AI_BASEMARINE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_playerally.h"
#include "ai_behavior_assault_marine.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_follow.h"
#include "ai_behavior_functank.h"
#include "ai_behavior_rappel.h"
#include "ai_behavior_actbusy.h"

class CAI_BaseMarine : public CAI_PlayerAlly
{
public:
	DECLARE_CLASS( CAI_BaseMarine, CAI_PlayerAlly );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void Activate();
	virtual void OnRestore();
	virtual Class_T Classify();
	virtual void TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 );
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void ModifyOrAppendCriteria( AI_CriteriaSet& a0 );
	virtual Vector EyePosition();
	virtual Vector BodyTarget( Vector const& a0, bool a1 );
	virtual bool FVisible( CBaseEntity* a0, int a1, CBaseEntity** a2 );
	virtual float GetIdealSpeed() const;
	virtual float GetIdealAccel() const;
	virtual void StudioFrameAdvance();
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual bool HandleInteraction( int a0, void* a1, CBaseCombatCharacter* a2 );
	virtual Activity NPC_TranslateActivity( Activity a0 );
	virtual Vector Weapon_ShootPosition();
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual bool BecomeRagdoll( CTakeDamageInfo const& a0, Vector const& a1 );
	virtual WeaponProficiency_t CalcWeaponProficiency( CBaseCombatWeapon* a0 );
	virtual Vector GetSuppressionPoint();
	virtual bool AllowPathSimplification();
	virtual void PostNPCInit();
	virtual bool CreateComponents();
	virtual void GatherConditions();
	virtual void PrescheduleThink();
	virtual void OnStartSchedule( int a0 );
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int a0, int a1, int a2 );
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual void TaskFail( int a0 );
	virtual void TaskFail( char const* a0 );
	virtual void BuildScheduleTestBits();
	virtual void PlayFlinchGesture();
	virtual int SelectFlinchSchedule();
	virtual void SetCondition( int a0 );
	virtual NPC_STATE SelectIdealState();
	virtual void SetActivity( Activity a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual int GetSoundInterests();
	virtual float HearingSensitivity();
	virtual bool ShouldPickADeathPose();
	virtual bool IsMedic();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual void LostEnemySound();
	virtual void FoundEnemySound();
	virtual void SpeakSentence( int a0 );
	virtual bool MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 );
	virtual float MaxYawSpeed();
	virtual float GetJumpGravity() const;
	virtual bool OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 );
	virtual bool IsCurTaskContinuousMove();
	virtual Vector EyeOffset( Activity a0 );
	virtual bool UpdateEnemyMemory( CBaseEntity* a0, Vector const& a1, CBaseEntity* a2 );
	virtual float GetReactionDelay( CBaseEntity* a0 );
	virtual int RangeAttack2Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual bool OnBeginMoveAndShoot();
	virtual void OnEndMoveAndShoot();
	virtual bool WeaponLOSCondition( Vector const& a0, Vector const& a1, bool a2 );
	virtual bool IsWaitingToRappel();
	virtual void BeginRappel();
	virtual bool IsSquadmateInSpread( Vector const& a0, Vector const& a1, float a2, float a3 );
	virtual Vector GetActualShootPosition( Vector const& a0 );
	virtual bool ShouldMoveAndShoot();
	virtual void NotifyDeadFriend( CBaseEntity* a0 );
	virtual const char* GetSquadSlotDebugName( int a0 );
	virtual Vector GetCrouchEyeOffset();
	virtual bool CreateBehaviors();
	virtual bool PickTacticalLookTarget( AILookTargetArgs_t* a0 );
	virtual const char * SelectRandomExpressionForState( NPC_STATE a0 );
	virtual bool IsCommander();
	virtual bool IsGrenadier();
	virtual bool CanThrowGrenade( Vector const& a0 );
	virtual void ChooseWeapon();
	virtual void SelectModel();
	virtual void SelectWeapon();
	void InputLookOff( inputdata_t &inputdata );
	void InputLookOn( inputdata_t &inputdata );
	void InputStartPatrolling( inputdata_t &inputdata );
	void InputStopPatrolling( inputdata_t &inputdata );
	void InputAssault( inputdata_t &inputdata );
	void InputHitByBugbait( inputdata_t &inputdata );
	void InputThrowGrenadeAtTarget( inputdata_t &inputdata );
	void InputRopeLength( inputdata_t &inputdata );
	void InputRappelAttachment( inputdata_t &inputdata );


public:
	class CMarineStandoffBehavior : public CAI_ComponentWithOuter<CAI_BaseMarine, CAI_StandoffBehavior>
	{
		typedef CAI_ComponentWithOuter<CAI_BaseMarine, CAI_StandoffBehavior> BaseClass;

		virtual int SelectScheduleAttack();
	};

	DEFINE_CUSTOM_AI;	// schedule loader at 0x1145, in CAI_PlayerAlly's tail padding

protected:
	Vector	m_vecTossVelocity;	// 0x1148
	EHANDLE	m_hForcedGrenadeTarget;	// 0x1154
	bool	m_bShouldPatrol;	// 0x1158
	bool	m_bFirstEncounter;	// 0x1159
	float	m_flNextPainSoundTime;	// 0x115c
	float	m_flNextAlertSoundTime;	// 0x1160
	float	m_flNextGrenadeCheck;	// 0x1164
	float	m_flNextLostSoundTime;	// 0x1168
	float	m_flAlertPatrolTime;	// 0x116c
	float	m_flNextAltFireTime;	// 0x1170
	int		m_nShots;	// 0x1174
	float	m_flShotDelay;	// 0x1178
	float	m_flStopMoveShootTime;	// 0x117c
	int		m_iNumGrenades;	// 0x1180
	float	m_flStopAttackingTime;	// 0x1184

public:
	CAI_MarineAssaultBehavior	m_AssaultBehavior;	// 0x1188
	CMarineStandoffBehavior		m_StandoffBehavior;	// 0x11bc
	CAI_FollowBehavior			m_FollowBehavior;	// 0x1288
	CAI_FuncTankBehavior		m_FuncTankBehavior;	// 0x1374
	CAI_RappelBehavior			m_RappelBehavior;	// 0x1398
	CAI_ActBusyBehavior			m_ActBusyBehavior;	// 0x13c8

protected:
	int		m_iUnknown1440;	// 0x1440
	Vector	m_vecSuppressionPoint;	// 0x1444
	Vector	m_vecLastReasonableSuppressionPoint;	// 0x1450
	float	m_flNextSuppressionPointUpdate;	// 0x145c
	int		m_iSuppressionLastResortFailedExecutionsCount;	// 0x1460
	float	m_flNextCowardiceActTime;	// 0x1464
	float	m_flNextCareAboutIncomingDangerTime;	// 0x1468
	bool	m_bScaredButWillShoot;	// 0x146c
	bool	m_bShouldRunWhileAdvancing;	// 0x146d
	float	m_flRestrainedAdvancePeriod;	// 0x1470
	bool	m_bSavedIsVisibleByEnemyWhileHiding;	// 0x1474
	float	m_flLastTimeVisibleByEnemyWhileHiding;	// 0x1478
	int		m_iUnknown147c;	// 0x147c
	int		m_iUnknown1480;	// 0x1480
	float	m_flLastMovementTagTime;	// 0x1484
	int		m_iLastAnimEventHandled;	// 0x1488
	Vector	m_vecAlternativeFireTarget;	// 0x148c
	int		m_iTacticalVariant;	// 0x1498
	int		m_iPathfindingVariant;	// 0x149c
	int		m_iWeaponChoice;	// 0x14a0 (name unknown): set by ChooseWeapon, read by SelectModel/SelectWeapon; sizeof 0x14a4
};

#endif // AI_BASEMARINE_H

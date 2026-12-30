//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the HECU marines (npc_human_grunt, _grenadier, _medic, _commander)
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
#include <functional>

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
	virtual bool FVisible( CBaseEntity *pEntity, int traceMask = MASK_BLOCKLOS, CBaseEntity **ppBlocker = NULL );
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
	virtual int SelectFailSchedule( int a0, int a1, AI_TaskFailureCode_t a2 );
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual void TaskFail( AI_TaskFailureCode_t a0 );
	virtual void TaskFail( char const* a0 );
	virtual void BuildScheduleTestBits();
	virtual void PlayFlinchGesture();
	virtual int SelectFlinchSchedule();
	virtual void SetCondition( int a0 );
	virtual NPC_STATE SelectIdealState();
	virtual void SetActivity( Activity a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual int GetSoundInterests();
	virtual float HearingSensitivity() { return 1.0; }
	virtual bool ShouldPickADeathPose();
	virtual bool IsMedic() { return false; }
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual void LostEnemySound();
	virtual void FoundEnemySound();
	virtual void SpeakSentence( int a0 );
	virtual bool MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 );
	virtual float MaxYawSpeed();
	virtual float GetJumpGravity() const { return 1.8f; }
	virtual bool OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 );
	virtual bool IsCurTaskContinuousMove();
	virtual Vector EyeOffset( Activity a0 );
	virtual bool UpdateEnemyMemory( CBaseEntity *pEnemy, const Vector &position, CBaseEntity *pInformer = NULL );
	virtual float GetReactionDelay( CBaseEntity* a0 );
	virtual int RangeAttack2Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual bool OnBeginMoveAndShoot();
	virtual void OnEndMoveAndShoot();
	virtual bool WeaponLOSCondition( Vector const& a0, Vector const& a1, bool a2 );
	virtual bool IsWaitingToRappel() { return m_RappelBehavior.IsWaitingToRappel(); }
	virtual void BeginRappel() { m_RappelBehavior.BeginRappel(); }
	virtual bool IsSquadmateInSpread( Vector const& a0, Vector const& a1, float a2, float a3 );
	virtual Vector GetActualShootPosition( Vector const& a0 );
	virtual bool ShouldMoveAndShoot();
	virtual void NotifyDeadFriend( CBaseEntity* a0 );
	virtual const char* GetSquadSlotDebugName( int a0 );
	virtual Vector GetCrouchEyeOffset();
	virtual bool CreateBehaviors();
	virtual bool PickTacticalLookTarget( AILookTargetArgs_t* a0 );
	virtual const char * SelectRandomExpressionForState( NPC_STATE a0 );
	virtual bool IsCommander() { return false; }
	virtual bool IsGrenadier() { return false; }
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

	CAI_BaseMarine();

	void			SetupSpeechConcepts();
	bool			IsPlayingReloadingGesture();

	int				SelectScheduleAttack();
	bool			CheckCanThrowGrenade( const Vector &vecTarget );
	bool			CheckCanAltFireTarget( const Vector &vecTarget );
	bool			CanAltFireEnemy( bool bUseFreeKnowledge );
	bool			CanGrenadeEnemy( bool bUseFreeKnowledge = true );
	Vector			GetAltFireTarget();
	float			GetMovementSpeedScale() const;

	bool			HasShotgun();
	bool			ActiveWeaponIsFullyLoaded();
	bool			IsUsingTacticalVariant( int variant );
	bool			IsUsingPathfindingVariant( int variant ) { return m_iPathfindingVariant == variant; }

	void			AnnounceAssault();
	void			AnnounceEnemyType( CBaseEntity *pEnemy );
	void			AnnounceEnemyKill( CBaseEntity *pEnemy );

	Vector			GetReasonableSuppressionPoint();
	bool			ShouldIgnoreCurrentFailedTask();

	void			ExecuteLambdaExpressionForEachMarine( std::function<void( CAI_BaseMarine * )> expression, float flRadius );
	void			AlertNearbyBuddies();
	void			DeferSquadGrenades();
	void			DeferSquadAlternativeFire();

	//=========================================================
	// Marine schedules
	//=========================================================
	enum
	{
		SCHED_MARINE_SUPPRESS = BaseClass::NEXT_SCHEDULE,	// TranslateSchedule() turns it into SCHED_RANGE_ATTACK1
		SCHED_MARINE_COMBAT_FAIL,
		SCHED_MARINE_VICTORY_DANCE,
		SCHED_MARINE_COMBAT_FACE,						// never picked
		SCHED_MARINE_HIDE_AND_RELOAD,
		SCHED_MARINE_BACK_AWAY_AND_RELOAD,
		SCHED_MARINE_MOVE_AWAY_AND_RELOAD,
		SCHED_MARINE_SIGNAL_SUPPRESS,					// never picked
		SCHED_MARINE_ASSAULT,
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_ARC_TO_ENEMY_LOS,
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_RADIUS_TO_ENEMY_LOS,
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_LKP_LOS,
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_LOS,
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY,
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_IGNORE_LIGHT_PAIN,
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_ARC_TO_ENEMY_LOS,
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_RADIUS_TO_ENEMY_LOS,
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY_LKP_LOS,
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY_LOS,
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY,
		SCHED_MARINE_SUPPRESSION_PROTOCOL_LAST_RESORT,
		SCHED_MARINE_RANGE_ATTACK1_MOVE_RANDOM_NODE,
		SCHED_MARINE_RANGE_ATTACK1_MOVE_COVER_FROM_ORIGIN,
		SCHED_MARINE_RANGE_ATTACK1_MOVE_AWAY,
		SCHED_MARINE_RANGE_ATTACK2,
		SCHED_MARINE_TAKE_COVER_FROM_BEST_SOUND,
		SCHED_MARINE_RUN_AWAY_FROM_BEST_SOUND,
		SCHED_MARINE_GRENADE_AND_RELOAD,
		SCHED_MARINE_PATROL,
		SCHED_MARINE_BUGBAIT_DISTRACTION,
		SCHED_MARINE_CHARGE_TURRET,
		SCHED_MARINE_PATROL_ENEMY,
		SCHED_MARINE_BURNING_STAND,						// flail for 2 to 5 seconds, then die
		SCHED_MARINE_AR2_ALTFIRE,						// the commander's MP5 grenade
		SCHED_MARINE_FORCED_GRENADE_THROW,
		SCHED_MARINE_MOVE_TO_FORCED_GREN_LOS,
		SCHED_MARINE_FACE_IDEAL_YAW,
		SCHED_MARINE_PLAY_CAT_AND_MOUSE,				// dodge out of sight, then wait there and shoot when possible
		NEXT_SCHEDULE,
	};

	//=========================================================
	// Marine tasks
	//=========================================================
	enum
	{
		TASK_MARINE_FACE_TOSS_DIR = BaseClass::NEXT_TASK,
		TASK_MARINE_IGNORE_ATTACKS,
		TASK_MARINE_SIGNAL_BEST_SOUND,
		TASK_MARINE_DEFER_SQUAD_GRENADES,
		TASK_MARINE_CHASE_ENEMY_CONTINUOUSLY,
		TASK_MARINE_DIE_INSTANTLY,
		TASK_MARINE_PLAY_SEQUENCE_FACE_ALTFIRE_TARGET,
		TASK_MARINE_GET_PATH_TO_FORCED_GREN_LOS,
		TASK_MARINE_SET_STANDING,
		TASK_MARINE_SPEAK_GREN_SENTENCE,
		TASK_MARINE_SPEAK_ALERT_SENTENCE,
		TASK_MARINE_SPEAK_THROW_SENTENCE,
		TASK_MARINE_SPEAK_TAUNT_SENTENCE,
		TASK_MARINE_SPEAK_IDLE_SENTENCE,
		TASK_MARINE_SPEAK_ANSWER_SENTENCE,
		TASK_MARINE_SPEAK_HURTARM_SENTENCE,
		TASK_MARINE_SPEAK_HURTLEG_SENTENCE,
		TASK_MARINE_SPEAK_MEDIC_SENTENCE,
		TASK_MARINE_SPEAK_CHARGE_SENTENCE,
		TASK_MARINE_SPEAK_QUEST_SENTENCE,
		TASK_MARINE_SPEAK_COVER_SENTENCE,
		TASK_MARINE_SPEAK_HEAR_COMBAT_SENTENCE,
		TASK_MARINE_SUPPRESSION_PROTOCOL,				// throw a frag at the suppression point if possible
		TASK_MARINE_STORE_REASONABLE_SUPPRESSION_POINT_IN_SAVEPOSITION,
		TASK_MARINE_TRY_COURAGEOUS_FAILURE,
		TASK_MARINE_RESTRAINED_ADVANCE,					// walk or run the path for 2.25 to 4.6 seconds, then stop
		TASK_MARINE_PLAY_CAT_AND_MOUSE,
		NEXT_TASK
	};

	//=========================================================
	// Marine conditions
	//=========================================================
	enum Marine_Conds
	{
		COND_MARINE_NO_FIRE = BaseClass::NEXT_CONDITION,	// never set
		COND_MARINE_DEAD_FRIEND,						// never set
		COND_MARINE_SHOULD_PATROL,
		COND_MARINE_HIT_BY_BUGBAIT,
		COND_MARINE_ON_FIRE,
		COND_MARINE_ATTACK_SLOT_AVAILABLE,				// set during cat and mouse, but no schedule stops for it
		NEXT_CONDITION
	};

private:
	// Select the combat schedule
	int SelectCombatSchedule();

	// Chase the enemy, updating the target position as the player moves
	void StartTaskChaseEnemyContinuously( const Task_t *pTask );
	void RunTaskChaseEnemyContinuously( const Task_t *pTask );

public:
	class CMarineStandoffBehavior : public CAI_ComponentWithOuter<CAI_BaseMarine, CAI_StandoffBehavior>
	{
		typedef CAI_ComponentWithOuter<CAI_BaseMarine, CAI_StandoffBehavior> BaseClass;

		virtual int SelectScheduleAttack()
		{
			int result = GetOuter()->SelectScheduleAttack();
			if ( result == SCHED_NONE )
				result = BaseClass::SelectScheduleAttack();
			return result;
		}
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
	bool	m_bInC2A2C;	// 0x1440: map is bm_c2a2c
	bool	m_bInC2A2CChaseSquad;	// 0x1441: squad is c2a2c_chase_squad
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
	bool	m_bForceHidingUpdate;	// 0x147c
	float	m_flLastBuddyAlertTime;	// 0x1480
	float	m_flLastMovementTagTime;	// 0x1484

public:
	int		m_iLastAnimEventHandled;	// 0x1488
	Vector	m_vecAlternativeFireTarget;	// 0x148c
	int		m_iTacticalVariant;	// 0x1498
	int		m_iPathfindingVariant;	// 0x149c

protected:
	string_t	m_iszWeaponChoice;	// 0x14a0 (name unknown): set by ChooseWeapon, read by SelectModel/SelectWeapon; sizeof 0x14a4
};

#endif // AI_BASEMARINE_H

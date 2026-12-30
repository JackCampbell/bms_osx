//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_xortEB, the vortigaunt of the Earth chapters. Maps get this class for npc_alien_slave and
//			npc_vortigaunt too. It is a copy of npc_xort.cpp that controllers cannot possess, has no neutral
//			state, and can dodge.
//
//	Zap		from 70 units to any distance it can see, every 6 s, 30 damage
//	Claw	within 75 units, 20 damage applied twice (see HandleAnimEvent)
//	Dispel	shock wave when an enemy is within 192 units, every 12 s, 32 damage and a throw
//	Dodge	a side step while it chases, or a sideways push during attacks. Easy: never. Normal: once per
//			cooldown (7 s and 8 s). Hard: twice (5 s and 6 s).
//
// skill.cfg sets no sk_xorteb_* at all, so the defaults below are what the game uses. The sk_alien_slave_*
// values only reach this NPC through the two claw view kicks.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_hint.h"
#include "ai_hull.h"
#include "ai_moveprobe.h"
#include "ai_memory.h"
#include "ai_squad.h"
#include "ai_squadslot.h"
#include "ai_baseactor.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_follow.h"
#include "ai_behavior_force_leap.h"
#include "npcevent.h"
#include "activitylist.h"
#include "eventlist.h"
#include "ammodef.h"
#include "gamerules.h"
#include "soundent.h"
#include "props.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#include "beam_shared.h"
#include "Sprite.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_xorteb_health( "sk_xorteb_health", "70", FCVAR_CHEAT );
ConVar sk_xorteb_health_regen_rate( "sk_xorteb_health_regen_rate", "5", FCVAR_CHEAT );	// health per second between XortEnableHealing and XortDisableHealing
ConVar sk_xorteb_healing_search_threshold_min( "sk_xorteb_healing_search_threshold_min", "0.1", FCVAR_CHEAT );
ConVar sk_xorteb_healing_search_threshold_max( "sk_xorteb_healing_search_threshold_max", "0.5", FCVAR_CHEAT );
ConVar sk_xorteb_healing_break_threshold_min( "sk_xorteb_healing_break_threshold_min", "0.8", FCVAR_CHEAT );
ConVar sk_xorteb_healing_break_threshold_max( "sk_xorteb_healing_break_threshold_max", "1", FCVAR_CHEAT );
ConVar sk_xorteb_zap_cone( "sk_xorteb_zap_cone", "0.86602540378443864676372317075294", FCVAR_CHEAT );	// cosine, 30 degrees; if the player is outside it, the zap goes straight ahead
ConVar sk_xorteb_zap_cone_non_player( "sk_xorteb_zap_cone_non_player", "0.34", FCVAR_CHEAT );	// the same against NPCs, about 70 degrees
ConVar sk_xorteb_zap_cone_2ndTest( "sk_xorteb_zap_cone_2ndTest", "0.965925826289", FCVAR_CHEAT );	// 15 degrees: a target that moved further than this during the charge is missed
ConVar sk_xorteb_dmg_zap( "sk_xorteb_dmg_zap", "30", FCVAR_CHEAT );	// the XortEB part of skill.cfg sets sk_xort_dmg_zap, not this one
ConVar sk_xorteb_dmg_zap_lav( "sk_xorteb_dmg_zap_lav", "30", FCVAR_CHEAT );	// no effect, nor has the next one, see ZapBeam
ConVar sk_xorteb_dmg_zap_abrams( "sk_xorteb_dmg_zap_abrams", "30", FCVAR_CHEAT );
ConVar sk_xorteb_charge_time( "sk_xorteb_charge_time", "1.5", FCVAR_CHEAT );	// not seconds: multiplies the length of the zap animation
ConVar sk_xorteb_zap_cooldown( "sk_xorteb_zap_cooldown", "6", FCVAR_CHEAT );
ConVar sk_xorteb_dmg_claw( "sk_xorteb_dmg_claw", "20", 0 );
ConVar sk_xorteb_claw_range( "sk_xorteb_claw_range", "75", 0 );
// These two have the same console name, so they are one variable, and the later default wins: the dispel does 32
// to players as well. Setting sk_xorteb_dispel_dmg changes both.
ConVar sk_xorteb_dispel_damage( "sk_xorteb_dispel_dmg", "25", FCVAR_CHEAT );
ConVar sk_xorteb_dispel_damage_npc( "sk_xorteb_dispel_dmg", "32", FCVAR_CHEAT );
ConVar sk_xorteb_dispel_force( "sk_xorteb_dispel_force", "450", FCVAR_CHEAT );
ConVar sk_xorteb_dispel_forcez( "sk_xorteb_dispel_forcez", "256", FCVAR_CHEAT );
ConVar sk_xorteb_dispel_punch_angle( "sk_xorteb_dispel_angle", "0", FCVAR_CHEAT );
ConVar sk_xorteb_dispel_range( "sk_xorteb_dispel_range", "192", 0 );	// where it starts one; the wave itself reaches 1.5 times this
ConVar sk_xorteb_dispel_time( "sk_xorteb_dispel_time", "12", FCVAR_CHEAT );
ConVar sk_xorteb_dispel_enable( "sk_xorteb_dispel_enable", "1", FCVAR_CHEAT );	// not used, nor is the next one
ConVar sk_xorteb_dispel_evil_forced_time( "sk_xorteb_dispel_evil_forced_time", "20", FCVAR_CHEAT );
ConVar sk_xorteb_dispel_evil_forced_num_enemy_threshold( "sk_xorteb_dispel_evil_forced_num_enemy_threshold", "3", FCVAR_CHEAT );
ConVar sk_xorteb_bullet_dmg_scale( "sk_xorteb_bullet_dmg_scale", "1", FCVAR_CHEAT );
ConVar sk_xorteb_357_dmg_scale( "sk_xorteb_357_dmg_scale", "1", FCVAR_CHEAT );	// applied twice, in TraceAttack and OnTakeDamage_Alive: 2 gives 4 times the damage
ConVar sk_xorteb_buckshot_dmg_scale( "sk_xorteb_buckshot_dmg_scale", "1", FCVAR_CHEAT );
ConVar sk_xorteb_fear_hp_threshold_inner( "sk_xorteb_fear_hp_threshold_inner", "20", FCVAR_CHEAT, "approx 1/3 of max health" );	// not used, nor is the next one
ConVar sk_xorteb_fear_hp_threshold_outer( "sk_xorteb_fear_hp_threshold_outer", "35", FCVAR_CHEAT, "approx 1/2 of max health" );
ConVar sk_xorteb_dmg_call_everyone_ignore_radius( "sk_xorteb_dmg_call_everyone", "1", FCVAR_CHEAT );	// 0 = calls only its squad, 1 = also every npc_xortEB within the radius
ConVar sk_xorteb_dmg_call_radius( "sk_xorteb_dmg_call_radius", "1100", FCVAR_CHEAT );
ConVar sk_xorteb_dmg_call_cooldown( "sk_xorteb_dmg_call_cooldown", "20000.0", FCVAR_CHEAT );	// seconds, so one call per life
// No effect from here to sk_xorteb_fear_deadalive_detect_rad: this version makes no call when it sees an enemy
ConVar sk_xorteb_dmg_call_hp_threshold_for_neutrals( "sk_xorteb_dmg_call_hp_threshold_for_neutrals", "0.5", FCVAR_CHEAT );
ConVar sk_xorteb_alert_call_everyone( "sk_xorteb_alert_call_everyone", "1", FCVAR_CHEAT );
ConVar sk_xorteb_alert_call_radius( "sk_xorteb_alert_call_radius", "1100", FCVAR_CHEAT );
ConVar sk_xorteb_alert_call_cooldown( "sk_xorteb_alert_call_cooldown", "6.0", FCVAR_CHEAT );
ConVar sk_xorteb_alert_call_chance_out_of_100( "sk_xorteb_alert_call_chance_out_of_100", "60", FCVAR_CHEAT );
ConVar sk_xorteb_fear_deadalive_detect_rad( "sk_xorteb_fear_deadalive_detect_rad", "1100", FCVAR_CHEAT );
ConVar sk_xorteb_cornered_force_dispel_chance( "sk_xorteb_cornered_force_dispel_chance", "50", FCVAR_CHEAT, "Chance out of 100" );
ConVar sk_xorteb_evade_cooldown( "sk_xorteb_evade_cooldown", "10", FCVAR_CHEAT );	// not used, nor are the next two
ConVar sk_xorteb_evade_stuck_threshold_time( "sk_xorteb_evade_stuck_threshold_time", "9999", FCVAR_CHEAT );
ConVar sk_xorteb_zap_evil_ignore_chance( "sk_xorteb_zap_evil_ignore_chance", "40", FCVAR_CHEAT );
ConVar sk_xorteb_zap_attack_slots( "sk_xorteb_zap_attack_slots", "2", FCVAR_CHEAT, "-1 to disable the slot system. Determines max number of xort that can zap you at same time. " );	// per squad, at most 10
ConVar sk_xorteb_state_override( "sk_xorteb_state_override", "-1", FCVAR_CHEAT, "-1:OFF, 0:Neutral 1:Evil 2:Possed 3:Dispel" );	// not used
ConVar sk_xorteb_fear_node_search_rad( "sk_xorteb_fear_node_search_rad", "1100", FCVAR_CHEAT );	// used for heal nodes too
ConVar sk_xorteb_heal_node_search_rad( "sk_xorteb_heal_node_search_rad", "600", FCVAR_CHEAT );	// not used
// Fear points and the fear level they give (-2 bravest, 2 most afraid). sk_xorteb_fp_* are the points for each
// event. Only the player causes them, not fights between NPCs.
ConVar sk_xorteb_level_threshold_brave_2( "sk_xorteb_level_threshold_brave_2", "-200", FCVAR_CHEAT );
ConVar sk_xorteb_level_threshold_brave_1( "sk_xorteb_level_threshold_brave_1", "-100", FCVAR_CHEAT );
ConVar sk_xorteb_level_threshold_afraid_1( "sk_xorteb_level_threshold_afraid_1", "100", FCVAR_CHEAT );
ConVar sk_xorteb_level_threshold_afraid_2( "sk_xorteb_level_threshold_afraid_2", "200", FCVAR_CHEAT );
ConVar sk_xorteb_fp_squad_mem_death( "sk_xorteb_fp_squad_mem_death", "150", FCVAR_CHEAT );
ConVar sk_xorteb_fp_squad_mem_death_in_vision( "sk_xorteb_fp_squad_mem_death_in_vision", "100", FCVAR_CHEAT );
ConVar sk_xorteb_fp_friendly_death_vision( "sk_xorteb_fp_friendly_death_vision", "80", FCVAR_CHEAT );
ConVar sk_xorteb_fp_damage_from_player( "sk_xorteb_fp_damage_from_player", "40", FCVAR_CHEAT );
ConVar sk_xorteb_fp_sees_dead_body( "sk_xorteb_fp_sees_dead_body", "30", FCVAR_CHEAT );	// not used
ConVar sk_xorteb_fp_damage_enemy( "sk_xorteb_fp_damage_enemy", "-20", FCVAR_CHEAT );	// hit the player with a dispel
ConVar sk_xorteb_fp_damage_enemy_with_zap( "sk_xorteb_fp_damage_enemy_with_zap", "-20", FCVAR_CHEAT );
ConVar sk_xorteb_fp_squad_mem_damage( "sk_xorteb_fp_squad_mem_damage", "-5", FCVAR_CHEAT );	// not used
// Main dodge = a full side step that interrupts chasing. Gesture dodge = a push during a zap, claw or dispel.
// "Slots" are how many dodges one slave can make per cooldown, not how many slaves may dodge at once. They are
// read when it spawns or a save is loaded.
ConVar sk_xorteb_dodge_main_enabled( "sk_xorteb_dodge_main_enabled", "1", FCVAR_CHEAT, "Enable Main Dodge" );
ConVar sk_xorteb_dodge_main_enabled_npc( "sk_xorteb_dodge_main_enabled_npc", "0", FCVAR_CHEAT, "Enable Main Dodge when xort's main target is another npc" );
ConVar sk_xorteb_dodge_cd( "sk_xorteb_dodge_cd", "7", FCVAR_CHEAT, "Cooldown for Interruptable / Scheduled based Dodge" );
ConVar sk_xorteb_dodge_cd_hard( "sk_xorteb_dodge_cd_hard", "5", FCVAR_CHEAT, "Cooldown for Interruptable / Scheduled based Dodge" );
ConVar sk_xorteb_dodge_main_slots_easy( "sk_xorteb_dodge_main_slots_easy", "0", FCVAR_CHEAT, "MAX 10" );
ConVar sk_xorteb_dodge_main_slots_medium( "sk_xorteb_dodge_main_slots_medium", "1", FCVAR_CHEAT, "MAX 10" );
ConVar sk_xorteb_dodge_main_slots_hard( "sk_xorteb_dodge_main_slots_hard", "2", FCVAR_CHEAT, "MAX 10" );
ConVar sk_xorteb_dodge_gesture_enabled( "sk_xorteb_dodge_gesture_enabled", "1", FCVAR_CHEAT, "Enable Gesture Based Dodge" );
ConVar sk_xorteb_dodge_gesture_slots_easy( "sk_xorteb_dodge_gesture_slots_easy", "0", FCVAR_CHEAT, "MAX 10" );
ConVar sk_xorteb_dodge_gesture_slots_medium( "sk_xorteb_dodge_gesture_slots_medium", "1", FCVAR_CHEAT, "MAX 10" );
ConVar sk_xorteb_dodge_gesture_slots_hard( "sk_xorteb_dodge_gesture_slots_hard", "2", FCVAR_CHEAT, "MAX 10" );
ConVar sk_xorteb_dodge_gesture_cd( "sk_xorteb_dodge_gesture_cd", "8", FCVAR_CHEAT, "Cooldown for Gesture Dodge including Gesture anim play time" );
ConVar sk_xorteb_dodge_gesture_cd_hard( "sk_xorteb_dodge_gesture_cd_hard", "6", FCVAR_CHEAT, "Cooldown for Interruptable / Scheduled based Dodge" );
ConVar sk_xorteb_dodge_gesture_time( "sk_xorteb_dodge_gesture_time", "1.35", FCVAR_CHEAT, "Cooldown for gesture dodge" );
ConVar sk_xorteb_dodge_gesture_time_movement( "sk_xorteb_dodge_gesture_time_movement", "0.28", FCVAR_CHEAT, "Time duration for actual movement during gesture dodge" );	// only sets how much free floor it checks for: the push is a single one
ConVar sk_xorteb_dodge_move_speed( "sk_xorteb_dodge_move_speed", "140", FCVAR_CHEAT, "Speed of movement during gesture dodge" );	// units/s added sideways, once
ConVar sk_xorteb_dodge_chance_gesture( "sk_xorteb_dodge_chance_gesture", "45", FCVAR_CHEAT, "Chance (out of 100) to trigger gesture dodge when xort is in Enemy's aim" );
ConVar sk_xorteb_dodge_chance_gesture_hard( "sk_xorteb_dodge_chance_gesture_hard", "55", FCVAR_CHEAT, "Chance (out of 100) to trigger gesture dodge when xort is in Enemy's aim" );
// Seconds between two checks of where the enemy aims
ConVar sk_xorteb_dodge_span_random_minimum_gesture( "sk_xorteb_dodge_span_random_minimum_gesture", "0", FCVAR_CHEAT );
ConVar sk_xorteb_dodge_span_random_maximum_gesture( "sk_xorteb_dodge_span_random_maximum_gesture", "0.5", FCVAR_CHEAT );
ConVar sk_xorteb_dodge_span_random_minimum_main( "sk_xorteb_dodge_span_random_minimum_main", "0.32", FCVAR_CHEAT );
ConVar sk_xorteb_dodge_span_random_maximum_main( "sk_xorteb_dodge_span_random_maximum_main", "1.25", FCVAR_CHEAT );
ConVar sk_xorteb_dodge_chance_main( "sk_xorteb_dodge_chance_main", "60", FCVAR_CHEAT, "Chance (out of 100) to trigger MAIN DODGE when xort is in Enemy's aim" );	// a failed roll makes it dodge as well, see GatherConditions
ConVar sk_xorteb_interrupt_disable_time( "sk_xorteb_interrupt_disable_time", "4.0", FCVAR_CHEAT );	// seconds it ignores enemies while running to cover

#define HINT_XORT_FEAR_NODE		1202
#define HINT_XORT_HEAL_NODE		1204

#define XORT_NODE_SEARCH_RADIUS	999999.0f

extern bool IsPlayerHoldingItem( CBaseEntity *pEntity );
extern bool BreakOrDropPlayerHeldItem( CBaseEntity *pBreaker, CBaseEntity *pHeld, CTakeDamageInfo *pInfo, float flDamage );

enum XortState_t
{
	XORT_STATE_NEUTRAL = 0,
	XORT_STATE_EVIL,
	XORT_STATE_POSSESSED,
	XORT_STATE_DISPEL,
};

// defined in npc_alien_slave.cpp
extern int AE_VORTIGAUNT_CLAW_LEFT;
extern int AE_VORTIGAUNT_CLAW_RIGHT;
extern int AE_VORTIGAUNT_ZAP_POWERUP;
extern int AE_VORTIGAUNT_ZAP_SHOOT;
extern int AE_VORTIGAUNT_ZAP_DONE;
extern int AE_VORTIGAUNT_SWING_SOUND;
extern int AE_VORTIGAUNT_SHOOT_SOUNDSTART;
extern int AE_VORTIGAUNT_START_DISPEL;
extern int AE_VORTIGAUNT_ACCEL_DISPEL;
extern int AE_VORTIGAUNT_DISPEL;
extern int ACT_VORTIGAUNT_DISPEL;
extern ConVar sk_alien_slave_viewpunch_claw_left;
extern ConVar sk_alien_slave_viewpunch_claw_right;

// defined in npc_xort.cpp
extern int AE_VORTIGAUNT_START_HEAL_GLOW;
extern int ACT_VORTIGAUNT_CALL_FOR_HELP;
extern int ACT_VORTIGAUNT_CHATTER;
extern int ACT_IDLE_TO_SCARED;
extern int ACT_SCARED_IDLE;
extern int ACT_SCARED_IDLE_LOOPED;
extern int ACT_SCARED_TO_IDLE;
extern int ACT_VORT_DODGE_LEFT;
extern int ACT_VORT_DODGE_RIGHT;
extern int ACT_TELEPORT_LAND;

int ACT_VORT_DODGE_LEFT_GESTURE;
int ACT_VORT_DODGE_RIGHT_GESTURE;

//=============================================================================
// CNPC_XortEB
//=============================================================================
class CNPC_XortEB : public CAI_BaseActor
{
	DECLARE_CLASS( CNPC_XortEB, CAI_BaseActor );
	DEFINE_CUSTOM_AI;

public:
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CNPC_XortEB();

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
	inline void	RefineZapAim( const Vector &vecSrc, Vector &vecAim );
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
	void	InputAddFearPoints( inputdata_t &inputdata );

	void	AddFearPoints( int nPoints );
	void	SetUpDodges( void );
	void	ResetDodges_Main( void );
	void	ResetDodges_Gesture( void );
	int		SelectCombatSchedule( void );
	int		SelectCombatScheduleEvil( void );
	int		SelectCombatScheduleEvil_Brave( void );
	int		SelectCombatScheduleEvil_Afraid( void );
	int		TestAndSelectSideStepRandomly( void );
	int	TestAndSelectSideStepRandomly_Gesture( void );
	bool	TestSideStepDodge( Vector vecStart, Vector vecEnd );
	int		UpdateEnemyGunDirectionAvoidance( bool bGesture, int nTime, int nChance );
	CAI_Hint *FindFearNode( float flRadius );
#ifndef BMS_WIN32_SERVER
#ifdef _MSC_VER
	__declspec(noinline) CAI_Hint *FindFearNodeInline( float flRadius );
#else
	FORCEINLINE CAI_Hint *FindFearNodeInline( float flRadius );
#endif
#endif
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
		SCHED_XORTEB_RANGE_ATTACK = BaseClass::NEXT_SCHEDULE,
		SCHED_XORTEB_MELEE_ATTACK1,
		SCHED_XORTEB_UNUSED,
		SCHED_XORTEB_TAKE_COVER,
		SCHED_XORTEB_TAKE_COVER_STRAFE,
		SCHED_XORTEB_DISPEL_ATTACK,
		SCHED_XORTEB_DISPEL_ATTACK_NOFACING,
		SCHED_XORTEB_CHASE_ENEMY,
		SCHED_XORTEB_CHASE_ENEMY_STRAFE,
		SCHED_XORTEB_CHASE_ENEMY_AFTER_DODGE,
		SCHED_XORTEB_STRAFE_LEFT,
		SCHED_XORTEB_STRAFE_RIGHT,
		SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE,
		SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE_LOOPED,
		SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE_SCRIPTED_LOOPED,
		SCHED_XORTEB_RUN_TO_HEAL_NODE,
		SCHED_XORTEB_STAY_FOR_HEAL,
		SCHED_XORTEB_DOGE_MAIN,
		SCHED_XORTEB_WET_MY_PANTS,
		SCHED_XORTEB_TELEPORT,
		NEXT_SCHEDULE,

		TASK_XORTEB_STRAFE_LEFT = BaseClass::NEXT_TASK,
		TASK_XORTEB_STRAFE_RIGHT,
		TASK_XORTEB_FIND_FEAR_NODE,
		TASK_XORTEB_FIND_HEAL_NODE,
		TASK_XORTEB_HEALING_IDLE,
		TASK_XORTEB_CALL_FOR_HELP,
		TASK_XORTEB_CHECK_SIDESTEP,
		TASK_XORTEB_DODGE_GESTURE_CHECK_ENABLE,			// this and the next one switch the gesture dodge on and off around an attack
		TASK_XORTEB_DODGE_GESTURE_CHECK_DISABLE,
		TASK_XORTEB_DODGEMAIN_EXECUTE,
		TASK_XORTEB_DISABLE_DODGE_MAIN,
		TASK_XORTEB_ENABLE_DODGE_MAIN,
		TASK_XORTEB_DODGE_MAIN_RESTORE_PREV_SCHEDULE,	// does nothing; a new schedule is picked after the dodge
		TASK_XORTEB_DISABLE_RUNAWAY_INTERRUPTS,
		TASK_XORTEB_ENABLE_RUNAWAY_INTERRUPTS,
		NEXT_TASK,

		COND_XORTEB_SEARCH_FEAR_NODE = BaseClass::NEXT_CONDITION,	// never set
		COND_XORTEB_CORNERED,							// never set
		COND_XORTEB_FORCE_DISPEL,
		COND_XORTEB_INTERRUPT_FEAR,
		COND_XORTEB_INTERRUPT_FEAR_SCRIPTED,
		COND_XORTEB_INTERRUPT_RUN_TO_HEAL,
		COND_XORTEB_INTERRUPT_HEALING,
		COND_XORTEB_CAN_SEARCH_FOR_HEAL,
		COND_XORTEB_CAN_DODGEMAIN,
		NEXT_CONDITION,

		SQUAD_SLOT_XORTEB_ZAP_ATTACK_1 = LAST_SHARED_SQUADSLOT,
		SQUAD_SLOT_XORTEB_ZAP_ATTACK_2,
		SQUAD_SLOT_XORTEB_ZAP_ATTACK_3,
		SQUAD_SLOT_XORTEB_ZAP_ATTACK_4,
		SQUAD_SLOT_XORTEB_ZAP_ATTACK_5,
		SQUAD_SLOT_XORTEB_ZAP_ATTACK_6,
		SQUAD_SLOT_XORTEB_ZAP_ATTACK_7,
		SQUAD_SLOT_XORTEB_ZAP_ATTACK_8,
		SQUAD_SLOT_XORTEB_ZAP_ATTACK_9,
		SQUAD_SLOT_XORTEB_ZAP_ATTACK_10,
		NEXT_SQUADSLOT,
	};

	float					m_flNextIdleSoundTime;
	int						m_BodyTargetBone;

	CAI_ActBusyBehavior		m_ActBusyBehavior;
	CAI_StandoffBehavior	m_StandoffBehavior;
	CAI_AssaultBehavior		m_AssaultBehavior;
	CAI_FollowBehavior		m_FollowBehavior;
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;

	Vector					m_vShotDirection;
	int						m_nLightningSprite;
	float					m_flNextPainSoundTime;
	int						m_nRunZapSequence;
	int						m_nXortStateInitial;		// saved but not used
	CNetworkVar( int, m_nXortState );					// only drives the client's eye glow here; behaviour ignores it
	int						m_nFearLevel;
	float					m_flDistToEnemy;
	float					m_flUnknown131c;
	float					m_flUnknown1320;
	float					m_flNextDispelTime;
	float					m_flUnknown1328;
	float					m_flUnknown132c;
	float					m_flNextZapTime;
	int						m_nDamageCall_IgnoreRadius;
	float					m_fDamageCallRadius;
	float					m_flNextDamageCallTime;
	bool					m_bUnknown1340;
	bool					m_bDeathCallDone;
	int						m_nAlertCallEveryone;
	float					m_fAlertCallRadius;
	float					m_flUnknown134c;
	float					m_flDispelTimeScale;		// always 1; for the zap cooldown as well
	float					m_flDispelDamageScale;		// always 1; for the zap damage as well
	float					m_flAnimRateScale;
	bool					m_bUnknown135c;				// nothing reads it; cleared when a zap fires
	bool					m_bHealingEnabled;
	float					m_flHealthRegenAccum;
	int						m_nHealSearchThreshold;
	int						m_nHealBreakThreshold;
	bool					m_bUnknown136c;				// set after a call for help, never read
	bool					m_bHasFearNodes;
	int						m_nFearPoints;
	int						m_nUnknown1374;
	bool					m_bPlayTeleportAnimOnSpawn;
	bool					m_bDisableSpells;
	bool					m_bCanFindHealingNodes;
	bool					m_bCanFindFearNodes;
	float					m_fNoInterruptTimer;		// until this time it ignores enemies and attack chances
	string_t				m_szFearNodeGrpName;
	string_t				m_szHealNodeGrpName;
	CAI_Hint				*m_pFoundHint;

	bool					m_DodgeMain_bCanDo;
	float					m_DodgeMain_CheckTime;
	int						m_DodgeMain_nLastRight;
	int						m_DodgeMain_nPrevSchedule;
	CUtlVectorFixed< float, 10 > m_DodgeMain_Slots;		// when each recent dodge stops counting
	int						m_DodgeMain_nMaxSlots;

	bool					m_DodgeGes_bCanDo;
	float					m_DodgeGes_PlayTime;
	float					m_DodgeGes_TimeMovement;
	float					m_DodgeGes_CheckTime;
	int						m_DodgeGes_nLastRight;
	CUtlVectorFixed< float, 10 > m_DodgeGes_Slots;
	int						m_DodgeGes_nMaxSlots;
};

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( npc_xortEB, CNPC_XortEB )

	DECLARE_ANIMEVENT( AE_VORTIGAUNT_CLAW_LEFT )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_CLAW_RIGHT )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ZAP_POWERUP )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ZAP_SHOOT )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ZAP_DONE )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_SWING_SOUND )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_SHOOT_SOUNDSTART )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_START_DISPEL )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ACCEL_DISPEL )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_DISPEL )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_START_HEAL_GLOW )

	DECLARE_ACTIVITY( ACT_VORTIGAUNT_DISPEL )
	DECLARE_ACTIVITY( ACT_VORTIGAUNT_CALL_FOR_HELP )
	DECLARE_ACTIVITY( ACT_VORTIGAUNT_CHATTER )
	DECLARE_ACTIVITY( ACT_IDLE_TO_SCARED )
	DECLARE_ACTIVITY( ACT_SCARED_IDLE )
	DECLARE_ACTIVITY( ACT_SCARED_IDLE_LOOPED )
	DECLARE_ACTIVITY( ACT_SCARED_TO_IDLE )
	DECLARE_ACTIVITY( ACT_VORT_DODGE_LEFT )
	DECLARE_ACTIVITY( ACT_VORT_DODGE_RIGHT )
	DECLARE_ACTIVITY( ACT_VORT_DODGE_LEFT_GESTURE )
	DECLARE_ACTIVITY( ACT_VORT_DODGE_RIGHT_GESTURE )
	DECLARE_ACTIVITY( ACT_TELEPORT_LAND )

	DECLARE_TASK( TASK_XORTEB_STRAFE_LEFT )
	DECLARE_TASK( TASK_XORTEB_STRAFE_RIGHT )
	DECLARE_TASK( TASK_XORTEB_FIND_FEAR_NODE )
	DECLARE_TASK( TASK_XORTEB_FIND_HEAL_NODE )
	DECLARE_TASK( TASK_XORTEB_HEALING_IDLE )
	DECLARE_TASK( TASK_XORTEB_CALL_FOR_HELP )
	DECLARE_TASK( TASK_XORTEB_CHECK_SIDESTEP )
	DECLARE_TASK( TASK_XORTEB_DODGE_GESTURE_CHECK_ENABLE )
	DECLARE_TASK( TASK_XORTEB_DODGE_GESTURE_CHECK_DISABLE )
	DECLARE_TASK( TASK_XORTEB_DODGEMAIN_EXECUTE )
	DECLARE_TASK( TASK_XORTEB_DISABLE_DODGE_MAIN )
	DECLARE_TASK( TASK_XORTEB_ENABLE_DODGE_MAIN )
	DECLARE_TASK( TASK_XORTEB_DODGE_MAIN_RESTORE_PREV_SCHEDULE )
	DECLARE_TASK( TASK_XORTEB_DISABLE_RUNAWAY_INTERRUPTS )
	DECLARE_TASK( TASK_XORTEB_ENABLE_RUNAWAY_INTERRUPTS )

	DECLARE_CONDITION( COND_XORTEB_SEARCH_FEAR_NODE )
	DECLARE_CONDITION( COND_XORTEB_CORNERED )
	DECLARE_CONDITION( COND_XORTEB_FORCE_DISPEL )
	DECLARE_CONDITION( COND_XORTEB_INTERRUPT_FEAR )
	DECLARE_CONDITION( COND_XORTEB_INTERRUPT_FEAR_SCRIPTED )
	DECLARE_CONDITION( COND_XORTEB_INTERRUPT_RUN_TO_HEAL )
	DECLARE_CONDITION( COND_XORTEB_INTERRUPT_HEALING )
	DECLARE_CONDITION( COND_XORTEB_CAN_SEARCH_FOR_HEAL )
	DECLARE_CONDITION( COND_XORTEB_CAN_DODGEMAIN )

	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_1 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_2 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_3 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_4 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_5 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_6 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_7 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_8 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_9 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORTEB_ZAP_ATTACK_10 )

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_WET_MY_PANTS,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_IDLE_TO_SCARED\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_SCARED_IDLE\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_SCARED_TO_IDLE\tInterrupts\t\tCOND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_DOGE_MAIN,

		"\tTasks\t\tTASK_XORTEB_DODGEMAIN_EXECUTE\t\t\t\t\t\t0\t\tTASK_XORTEB_DODGE_MAIN_RESTORE_PREV_SCHEDULE\t\t0\tInterrupts\t\tCOND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_MELEE_ATTACK1,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_XORTEB_DODGE_GESTURE_CHECK_ENABLE\t\t\t\t\t\t0\t\tTASK_STOP_MOVING\t\t0\t\tTASK_FACE_ENEMY\t\t\t0\t\tTASK_ANNOUNCE_ATTACK\t1\t\tTASK_MELEE_ATTACK1\t\t0\t\tTASK_XORTEB_DODGE_GESTURE_CHECK_DISABLE\t\t\t\t\t\t0\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_ENEMY_OCCLUDED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_RANGE_ATTACK,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_XORTEB_DODGE_GESTURE_CHECK_ENABLE\t\t\t\t\t\t0\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t\t0\t\tTASK_ANNOUNCE_ATTACK\t\t\t0\t\tTASK_RANGE_ATTACK1\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t0.2\t\tTASK_XORTEB_DODGE_GESTURE_CHECK_DISABLE\t\t\t\t\t\t0\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_DISPEL_ATTACK,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_XORTEB_DODGE_GESTURE_CHECK_ENABLE\t\t\t\t\t\t0\t\tTASK_STOP_MOVING\t\t0\t\tTASK_FACE_ENEMY\t\t\t0\t\tTASK_PLAY_SEQUENCE\t\tACTIVITY:ACT_VORTIGAUNT_DISPEL\t\tTASK_XORTEB_DODGE_GESTURE_CHECK_DISABLE\t\t\t\t\t\t0\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_DISPEL_ATTACK_NOFACING,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_XORTEB_DODGE_GESTURE_CHECK_ENABLE\t\t\t\t\t\t0\t\tTASK_STOP_MOVING\t\t0\t\tTASK_PLAY_SEQUENCE\t\tACTIVITY:ACT_VORTIGAUNT_DISPEL\t\tTASK_XORTEB_DODGE_GESTURE_CHECK_DISABLE\t\t\t\t\t\t0\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_STRAFE_LEFT,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_XORTEB_STRAFE_LEFT\t\t\t0\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_STRAFE_RIGHT,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_XORTEB_STRAFE_RIGHT\t\t\t0\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_TAKE_COVER,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t0.2\t\tTASK_FIND_COVER_FROM_ENEMY\t\t0\t\tTASK_XORTEB_DISABLE_RUNAWAY_INTERRUPTS\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_REMEMBER\t\t\t\t\tMEMORY:INCOVER\t\tTASK_XORTEB_ENABLE_RUNAWAY_INTERRUPTS\t\t0\t\tTASK_SET_ACTIVITY\t\t\t\tACTIVITY:ACT_IDLE\t\tTASK_FACE_ENEMY\t\t\t\t\t0\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_LIGHT_DAMAGE\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE_SCRIPTED_LOOPED,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t0.2\t\tTASK_XORTEB_FIND_FEAR_NODE\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_REMEMBER\t\t\t\t\tMEMORY:INCOVER\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_IDLE_TO_SCARED\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_SCARED_IDLE_LOOPED\t\tTASK_WAIT_INDEFINITE\t\t\t0\tInterrupts\t\tCOND_XORTEB_INTERRUPT_FEAR_SCRIPTED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE_LOOPED,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t0.2\t\tTASK_XORTEB_FIND_FEAR_NODE\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_REMEMBER\t\t\t\t\tMEMORY:INCOVER\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_IDLE_TO_SCARED\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_SCARED_IDLE_LOOPED\t\tTASK_WAIT_INDEFINITE\t\t\t0\tInterrupts\t\tCOND_XORTEB_INTERRUPT_FEAR_SCRIPTED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t0.2\t\tTASK_XORTEB_FIND_FEAR_NODE\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_REMEMBER\t\t\t\t\tMEMORY:INCOVER\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_IDLE_TO_SCARED\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_SCARED_IDLE\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_SCARED_TO_IDLE\t\tTASK_FACE_ENEMY\t\t\t\t\t0\tInterrupts\t\tCOND_XORTEB_INTERRUPT_FEAR_SCRIPTED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_RUN_TO_HEAL_NODE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t0.2\t\tTASK_XORTEB_FIND_HEAL_NODE\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_REMEMBER\t\t\t\t\tMEMORY:INCOVER\t\tTASK_SET_ACTIVITY\t\t\t\tACTIVITY:ACT_IDLE\t\tTASK_FACE_ENEMY\t\t\t\t\t0\tInterrupts\t\tCOND_XORTEB_INTERRUPT_RUN_TO_HEAL"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_STAY_FOR_HEAL,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t0.2\t\tTASK_SET_ACTIVITY\t\t\t\tACTIVITY:ACT_IDLE\t\tTASK_FACE_ENEMY\t\t\t\t\t0\t\tTASK_XORTEB_HEALING_IDLE\t\t\t0\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_XORTEB_INTERRUPT_HEALING"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_TAKE_COVER_STRAFE,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t0.2\t\tTASK_FIND_COVER_FROM_ENEMY\t\t0\t\tTASK_STRAFE_PATH\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_REMEMBER\t\t\t\t\tMEMORY:INCOVER\t\tTASK_SET_ACTIVITY\t\t\t\tACTIVITY:ACT_IDLE\t\tTASK_FACE_ENEMY\t\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t1\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_LIGHT_DAMAGE\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2       COND_SEE_ENEMY       COND_SEE_PLAYER"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_CHASE_ENEMY,

		"\tTasks\t\tTASK_FACE_ENEMY\t\t\t\t\t0\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_SET_FAIL_SCHEDULE\t\t\tSCHEDULE:SCHED_CHASE_ENEMY_FAILED\t\tTASK_GET_CHASE_PATH_TO_ENEMY\t300\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t\t0\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_ENEMY_UNREACHABLE\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_RANGE_ATTACK2\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_TOO_CLOSE_TO_ATTACK\t\tCOND_TASK_FAILED\t\tCOND_LOST_ENEMY\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_BETTER_WEAPON_AVAILABLE\t\tCOND_XORTEB_CAN_DODGEMAIN"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_CHASE_ENEMY_STRAFE,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t\t0\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_SET_FAIL_SCHEDULE\t\t\tSCHEDULE:SCHED_CHASE_ENEMY_FAILED\t\tTASK_GET_CHASE_PATH_TO_ENEMY\t300\t\tTASK_STRAFE_PATH\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t\t0\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_ENEMY_UNREACHABLE\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_RANGE_ATTACK2\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_TOO_CLOSE_TO_ATTACK\t\tCOND_TASK_FAILED\t\tCOND_LOST_ENEMY\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_BETTER_WEAPON_AVAILABLE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_CHASE_ENEMY_AFTER_DODGE,

		"\tTasks\t\tTASK_XORTEB_DISABLE_DODGE_MAIN\t\t\t\t\t\t0\t\tTASK_XORTEB_DODGEMAIN_EXECUTE\t0\t\tTASK_SET_FAIL_SCHEDULE\t\t\tSCHEDULE:SCHED_CHASE_ENEMY_FAILED\t\tTASK_GET_CHASE_PATH_TO_ENEMY\t300\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t\t0\t\tTASK_XORTEB_ENABLE_DODGE_MAIN\t\t\t\t\t\t0\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_ENEMY_UNREACHABLE\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_RANGE_ATTACK2\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_TOO_CLOSE_TO_ATTACK\t\tCOND_TASK_FAILED\t\tCOND_LOST_ENEMY\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_BETTER_WEAPON_AVAILABLE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORTEB_TELEPORT,

		"\tTasks\t\tTASK_STOP_MOVING\t\t0\t\tTASK_PLAY_SEQUENCE\t\tACTIVITY:ACT_TELEPORT_LAND\tInterrupts\t\tCOND_NO_CUSTOM_INTERRUPTS\t\tCOND_XORTEB_CAN_DODGEMAIN"
	)

AI_END_CUSTOM_NPC()


BEGIN_DATADESC( CNPC_XortEB )
	DEFINE_FIELD( m_BodyTargetBone, FIELD_INTEGER ),
	DEFINE_FIELD( m_vShotDirection, FIELD_VECTOR ),
	DEFINE_FIELD( m_nLightningSprite, FIELD_INTEGER ),
	DEFINE_FIELD( m_flNextPainSoundTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_nRunZapSequence, FIELD_INTEGER ),
	DEFINE_FIELD( m_nXortStateInitial, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_nXortState, FIELD_INTEGER, "XortState" ),
	DEFINE_FIELD( m_nFearLevel, FIELD_INTEGER ),		// not a map key
	DEFINE_FIELD( m_nFearPoints, FIELD_INTEGER ),
	DEFINE_FIELD( m_nDamageCall_IgnoreRadius, FIELD_INTEGER ),
	DEFINE_FIELD( m_fDamageCallRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_nAlertCallEveryone, FIELD_INTEGER ),
	DEFINE_FIELD( m_fAlertCallRadius, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_szFearNodeGrpName, FIELD_STRING, "FearNodesGroupName" ),
	DEFINE_KEYFIELD( m_szHealNodeGrpName, FIELD_STRING, "HealNodesGroupName" ),
	DEFINE_KEYFIELD( m_bPlayTeleportAnimOnSpawn, FIELD_BOOLEAN, "bPlayTeleportAnimOnSpawn" ),
	DEFINE_KEYFIELD( m_bDisableSpells, FIELD_BOOLEAN, "bDisableSpells" ),	// no zap or dispel, claws only
	DEFINE_KEYFIELD( m_bCanFindHealingNodes, FIELD_BOOLEAN, "CanUseHealingNodes" ),	// off by default, unlike npc_xort's key; so is the next one
	DEFINE_KEYFIELD( m_bCanFindFearNodes, FIELD_BOOLEAN, "CanUseFearNodes" ),
	DEFINE_FIELD( m_fNoInterruptTimer, FIELD_FLOAT ),
	DEFINE_FIELD( m_DodgeMain_bCanDo, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_DodgeMain_CheckTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_DodgeMain_nLastRight, FIELD_INTEGER ),
	DEFINE_FIELD( m_DodgeMain_nPrevSchedule, FIELD_INTEGER ),
	DEFINE_FIELD( m_DodgeGes_bCanDo, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_DodgeGes_PlayTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_DodgeGes_TimeMovement, FIELD_FLOAT ),
	DEFINE_FIELD( m_DodgeGes_CheckTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_DodgeGes_nLastRight, FIELD_INTEGER ),
	DEFINE_INPUTFUNC( FIELD_VOID, "XortEnableHealing", InputEnableHealing ),
	DEFINE_INPUTFUNC( FIELD_VOID, "XortDisableHealing", InputDisableHealing ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StartScriptedFearSchedule", InputStartScriptedFearSchedule ),
	DEFINE_INPUTFUNC( FIELD_BOOLEAN, "InduceAfraidFromControllers", InputInduceAfraidFromControllers ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "InputAddFearPoints", InputAddFearPoints ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CNPC_XortEB, DT_NPC_XortEB )
	SendPropInt( SENDINFO( m_nXortState ) ),
END_SEND_TABLE()


LINK_ENTITY_TO_CLASS( npc_xortEB, CNPC_XortEB );
LINK_ENTITY_TO_CLASS( npc_alien_slave, CNPC_XortEB );
LINK_ENTITY_TO_CLASS( npc_vortigaunt, CNPC_XortEB );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CNPC_XortEB::CNPC_XortEB()
	: m_nXortState( XORT_STATE_EVIL )
{
	m_flNextPainSoundTime = 0;
	m_nFearLevel = -1;
	m_flDistToEnemy = 0;
	m_flUnknown131c = -999.0f;
	m_flUnknown1320 = -999.0f;
	m_flNextDispelTime = 0;
	m_flUnknown1328 = 0;
	m_flUnknown132c = 0;
	m_flNextZapTime = 0;
	m_nDamageCall_IgnoreRadius = -1;
	m_fDamageCallRadius = -1.0f;
	m_flNextDamageCallTime = 0;
	m_nAlertCallEveryone = -1;
	m_fAlertCallRadius = -1.0f;
	m_flUnknown134c = 0;
	m_flDispelTimeScale = 1.0f;
	m_flDispelDamageScale = 1.0f;
	m_bUnknown135c = false;
	m_flAnimRateScale = 1.0f;
	m_bHealingEnabled = false;
	m_flHealthRegenAccum = 0;
	m_nHealBreakThreshold = 0;
	m_nHealSearchThreshold = -1;
	m_bUnknown136c = false;
	m_bHasFearNodes = false;
	m_nFearPoints = 0;
	m_nUnknown1374 = 0;
	m_bUnknown1340 = false;
	m_bDeathCallDone = false;
	m_pFoundHint = NULL;
	m_szFearNodeGrpName = NULL_STRING;
	m_szHealNodeGrpName = NULL_STRING;
	m_bPlayTeleportAnimOnSpawn = false;
	m_bDisableSpells = false;
	m_DodgeMain_bCanDo = true;
	m_DodgeMain_CheckTime = 0;
	m_DodgeMain_nLastRight = -1;
	m_DodgeMain_nPrevSchedule = 0;
	m_DodgeMain_nMaxSlots = 1;
	m_DodgeGes_bCanDo = false;
	m_DodgeGes_PlayTime = 0;
	m_DodgeGes_TimeMovement = 0;
	m_DodgeGes_CheckTime = 0;
	m_DodgeGes_nLastRight = -1;
	m_DodgeGes_nMaxSlots = 1;
	m_bCanFindHealingNodes = false;
	m_bCanFindFearNodes = false;
	m_fNoInterruptTimer = -1.0f;
}

void CNPC_XortEB::InputDisableHealing( inputdata_t &inputdata )
{
	m_bHealingEnabled = false;
}

Class_T	CNPC_XortEB::Classify( void )
{
	return CLASS_ALIEN_MILITARY;
}

float CNPC_XortEB::MaxYawSpeed( void )
{
	float flSpeed;
	switch ( GetActivity() )
	{
	case ACT_IDLE:
	case ACT_WALK:
		flSpeed = 45;
		break;
	case ACT_RUN:
		flSpeed = 60;
		break;
	default:
		flSpeed = 90;
		break;
	}

	return flSpeed;
}

int CNPC_XortEB::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( flDist > sk_xorteb_claw_range.GetFloat() )
		return COND_TOO_FAR_TO_ATTACK;

	return COND_CAN_MELEE_ATTACK1;
}

Vector CNPC_XortEB::FacingPosition( void )
{
	return WorldSpaceCenter();
}

Vector CNPC_XortEB::GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget )
{
	return VECTOR_CONE_1DEGREES;
}

float CNPC_XortEB::InnateRange1MaxRange( void )
{
	return 512.0f * 512.0f;
}

TraceType_t CNPC_XortEB::CBreakGlassFilter::GetTraceType() const
{
	return TRACE_EVERYTHING;
}

void CNPC_XortEB::Touch( CBaseEntity *pOther )
{
	BaseClass::Touch( pOther );
}

float CNPC_XortEB::SequenceDuration( CStudioHdr *pStudioHdr, int iSequence )
{
	if ( GetActivity() == ACT_VORTIGAUNT_DISPEL )
	{
		return BaseClass::SequenceDuration( pStudioHdr, iSequence ) * m_flAnimRateScale;
	}

	switch ( GetActivity() )
	{
	case ACT_RANGE_ATTACK1:
		if ( sk_xorteb_charge_time.GetFloat() > 0.0f )
			return BaseClass::SequenceDuration( pStudioHdr, iSequence ) * ( sk_xorteb_charge_time.GetFloat() * m_flAnimRateScale );
		break;
	}

	return BaseClass::SequenceDuration( pStudioHdr, iSequence );
}

int CNPC_XortEB::SelectWeightedSequence( Activity activity )
{
	if ( activity == ACT_RUN )
		return m_nRunZapSequence;

	return BaseClass::SelectWeightedSequence( activity );
}

Disposition_t CNPC_XortEB::IRelationType( CBaseEntity *pTarget )
{
	if ( pTarget && pTarget->Classify() == CLASS_SNARK )
		return D_HT;

	return BaseClass::IRelationType( pTarget );
}

void CNPC_XortEB::InputEnableHealing( inputdata_t &inputdata )
{
	m_bHealingEnabled = true;
	SetSchedule( SCHED_XORTEB_STAY_FOR_HEAL );
}

void CNPC_XortEB::InputStartScriptedFearSchedule( inputdata_t &inputdata )
{
	SetSchedule( SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE_SCRIPTED_LOOPED );
}

void CNPC_XortEB::Precache()
{
	m_nLightningSprite = PrecacheModel( "sprites/lgtning.vmt" );
	PrecacheParticleSystem( "vortigaunt_zap" );
	PrecacheModel( "sprites/vortring1.vmt" );

	PrecacheScriptSound( "NPC_Vortigaunt.ZapPowerup" );
	PrecacheScriptSound( "NPC_Vortigaunt.ClawBeam" );
	PrecacheScriptSound( "NPC_Vortigaunt.Swing" );
	PrecacheScriptSound( "NPC_Vortigaunt.StartShootLoop" );
	PrecacheScriptSound( "NPC_Vortigaunt.FootstepLeft" );
	PrecacheScriptSound( "NPC_Vortigaunt.FootstepRight" );
	PrecacheScriptSound( "NPC_Vortigaunt.Explode" );
	PrecacheScriptSound( "NPC_Vortigaunt.Pain" );
	PrecacheScriptSound( "NPC_Vortigaunt.Death" );
	PrecacheScriptSound( "NPC_Vortigaunt.Alert" );
	PrecacheScriptSound( "NPC_Vortigaunt.Idle" );
	PrecacheScriptSound( "NPC_Vortigaunt.Alert_Idle" );
	PrecacheScriptSound( "NPC_Vortigaunt.DispelStart" );
	PrecacheScriptSound( "NPC_Vortigaunt.DispelImpact" );

	PrecacheParticleSystem( "vortigaunt_zap" );
	PrecacheParticleSystem( "vortigaunt_beam" );
	PrecacheParticleSystem( "vortigaunt_beam_charge" );
	PrecacheParticleSystem( "vortigaunt_hand_glow" );
	PrecacheMaterial( "sprites/light_glow02_add" );
	PrecacheParticleSystem( "vortigaunt_evil_eye_test" );
	PrecacheParticleSystem( "telekinesis" );
	PrecacheScriptSound( "sfx.scripted.vort_mindcontrol01" );

	PropBreakablePrecacheAll( MAKE_STRING( "models/vortigaunt_slave.mdl" ) );

	BaseClass::Precache();
}

void CNPC_XortEB::IdleSound( void )
{
	EmitSound( "NPC_Vortigaunt.Idle" );
}

void CNPC_XortEB::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "NPC_Vortigaunt.Death" );
}

void CNPC_XortEB::AlertSound( void )
{
	EmitSound( "NPC_Vortigaunt.Alert" );

	if ( GetEnemy() )
	{
		Vector vecEnemyPos = GetEnemy()->GetAbsOrigin();
	}
}

void CNPC_XortEB::StopLoopingSounds( void )
{
	StopSound( "NPC_Vortigaunt.StartHealLoop" );
	StopSound( "NPC_Vortigaunt.StartShootLoop" );
	StopSound( "NPC_Vortigaunt.SuitCharge" );
	StopSound( "NPC_Vortigaunt.ZapPowerup" );

	BaseClass::StopLoopingSounds();
}

void CNPC_XortEB::PainSound( const CTakeDamageInfo &info )
{
	if ( gpGlobals->curtime > m_flNextPainSoundTime )
	{
		EmitSound( "NPC_Vortigaunt.Pain" );
		m_flNextPainSoundTime = gpGlobals->curtime + RandomFloat( 1.0f, 4.0f );
	}
}

int CNPC_XortEB::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( gpGlobals->curtime < m_flNextZapTime )
		return COND_NONE;

	if ( IsCurSchedule( SCHED_SCENE_GENERIC ) )
		return COND_NONE;

	if ( flDist <= 70 )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > InnateRange1MaxRange() )
		return COND_TOO_FAR_TO_ATTACK;

	if ( flDot < 0.707106781187 )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
}

Vector CNPC_XortEB::BodyTarget( const Vector &posSrc, bool bNoisy )
{
	if ( m_BodyTargetBone != -1 )
	{
		Vector vecPosition;
		QAngle angAngles;
		GetBonePosition( m_BodyTargetBone, vecPosition, angAngles );
		return vecPosition;
	}

	return BaseClass::BodyTarget( posSrc, bNoisy );
}

int CNPC_XortEB::MeleeAttack2Conditions( float flDot, float flDist )
{
	if ( gpGlobals->curtime < m_flNextDispelTime )
		return COND_NONE;

	if ( flDist > sk_xorteb_dispel_range.GetFloat() )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK2;
}

void CNPC_XortEB::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_GET_PATH_TO_ENEMY_LOS:
		{
			Task_t lkpTask = { TASK_GET_PATH_TO_ENEMY_LKP_LOS, pTask->flTaskData };
			RunTask( &lkpTask );
		}
		break;

	case TASK_XORTEB_DODGEMAIN_EXECUTE:
		AutoMovement();
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

bool CNPC_XortEB::ShouldPlayIdleSound( void )
{
	if ( m_spawnflags & SF_NPC_GAG )
		return false;

	if ( gpGlobals->curtime < m_flNextIdleSoundTime )
		return false;

	m_flNextIdleSoundTime = gpGlobals->curtime + RandomFloat( 3.0f, 6.0f );
	return ( random->RandomInt( 0, 2 ) == 0 );
}

void CNPC_XortEB::TraceAttack( const CTakeDamageInfo &inputInfo, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	CTakeDamageInfo info = inputInfo;

	if ( info.GetDamageType() & DMG_BULLET )
	{
		if ( info.GetAmmoType() == GetAmmoDef()->Index( "357" ) )
		{
			info.ScaleDamage( sk_xorteb_357_dmg_scale.GetFloat() );
		}
	}

	BaseClass::TraceAttack( info, vecDir, ptr, NULL );
}

bool CNPC_XortEB::InnateWeaponLOSCondition( const Vector &ownerPos, const Vector &targetPos, bool bSetConditions )
{
	Ray_t ray;
	ray.Init( ownerPos + GetViewOffset(), targetPos );
	CBreakGlassFilter filter( ray, this, false );

	trace_t tr;
	UTIL_TraceHull( ray.m_Start, targetPos, Vector( -2, -2, -2 ), Vector( 2, 2, 2 ), MASK_SHOT, &filter, &tr );

	if ( tr.m_pEnt == GetEnemy() || tr.fraction == 1.0 || IsPlayerHoldingItem( tr.m_pEnt ) )
		return true;

	if ( tr.m_pEnt && tr.m_pEnt->MyCombatCharacterPointer() )
	{
		if ( IRelationType( tr.m_pEnt ) == D_HT )
			return true;

		if ( bSetConditions )
		{
			SetCondition( COND_WEAPON_BLOCKED_BY_FRIEND );
		}
		return false;
	}
	else if ( bSetConditions )
	{
		SetCondition( COND_WEAPON_SIGHT_OCCLUDED );
		SetEnemyOccluder( tr.m_pEnt );
	}

	return false;
}

void CNPC_XortEB::InputAddFearPoints( inputdata_t &inputdata )
{
	AddFearPoints( inputdata.value.Int() );
}

bool CNPC_XortEB::CBreakGlassFilter::ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
{
	CBaseEntity *pEntity = gEntList.GetBaseEntity( pHandleEntity->GetRefEHandle() );
	if ( !pEntity || pEntity == m_hOwner.Get() || ( m_bDamageGlass && pEntity->Classify() == CLASS_ALIEN_MILITARY ) )
		return false;

	if ( pEntity->m_takedamage != DAMAGE_YES || pEntity->IsPlayer() )
		return true;

	if ( ( !pEntity->IsNPC() || pEntity->Classify() != CLASS_BULLSEYE ) && !FClassnameIs( pEntity, "func_breakable_surf" ) )
		return true;

	if ( m_bDamageGlass )
	{
		trace_t tr;
		UTIL_TraceLine( m_pRay->m_Start, m_pRay->m_Start + m_pRay->m_Delta, MASK_SHOT, m_hOwner, COLLISION_GROUP_NONE, &tr );

		if ( tr.DidHit() && tr.m_pEnt == pEntity )
		{
			CTakeDamageInfo info( m_hOwner, m_hOwner, sk_xorteb_dmg_zap.GetInt(), DMG_SHOCK | DMG_BULLET );
			RadiusDamage( info, tr.endpos, info.GetDamage() * 2.5f, CLASS_SNARK, m_hOwner );
		}
	}

	return false;
}

void CNPC_XortEB::InputInduceAfraidFromControllers( inputdata_t &inputdata )
{
#ifdef _MSC_VER
	if ( !m_bCanFindFearNodes )
	{
		m_bHasFearNodes = false;
		return;
	}

#ifdef BMS_WIN32_SERVER
	m_bHasFearNodes = ( FindFearNode( XORT_NODE_SEARCH_RADIUS ) != NULL );
#else
	m_bHasFearNodes = ( FindFearNodeInline( XORT_NODE_SEARCH_RADIUS ) != NULL );
#endif
#else
	if ( m_bCanFindFearNodes )
	{
		m_bHasFearNodes = ( FindFearNodeInline( XORT_NODE_SEARCH_RADIUS ) != NULL );
	}
	else
	{
		m_bHasFearNodes = false;
	}
#endif
}

void CNPC_XortEB::AddFearPoints( int nPoints )
{
	// Leftover test code: only for a slave named "v03"
	if ( !strcmp( GetEntityName().ToCStr(), "v03" ) )
	{
		DevMsg( "Xort(%s) Fear Points Changed by %d (%d)->(%d)", GetEntityName().ToCStr(), nPoints, m_nFearPoints, m_nFearPoints + nPoints );
	}

	m_nFearPoints += nPoints;
}

void CNPC_XortEB::SetUpDodges( void )
{
	if ( g_pGameRules->IsSkillLevel( SKILL_EASY ) )
	{
		m_DodgeMain_nMaxSlots = sk_xorteb_dodge_main_slots_easy.GetInt();
		m_DodgeGes_nMaxSlots = sk_xorteb_dodge_gesture_slots_easy.GetInt();
	}
	else if ( g_pGameRules->IsSkillLevel( SKILL_MEDIUM ) )
	{
		m_DodgeMain_nMaxSlots = sk_xorteb_dodge_main_slots_medium.GetInt();
		m_DodgeGes_nMaxSlots = sk_xorteb_dodge_gesture_slots_medium.GetInt();
	}
	else
	{
		m_DodgeMain_nMaxSlots = sk_xorteb_dodge_main_slots_hard.GetInt();
		m_DodgeGes_nMaxSlots = sk_xorteb_dodge_gesture_slots_hard.GetInt();
	}
}

void CNPC_XortEB::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	SetModel( "models/vortigaunt_slave.mdl" );
	SetMoveType( MOVETYPE_STEP );
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetHullType( HULL_WIDE_HUMAN );
	SetHullSizeNormal();
	m_flFieldOfView = -0.7f;
	SetBloodColor( BLOOD_COLOR_GREEN );
	m_iHealth = sk_xorteb_health.GetFloat();
	SetViewOffset( Vector( 0, 0, 64 ) );
	m_HackedGunPos = Vector( 0, 0, 48 );

	CapabilitiesAdd( bits_CAP_SQUAD | bits_CAP_NO_HIT_SQUADMATES | bits_CAP_FRIENDLY_DMG_IMMUNE );
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK2 );
	CapabilitiesAdd( bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE | bits_CAP_AIM_GUN );

	m_flEyeIntegRate = 0.6f;
	m_takedamage = DAMAGE_YES;
	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );

	NPCInit();

	m_BodyTargetBone = LookupBone( "ValveBiped.spine3" );
	m_nRunZapSequence = LookupSequence( "run_zap" );
	m_nXortStateInitial = m_nXortState;

	if ( m_nDamageCall_IgnoreRadius < 0 )
	{
		m_nDamageCall_IgnoreRadius = ( sk_xorteb_dmg_call_everyone_ignore_radius.GetInt() > 0 );
	}

	if ( m_fDamageCallRadius < 0.0f )
	{
		m_fDamageCallRadius = sk_xorteb_dmg_call_radius.GetFloat();
	}

	if ( m_nAlertCallEveryone < 0 )
	{
		m_nAlertCallEveryone = ( sk_xorteb_alert_call_everyone.GetInt() > 0 );
	}

	if ( m_fAlertCallRadius < 0.0f )
	{
		m_fAlertCallRadius = sk_xorteb_alert_call_radius.GetFloat();
	}

	m_nXortStateInitial = m_nXortState;

	int nBreakMin = sk_xorteb_healing_break_threshold_min.GetFloat() * sk_xorteb_health.GetFloat();
	int nBreakMax = sk_xorteb_healing_break_threshold_max.GetFloat() * sk_xorteb_health.GetFloat();
	m_nHealBreakThreshold = RandomInt( nBreakMin, nBreakMax );

	int nSearchMin = sk_xorteb_healing_search_threshold_min.GetFloat() * sk_xorteb_health.GetFloat();
	int nSearchMax = sk_xorteb_healing_search_threshold_max.GetFloat() * sk_xorteb_health.GetFloat();
	m_nHealSearchThreshold = RandomInt( nSearchMin, nSearchMax );
	m_nFearPoints = ( m_nFearLevel + 3 ) * 100 - 300;	// -100, not below it, so it starts at level 0

	ResetDodges_Gesture();
	ResetDodges_Main();
	SetUpDodges();
}

// Called around every attack. On hard it also forgets the recent dodges, so each attack gives it fresh ones.
void CNPC_XortEB::ResetDodges_Main( void )
{
	m_DodgeMain_nPrevSchedule = 0;
	m_DodgeMain_nLastRight = 0;

	if ( g_pGameRules->IsSkillLevel( SKILL_HARD ) )
	{
		m_DodgeMain_CheckTime = -1.0f;
		m_DodgeMain_Slots.RemoveAll();
	}
}

void CNPC_XortEB::ResetDodges_Gesture( void )
{
	m_DodgeGes_PlayTime = -1.0f;
	m_DodgeGes_TimeMovement = -1.0f;
	m_DodgeGes_nLastRight = 0;

	if ( g_pGameRules->IsSkillLevel( SKILL_HARD ) )
	{
		m_DodgeGes_CheckTime = -1.0f;
		m_DodgeGes_Slots.RemoveAll();
	}
}

// Fear points above 100: takes cover more and dispels when an enemy is near. Above 200 its first choice is always
// to run for cover, or claw if the enemy is right there.
int CNPC_XortEB::SelectCombatScheduleEvil_Afraid( void )
{
	int nSched = SelectFlinchSchedule();
	if ( nSched != SCHED_NONE )
		return nSched;

	if ( HasCondition( COND_NEW_ENEMY ) && gpGlobals->curtime - GetEnemies()->FirstTimeSeen( GetEnemy() ) < 2.0 )
		return SCHED_WAKE_ANGRY;

	if ( IsCurSchedule( SCHED_WAKE_ANGRY ) && HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) )
	{
		m_failSchedule = SCHED_FEAR_FACE;
		return SCHED_XORTEB_RUN_TO_HEAL_NODE;
	}

	if ( HasCondition( COND_ENEMY_DEAD ) )
	{
		SetEnemy( NULL );

		if ( ChooseEnemy() )
		{
			ClearCondition( COND_ENEMY_DEAD );
		}

#ifdef _MSC_VER
		int nExtra = ( m_nFearLevel - 1 > 0 ) ? m_nFearLevel - 1 : 0;
		if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 50 + nExtra * 10 )
#else
		int nHealChance = ( m_nFearLevel > 1 ) ? 50 + ( m_nFearLevel - 1 ) * 10 : 50;
		if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < nHealChance )
#endif
			return SCHED_XORTEB_RUN_TO_HEAL_NODE;

		SetState( NPC_STATE_ALERT );
		return SelectSchedule();
	}

	if ( IRelationType( GetEnemy() ) == D_FR )
	{
		if ( HasCondition( COND_SEE_ENEMY ) || HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) )
		{
			FearSound();

			if ( m_bHasFearNodes )
			{
				m_failSchedule = SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE;
			}

			return SCHED_XORTEB_TAKE_COVER;
		}

		AI_EnemyInfo_t *pMemory = GetEnemies()->Find( GetEnemy() );
		if ( ( pMemory && pMemory->bUnforgettable ) || ( GetEnemyLastTimeSeen() > ( gpGlobals->curtime - 5.0 ) ) )
		{
			if ( FInAimCone( GetEnemy()->EyePosition() ) && m_nFearLevel < 2 )
				return SCHED_COMBAT_STAND;

			return SCHED_FEAR_FACE;
		}
	}

	if ( m_nFearLevel > 1 )
	{
		if ( !HasCondition( COND_SEE_ENEMY ) || ( !IsCurSchedule( SCHED_TAKE_COVER_FROM_ENEMY ) && !IsCurSchedule( SCHED_XORTEB_TAKE_COVER ) ) )
		{
#ifdef _MSC_VER
			if ( !HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			{
				if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && ( RandomInt( 0, 100 ) < 50 || m_nFearLevel > 1 ) )
				{
					if ( m_bHasFearNodes )
					{
						m_failSchedule = SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE;
					}
					else
					{
						m_failSchedule = SCHED_RUN_FROM_ENEMY;
					}

					return SCHED_XORTEB_RUN_TO_HEAL_NODE;
				}

				if ( m_bHasFearNodes && ( RandomInt( 0, 100 ) < 50 || m_nFearLevel > 1 ) )
				{
					m_failSchedule = SCHED_XORTEB_WET_MY_PANTS;
					return SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE;
				}

				return SCHED_TAKE_COVER_FROM_ENEMY;
			}

			return SCHED_MELEE_ATTACK1;
#else
			if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
				return SCHED_MELEE_ATTACK1;

			if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && ( RandomInt( 0, 100 ) < 50 || m_nFearLevel > 1 ) )
			{
				if ( m_bHasFearNodes )
				{
					m_failSchedule = SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE;
				}
				else
				{
					m_failSchedule = SCHED_RUN_FROM_ENEMY;
				}

				return SCHED_XORTEB_RUN_TO_HEAL_NODE;
			}

			if ( !m_bHasFearNodes )
				return SCHED_TAKE_COVER_FROM_ENEMY;

			if ( RandomInt( 0, 100 ) < 50 || m_nFearLevel > 1 )
			{
				m_failSchedule = SCHED_XORTEB_WET_MY_PANTS;
				return SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE;
			}

			return SCHED_TAKE_COVER_FROM_ENEMY;
#endif
		}
	}

	int nDispelChance = ( m_nFearLevel > 1 ) ? 80 : 40;
	if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) && RandomInt( 0, 100 ) < nDispelChance )
		return SCHED_XORTEB_DISPEL_ATTACK_NOFACING;

	if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 60 )
		return SCHED_XORTEB_RUN_TO_HEAL_NODE;

	if ( !HasCondition( COND_SEE_ENEMY ) )
	{
		if ( HasCondition( COND_ENEMY_OCCLUDED ) && HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 60 )
			return SCHED_XORTEB_RUN_TO_HEAL_NODE;

		if ( !HasCondition( COND_ENEMY_OCCLUDED ) )
			return SCHED_COMBAT_FACE;

#ifdef _MSC_VER
		if ( !IsCurSchedule( SCHED_XORTEB_TAKE_COVER ) && !IsCurSchedule( SCHED_TAKE_COVER_FROM_ENEMY ) )
			return SCHED_TAKE_COVER_FROM_ENEMY;

		return SCHED_ESTABLISH_LINE_OF_FIRE;
#else
		if ( IsCurSchedule( SCHED_XORTEB_TAKE_COVER ) )
			return SCHED_ESTABLISH_LINE_OF_FIRE;

		if ( IsCurSchedule( SCHED_TAKE_COVER_FROM_ENEMY ) )
			return SCHED_ESTABLISH_LINE_OF_FIRE;
#endif
	}
	else
	{
		if ( HasCondition( COND_WEAPON_PLAYER_IN_SPREAD ) || HasCondition( COND_WEAPON_BLOCKED_BY_FRIEND ) || HasCondition( COND_WEAPON_SIGHT_OCCLUDED ) )
			return SCHED_ESTABLISH_LINE_OF_FIRE;

		if ( GetShotRegulator()->IsInRestInterval() )
		{
			if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
				return SCHED_COMBAT_FACE;
		}

		if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
		{
			int nSlots = sk_xorteb_zap_attack_slots.GetInt();
			if ( nSlots < 1 )
				return SCHED_RANGE_ATTACK1;

			if ( OccupyStrategySlotRange( SQUAD_SLOT_XORTEB_ZAP_ATTACK_1, MIN( SQUAD_SLOT_XORTEB_ZAP_ATTACK_1 + nSlots - 1, SQUAD_SLOT_XORTEB_ZAP_ATTACK_10 ) ) )
				return SCHED_RANGE_ATTACK1;
		}

		if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) )
			return SCHED_MELEE_ATTACK2;

		if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			return SCHED_MELEE_ATTACK1;

		if ( HasCondition( COND_NOT_FACING_ATTACK ) )
			return SCHED_COMBAT_FACE;

		if ( !HasCondition( COND_CAN_RANGE_ATTACK1 ) && !HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		{
			if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 60 )
				return SCHED_XORTEB_RUN_TO_HEAL_NODE;

			if ( HasCondition( COND_TOO_FAR_TO_ATTACK ) )
				return SCHED_CHASE_ENEMY;
		}

		if ( m_nFearLevel < 2 && !IsCurSchedule( SCHED_CHASE_ENEMY ) && RandomInt( 0, 100 ) < 50 )
			return SCHED_CHASE_ENEMY;
	}

	return SCHED_TAKE_COVER_FROM_ENEMY;
}

int CNPC_XortEB::TestAndSelectSideStepRandomly_Gesture( void )
{
	if ( !sk_xorteb_dodge_gesture_enabled.GetBool() )
		return 0;

	int nDirection = ( RandomInt( 0, 100 ) < 50 ) ? 1 : -1;
	// Meant to alternate sides, but m_DodgeGes_nLastRight holds -1, 0 or 1 here, so the side stays random
	if ( m_DodgeGes_nLastRight == ACT_VORT_DODGE_RIGHT_GESTURE )
	{
		nDirection = -1;
	}
	else if ( m_DodgeGes_nLastRight == ACT_VORT_DODGE_LEFT_GESTURE )
	{
		nDirection = 1;
	}

	float flDist = sk_xorteb_dodge_move_speed.GetFloat() * sk_xorteb_dodge_gesture_time_movement.GetFloat();

	Vector vecRight;
	GetVectors( NULL, &vecRight, NULL );

	Vector vecOrigin = GetAbsOrigin();
	Vector vecEnd = vecOrigin + vecRight * nDirection * flDist;

	int nActivity = -1;
	if ( TestSideStepDodge( vecOrigin, vecEnd ) )
	{
		nActivity = ( nDirection > 0 ) ? ACT_VORT_DODGE_RIGHT_GESTURE : ACT_VORT_DODGE_LEFT_GESTURE;
	}

	vecEnd = vecOrigin - vecRight * nDirection * flDist;
	// The other side is free, yet it still dodges to the side picked first, even into a wall
	if ( TestSideStepDodge( vecOrigin, vecEnd ) )
	{
		nActivity = ( nDirection > 0 ) ? ACT_VORT_DODGE_RIGHT_GESTURE : ACT_VORT_DODGE_LEFT_GESTURE;
	}

	m_DodgeGes_nLastRight = 0;

	if ( nActivity > 0 )
	{
		if ( nActivity == ACT_VORT_DODGE_LEFT_GESTURE )
		{
			m_DodgeGes_nLastRight = -1;
		}
		else if ( nActivity == ACT_VORT_DODGE_RIGHT_GESTURE )
		{
			m_DodgeGes_nLastRight = 1;
		}

		AddGesture( (Activity)nActivity, sk_xorteb_dodge_gesture_time.GetFloat(), true );
		if ( g_pGameRules->IsSkillLevel( SKILL_HARD ) )
			m_DodgeGes_Slots.AddToTail( gpGlobals->curtime + sk_xorteb_dodge_gesture_cd_hard.GetFloat() );
		else
			m_DodgeGes_Slots.AddToTail( gpGlobals->curtime + sk_xorteb_dodge_gesture_cd.GetFloat() );
		m_DodgeGes_PlayTime = gpGlobals->curtime + sk_xorteb_dodge_gesture_time.GetFloat();
		m_DodgeGes_TimeMovement = sk_xorteb_dodge_gesture_time_movement.GetFloat();
		return true;
	}

	return false;
}

int CNPC_XortEB::TestAndSelectSideStepRandomly( void )
{
	int nDirection = ( RandomInt( 0, 100 ) < 50 ) ? 1 : -1;
	// Meant to alternate sides, but GatherConditions() clears this right before the call, so the side stays random
	if ( m_DodgeMain_nLastRight == ACT_VORT_DODGE_RIGHT )
	{
		nDirection = -1;
	}
	else if ( m_DodgeMain_nLastRight == ACT_VORT_DODGE_LEFT )
	{
		nDirection = 1;
	}

	static float staticMyWidth = WorldAlignSize().x * 0.5f;

	Vector vecRight;
	GetVectors( NULL, &vecRight, NULL );

	Vector vecOrigin = GetAbsOrigin();
	Vector vecEnd = vecOrigin + vecRight * nDirection * staticMyWidth;
	if ( TestSideStepDodge( vecOrigin, vecEnd ) )
		return ( nDirection > 0 ) ? ACT_VORT_DODGE_RIGHT : ACT_VORT_DODGE_LEFT;

	vecEnd = vecOrigin - vecRight * nDirection * staticMyWidth;
	if ( TestSideStepDodge( vecOrigin, vecEnd ) )
		return ( nDirection > 0 ) ? ACT_VORT_DODGE_RIGHT : ACT_VORT_DODGE_LEFT;

	return 0;
}

bool CNPC_XortEB::TestSideStepDodge( Vector vecStart, Vector vecEnd )
{
	AIMoveTrace_t moveTrace;
	GetMoveProbe()->MoveLimit( NAV_GROUND, vecStart, vecEnd, MASK_NPCSOLID_BRUSHONLY, GetEnemy(), &moveTrace );
	if ( IsMoveBlocked( moveTrace ) )
		return false;
	return true;
}

// 1 = the enemy sees it and aims within 15 degrees of it, 0 = not aimed at, -1 = not checked (too early, or the
// chance roll failed). nChance is ignored, and nTime loses its fraction because it is an int.
int CNPC_XortEB::UpdateEnemyGunDirectionAvoidance( bool bGesture, int nTime, int nChance )
{
	if ( bGesture )
	{
		if ( nTime < m_DodgeGes_CheckTime )
			return -1;

		float flMin = sk_xorteb_dodge_span_random_minimum_gesture.GetFloat();
		float flMax = sk_xorteb_dodge_span_random_maximum_gesture.GetFloat();
		m_DodgeGes_CheckTime = nTime + RandomFloat( flMin, flMax );

		if ( g_pGameRules->IsSkillLevel( SKILL_HARD ) )
		{
			if ( RandomInt( 0, 100 ) > sk_xorteb_dodge_chance_gesture_hard.GetInt() )
				return -1;
		}
		else
		{
			if ( RandomInt( 0, 100 ) > sk_xorteb_dodge_chance_gesture.GetInt() )
				return -1;
		}
	}
	else
	{
		if ( nTime < m_DodgeMain_CheckTime )
			return -1;

		float flMin = sk_xorteb_dodge_span_random_minimum_main.GetFloat();
		float flMax = sk_xorteb_dodge_span_random_maximum_main.GetFloat();
		m_DodgeMain_CheckTime = nTime + RandomFloat( flMin, flMax );

		if ( RandomInt( 0, 100 ) > sk_xorteb_dodge_chance_main.GetInt() )
			return -1;
	}

	CBaseCombatCharacter *pEnemy = GetEnemyCombatCharacterPointer();
	if ( !pEnemy )
		pEnemy = UTIL_GetLocalPlayer();
	if ( !pEnemy )
		return -1;

	Vector vecToMe = ( EyePosition() - pEnemy->EyePosition() ).Normalized();

	Vector vecForward, vecRight, vecUp;
	AngleVectors( pEnemy->EyeAngles(), &vecForward, &vecRight, &vecUp );

	if ( DotProduct( vecForward, vecToMe ) >= 0.965925826289f && pEnemy->FVisible( this, MASK_BLOCKLOS ) )
		return 1;

	return 0;
}

void CNPC_XortEB::NPCThink( void )
{
	if ( m_bHealingEnabled )
	{
		float flRegen = sk_xorteb_health_regen_rate.GetFloat() * gpGlobals->frametime + m_flHealthRegenAccum;
		int nRegen = (int)flRegen;
		m_flHealthRegenAccum = flRegen - nRegen;
		nRegen += m_iHealth;
		m_iHealth = MIN( nRegen, GetMaxHealth() );
	}

	BaseClass::NPCThink();

	if ( !m_DodgeGes_bCanDo )
		return;

	float flCurTime = gpGlobals->curtime;

	int i = 0;
	for ( ; i < m_DodgeGes_Slots.Count(); i++ )
	{
		if ( m_DodgeGes_Slots[i] > flCurTime )
			break;
	}
	if ( i > 0 )
	{
		m_DodgeGes_Slots.RemoveMultipleFromHead( i );
	}

	if ( flCurTime > m_DodgeGes_PlayTime )
	{
		if ( m_DodgeGes_Slots.Count() < m_DodgeGes_nMaxSlots && flCurTime > m_DodgeGes_CheckTime )
		{
			int nChance = g_pGameRules->IsSkillLevel( SKILL_HARD ) ? sk_xorteb_dodge_chance_gesture_hard.GetInt() : sk_xorteb_dodge_chance_gesture.GetInt();
			if ( UpdateEnemyGunDirectionAvoidance( true, flCurTime, nChance ) > 0 )
			{
				TestAndSelectSideStepRandomly_Gesture();
			}
		}
	}
	else
	{
		float flMoveTime = m_DodgeGes_TimeMovement - gpGlobals->frametime;
		if ( flMoveTime < 0 )
			flMoveTime = m_DodgeGes_TimeMovement;
		if ( flMoveTime > 0 )
		{
			int nDirection = m_DodgeGes_nLastRight;
			m_DodgeGes_TimeMovement -= flMoveTime;

			Vector vecRight;
			GetVectors( NULL, &vecRight, NULL );

			Vector vecOrigin = GetAbsOrigin();
			float flSpeed = sk_xorteb_dodge_move_speed.GetFloat();
			SetAbsVelocity( GetAbsVelocity() + vecRight * nDirection * sk_xorteb_dodge_move_speed.GetFloat() );
			m_DodgeGes_TimeMovement = -1.0f;
		}
	}
}

int CNPC_XortEB::SelectCombatScheduleEvil( void )
{
	int nSched = SelectFlinchSchedule();
	if ( nSched != SCHED_NONE )
		return nSched;

	if ( HasCondition( COND_NEW_ENEMY ) && gpGlobals->curtime - GetEnemies()->FirstTimeSeen( GetEnemy() ) < 2.0 )
		return SCHED_WAKE_ANGRY;

	if ( HasCondition( COND_ENEMY_DEAD ) )
	{
		SetEnemy( NULL );

		if ( ChooseEnemy() )
		{
			ClearCondition( COND_ENEMY_DEAD );
			return SelectSchedule();
		}

		SetState( NPC_STATE_ALERT );

		if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) )
			return SCHED_XORTEB_RUN_TO_HEAL_NODE;

		return SelectSchedule();
	}

	if ( IRelationType( GetEnemy() ) == D_FR && RandomInt( 0, 100 ) < 50 )
	{
		if ( HasCondition( COND_SEE_ENEMY ) || HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) )
		{
			FearSound();
			return SCHED_RUN_FROM_ENEMY;
		}

		AI_EnemyInfo_t *pMemory = GetEnemies()->Find( GetEnemy() );
		if ( ( pMemory && pMemory->bUnforgettable ) || ( GetEnemyLastTimeSeen() > ( gpGlobals->curtime - 5.0 ) ) )
		{
			if ( FInAimCone( GetEnemy()->EyePosition() ) )
				return SCHED_COMBAT_STAND;

			return SCHED_FEAR_FACE;
		}
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) && RandomInt( 0, 100 ) < 50 )
		return SCHED_XORTEB_DISPEL_ATTACK_NOFACING;

	if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 20 )
		return SCHED_XORTEB_RUN_TO_HEAL_NODE;

	if ( !HasCondition( COND_SEE_ENEMY ) )
	{
		if ( !HasCondition( COND_ENEMY_OCCLUDED ) )
			return SCHED_COMBAT_FACE;

		if ( HasCondition( COND_ENEMY_OCCLUDED ) && HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 30 )
			return SCHED_XORTEB_RUN_TO_HEAL_NODE;

		return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	int nSlots = sk_xorteb_zap_attack_slots.GetInt();
	bool bZapSlot = OccupyStrategySlotRange( SQUAD_SLOT_XORTEB_ZAP_ATTACK_1, MIN( SQUAD_SLOT_XORTEB_ZAP_ATTACK_1 + nSlots - 1, SQUAD_SLOT_XORTEB_ZAP_ATTACK_10 ) );
	if ( !bZapSlot && RandomInt( 0, 100 ) < 50 )
		return SCHED_CHASE_ENEMY;

	if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) )
		return SCHED_MELEE_ATTACK2;

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_MELEE_ATTACK1;

	if ( HasCondition( COND_WEAPON_PLAYER_IN_SPREAD ) || HasCondition( COND_WEAPON_BLOCKED_BY_FRIEND ) || HasCondition( COND_WEAPON_SIGHT_OCCLUDED ) )
		return SCHED_ESTABLISH_LINE_OF_FIRE;

	if ( GetShotRegulator()->IsInRestInterval() )
	{
		if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
			return SCHED_COMBAT_FACE;
	}

	if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
	{
		int nMaxSlots = sk_xorteb_zap_attack_slots.GetInt();
		if ( nMaxSlots < 1 || bZapSlot )
			return SCHED_RANGE_ATTACK1;
	}

	if ( HasCondition( COND_NOT_FACING_ATTACK ) )
		return SCHED_COMBAT_FACE;

	if ( !HasCondition( COND_CAN_RANGE_ATTACK1 ) && !HasCondition( COND_CAN_MELEE_ATTACK1 ) )
	{
		if ( HasCondition( COND_TOO_FAR_TO_ATTACK ) )
			return SCHED_CHASE_ENEMY;

		if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 20 )
			return SCHED_XORTEB_RUN_TO_HEAL_NODE;

		return SCHED_CHASE_ENEMY;
	}

	if ( !IsCurSchedule( SCHED_CHASE_ENEMY ) && RandomInt( 0, 100 ) < 60 )
		return SCHED_CHASE_ENEMY;

	return SCHED_TAKE_COVER_FROM_ENEMY;
}

int CNPC_XortEB::SelectCombatScheduleEvil_Brave( void )
{
	int nSched = SelectFlinchSchedule();
	if ( nSched != SCHED_NONE )
		return nSched;

	if ( HasCondition( COND_NEW_ENEMY ) && gpGlobals->curtime - GetEnemies()->FirstTimeSeen( GetEnemy() ) < 2.0 )
		return SCHED_WAKE_ANGRY;

	if ( HasCondition( COND_ENEMY_DEAD ) )
	{
		SetEnemy( NULL );

		if ( ChooseEnemy() )
		{
			ClearCondition( COND_ENEMY_DEAD );
			return SelectSchedule();
		}

		SetState( NPC_STATE_ALERT );

		if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) )
			return SCHED_XORTEB_RUN_TO_HEAL_NODE;

		return SelectSchedule();
	}

	if ( IRelationType( GetEnemy() ) == D_FR && RandomInt( 0, 100 ) < 40 && m_nFearLevel > -2 )
	{
		if ( HasCondition( COND_SEE_ENEMY ) || HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) )
		{
			FearSound();
			return SCHED_RUN_FROM_ENEMY;
		}

		AI_EnemyInfo_t *pMemory = GetEnemies()->Find( GetEnemy() );
		if ( ( pMemory && pMemory->bUnforgettable ) || ( GetEnemyLastTimeSeen() > ( gpGlobals->curtime - 5.0 ) ) )
		{
			if ( FInAimCone( GetEnemy()->EyePosition() ) )
				return SCHED_COMBAT_STAND;

			return SCHED_FEAR_FACE;
		}
	}

	if ( !HasCondition( COND_SEE_ENEMY ) )
	{
		if ( !HasCondition( COND_ENEMY_OCCLUDED ) )
			return SCHED_COMBAT_FACE;

		return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	int nSlots = sk_xorteb_zap_attack_slots.GetInt();
	bool bZapSlot = OccupyStrategySlotRange( SQUAD_SLOT_XORTEB_ZAP_ATTACK_1, MIN( SQUAD_SLOT_XORTEB_ZAP_ATTACK_1 + nSlots - 1, SQUAD_SLOT_XORTEB_ZAP_ATTACK_10 ) );
	if ( !bZapSlot && RandomInt( 0, 100 ) < 90 )
		return SCHED_CHASE_ENEMY;

	if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) && RandomInt( 0, 100 ) < 75 )
		return SCHED_XORTEB_DISPEL_ATTACK_NOFACING;

	if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) )
		return SCHED_MELEE_ATTACK2;

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_MELEE_ATTACK1;

	if ( HasCondition( COND_WEAPON_PLAYER_IN_SPREAD ) || HasCondition( COND_WEAPON_BLOCKED_BY_FRIEND ) || HasCondition( COND_WEAPON_SIGHT_OCCLUDED ) )
		return SCHED_ESTABLISH_LINE_OF_FIRE;

	if ( GetShotRegulator()->IsInRestInterval() )
	{
		if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
			return SCHED_COMBAT_FACE;
	}

	if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
	{
		int nMaxSlots = sk_xorteb_zap_attack_slots.GetInt();
		if ( nMaxSlots < 1 || bZapSlot )
			return SCHED_RANGE_ATTACK1;
	}

	if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 10 )
		return SCHED_XORTEB_RUN_TO_HEAL_NODE;

	if ( HasCondition( COND_NOT_FACING_ATTACK ) )
		return SCHED_COMBAT_FACE;

	if ( !HasCondition( COND_CAN_RANGE_ATTACK1 ) && !HasCondition( COND_CAN_MELEE_ATTACK1 ) )
	{
		if ( HasCondition( COND_TOO_FAR_TO_ATTACK ) )
			return SCHED_CHASE_ENEMY;

		return SCHED_CHASE_ENEMY;
	}

	int nChance = (int)( clamp( (float)m_nFearLevel * -1.0f, 0.0f, 4.0f ) * 10.0f + 60.0f );
	if ( !IsCurSchedule( SCHED_CHASE_ENEMY ) && RandomInt( 0, 100 ) < nChance )
		return SCHED_CHASE_ENEMY;

	return SCHED_TAKE_COVER_FROM_ENEMY;
}

int CNPC_XortEB::SelectCombatSchedule( void )
{
	if ( HasCondition( COND_XORTEB_CAN_DODGEMAIN ) )
	{
		if ( !IsCurSchedule( SCHED_XORTEB_DOGE_MAIN ) )
		{
			m_DodgeMain_nPrevSchedule = GetCurSchedule() ? GetCurSchedule()->GetId() : 0;
		}
		else
		{
			m_DodgeMain_nPrevSchedule = 0;
		}

		ClearCondition( COND_XORTEB_CAN_DODGEMAIN );
		if ( g_pGameRules->IsSkillLevel( SKILL_HARD ) )
			m_DodgeMain_Slots.AddToTail( gpGlobals->curtime + sk_xorteb_dodge_cd_hard.GetFloat() );
		else
			m_DodgeMain_Slots.AddToTail( gpGlobals->curtime + sk_xorteb_dodge_cd.GetFloat() );
		return SCHED_XORTEB_DOGE_MAIN;
	}

	if ( HasCondition( COND_XORTEB_FORCE_DISPEL ) )
	{
		ClearCondition( COND_XORTEB_FORCE_DISPEL );
		return SCHED_MELEE_ATTACK2;
	}

#ifdef _MSC_VER
	if ( m_nFearLevel < 0 )
		return SelectCombatScheduleEvil_Brave();

	if ( m_nFearLevel > 0 )
		return SelectCombatScheduleEvil_Afraid();

	return SelectCombatScheduleEvil();
#else
	if ( m_nFearLevel >= 0 )
	{
		if ( m_nFearLevel > 0 )
			return SelectCombatScheduleEvil_Afraid();

		return SelectCombatScheduleEvil();
	}

	return SelectCombatScheduleEvil_Brave();
#endif
}

// A random AI hint of type 1202, in the group from key "FearNodesGroupName" if that is set
CAI_Hint *CNPC_XortEB::FindFearNode( float flRadius )
{
	CHintCriteria hintCriteria;
	hintCriteria.SetHintType( HINT_XORT_FEAR_NODE );
	hintCriteria.SetFlag( 0 );
	hintCriteria.AddIncludePosition( GetAbsOrigin(), flRadius );

	if ( strlen( STRING( m_szFearNodeGrpName ) ) > 1 )
	{
		hintCriteria.SetGroup( m_szFearNodeGrpName );
	}

	return CAI_HintManager::FindHintRandom( this, GetAbsOrigin(), hintCriteria );
}

#ifndef BMS_WIN32_SERVER
#ifndef _MSC_VER
FORCEINLINE
#endif
CAI_Hint *CNPC_XortEB::FindFearNodeInline( float flRadius )
{
	CHintCriteria hintCriteria;
	hintCriteria.SetHintType( HINT_XORT_FEAR_NODE );
	hintCriteria.SetFlag( 0 );
	hintCriteria.AddIncludePosition( GetAbsOrigin(), flRadius );

	if ( strlen( STRING( m_szFearNodeGrpName ) ) > 1 )
	{
		hintCriteria.SetGroup( m_szFearNodeGrpName );
	}

	return CAI_HintManager::FindHintRandom( this, GetAbsOrigin(), hintCriteria );
}
#endif

// The shot itself, from animation event AE_VORTIGAUNT_ZAP_SHOOT
void CNPC_XortEB::ZapBeam( void )
{
	m_bUnknown135c = false;
	m_flNextZapTime = gpGlobals->curtime + sk_xorteb_zap_cooldown.GetFloat() * m_flDispelTimeScale;

	Vector vecForward;
	GetVectors( &vecForward, NULL, NULL );

	Vector vecSrc = GetAbsOrigin() + GetViewOffset();
	Vector vecAim;
	vecAim = m_vShotDirection;

	if ( GetEnemy() )
	{
		if ( FVisible( GetEnemy(), MASK_BLOCKLOS, NULL ) )
		{
#ifdef _MSC_VER
			float flCone = sk_xorteb_zap_cone_2ndTest.GetFloat();
			Vector vecShootDir = GetShootEnemyDir( vecSrc, GetEnemy()->IsPlayer() );
			Vector2D vecShootDir2D = vecShootDir.AsVector2D();
			Vector2DNormalize( vecShootDir2D );
			if ( DotProduct2D( vecShootDir2D, BodyDirection2D().AsVector2D() ) >= flCone &&
				 DotProduct2D( vecShootDir2D, vecAim.AsVector2D() ) >= flCone )
			{
				vecAim = vecShootDir;
			}
#else
			RefineZapAim( vecSrc, vecAim );
#endif
		}
	}

	Vector vecEnd;
	VectorMA( vecSrc, InnateRange1MaxRange(), vecAim, vecEnd );

	Ray_t ray;
	ray.Init( vecSrc, vecEnd );
	CBreakGlassFilter filter( ray, this, true );

	trace_t tr;
	UTIL_TraceHull( vecSrc, vecEnd, -Vector( 4, 4, 4 ), Vector( 4, 4, 4 ), MASK_SHOT, &filter, &tr );

	EntityMessageBegin( this, true );
		WRITE_BYTE( 1 );
		WRITE_LONG( entindex() );
		WRITE_VEC3COORD( tr.endpos );
	MessageEnd();

	CBaseEntity *pEntity = tr.m_pEnt;
	if ( pEntity && m_takedamage )
	{
		float flDamage = sk_xorteb_dmg_zap.GetFloat();
		if ( pEntity == UTIL_GetLocalPlayer() )
		{
			AddFearPoints( sk_xorteb_fp_damage_enemy_with_zap.GetFloat() );
		}
		else if ( FClassnameIs( pEntity, "npc_lav" ) )
		{
			flDamage = sk_xorteb_dmg_zap_lav.GetFloat();
		}
		else if ( FClassnameIs( pEntity, "npc_abrams" ) )
		{
			flDamage = sk_xorteb_dmg_zap_abrams.GetFloat();
		}

		// flDamage from above is not used, so the LAV and Abrams take sk_xorteb_dmg_zap like everyone else
		CTakeDamageInfo dmgInfo( this, this, sk_xorteb_dmg_zap.GetFloat() * m_flDispelDamageScale, DMG_SHOCK );
		dmgInfo.SetDamagePosition( tr.endpos );
		dmgInfo.SetDamageForce( vecAim * ( 10 * 100 * 12 ) );

		if ( !BreakOrDropPlayerHeldItem( this, pEntity, &dmgInfo, 0 ) )
		{
			if ( pEntity->IsPlayer() )
			{
				color32 green = { 0, 128, 0, 64 };
				UTIL_ScreenFade( pEntity, green, 0.35f, 0.1f, FFADE_IN );

				pEntity->ViewPunch( QAngle( vecAim.y, vecAim.z, vecAim.x ) * RandomInt( 5, 10 ) );
			}
			else if ( !pEntity->IsWorld() )
			{
				DispatchParticleEffect( "vortigaunt_zap", PATTACH_ABSORIGIN_FOLLOW, pEntity );
			}

			ClearMultiDamage();
			pEntity->DispatchTraceAttack( dmgInfo, vecAim, &tr );
			ApplyMultiDamage();
		}
	}

	EmitSound( "NPC_Vortigaunt.ClawBeam" );

	CSprite *pBlastSprite = CSprite::SpriteCreate( "sprites/vortring1.vmt", tr.endpos, true );
	if ( pBlastSprite != NULL )
	{
		pBlastSprite->SetTransparency( kRenderTransAddFrameBlend, 255, 255, 255, 255, kRenderFxNone );
		pBlastSprite->SetBrightness( 255 );
		pBlastSprite->SetScale( random->RandomFloat( 1.0f, 1.5f ) );
		pBlastSprite->AnimateAndDie( 45.0f );
		pBlastSprite->EmitSound( "NPC_Vortigaunt.Explode" );
	}

	CPVSFilter filter2( tr.endpos );
	te->GaussExplosion( filter2, 0.0f, tr.endpos, tr.plane.normal, 0 );

	m_flNextAttack = gpGlobals->curtime + random->RandomFloat( 2.0f, 3.0f );
}

inline void CNPC_XortEB::RefineZapAim( const Vector &vecSrc, Vector &vecAim )
{
	float flCone = sk_xorteb_zap_cone_2ndTest.GetFloat();
	Vector vecShootDir = GetShootEnemyDir( vecSrc, GetEnemy()->IsPlayer() );
	Vector2D vecShootDir2D = vecShootDir.AsVector2D();
	Vector2DNormalize( vecShootDir2D );
	if ( DotProduct2D( vecShootDir2D, BodyDirection2D().AsVector2D() ) >= flCone &&
		 DotProduct2D( vecShootDir2D, vecAim.AsVector2D() ) >= flCone )
	{
		vecAim = vecShootDir;
	}
}

// Hits everyone it hates within 1.5 * sk_xorteb_dispel_range (288 units). A wall saves the player from the damage but
// not from the throw; NPCs get both through walls. Machines take damage but aren't thrown.
void CNPC_XortEB::DispelAttack( void )
{
	EntityMessageBegin( this, true );
		WRITE_BYTE( 2 );
		WRITE_LONG( entindex() );
	MessageEnd();

	m_flNextDispelTime = gpGlobals->curtime + sk_xorteb_dispel_time.GetFloat() * m_flDispelTimeScale;

	UTIL_ScreenShake( GetAbsOrigin(), 20.0f, 150.0, 1.0, 1250.0f, SHAKE_START );

	CBroadcastRecipientFilter filter2;
	te->BeamRingPoint( filter2, 0, GetAbsOrigin(),	//origin
		64,			//start radius
		800,		//end radius
		m_nLightningSprite, //texture
		0,			//halo index
		0,			//start frame
		2,			//framerate
		0.1f,		//life
		128,			//width
		0,			//spread
		0,			//amplitude
		255,	//r
		255,	//g
		225,	//b
		32,		//a
		0,		//speed
		FBEAM_FADEOUT
		);

	//Shockring
	te->BeamRingPoint( filter2, 0, GetAbsOrigin() + Vector( 0, 0, 16 ),	//origin
		64,			//start radius
		800,		//end radius
		m_nLightningSprite, //texture
		0,			//halo index
		0,			//start frame
		2,			//framerate
		0.2f,		//life
		64,			//width
		0,			//spread
		0,			//amplitude
		255,	//r
		255,	//g
		225,	//b
		200,		//a
		0,		//speed
		FBEAM_FADEOUT
		);

	// Ground effects
	CEffectData	data;
	data.m_vOrigin = GetAbsOrigin();

	DispatchEffect( "VortDispel", data );

	CTakeDamageInfo info;
	info.SetAttacker( this );
	info.SetInflictor( this );
	info.SetDamageType( DMG_SONIC );

	CBaseEntity *pEntity;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_xorteb_dispel_range.GetFloat() * 1.5f, FL_CLIENT | FL_FAKECLIENT | FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		CBaseCombatCharacter *pBCC = NULL;
		if ( pEntity->IsPlayer() || pEntity->IsNPC() )
		{
			pBCC = dynamic_cast< CBaseCombatCharacter * >( pEntity );
			if ( IRelationType( pBCC ) != D_HT )
				continue;
		}

		Vector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();
		float flDist = VectorNormalize( vecDir );
		bool bMachine = ( pEntity->Classify() == CLASS_MACHINE );

		if ( pEntity->IsPlayer() )
		{
			AddFearPoints( sk_xorteb_fp_damage_enemy.GetFloat() );

			trace_t tr;
			UTIL_TraceLine( GetAbsOrigin(), pEntity->GetAbsOrigin(), CONTENTS_SOLID | CONTENTS_MOVEABLE, this, COLLISION_GROUP_NONE, &tr );
#ifdef _MSC_VER
			if ( !tr.DidHit() )
			{
				info.SetDamage( sk_xorteb_dispel_damage.GetFloat() * m_flDispelDamageScale );
				CalculateExplosiveDamageForce( &info, vecDir, GetAbsOrigin(), 2.5f );
			}
			else
			{
				info.SetDamage( 0 );
			}
#else
			if ( tr.DidHit() )
			{
				info.SetDamage( 0 );
			}
			else
			{
				info.SetDamage( sk_xorteb_dispel_damage.GetFloat() * m_flDispelDamageScale );
				CalculateExplosiveDamageForce( &info, vecDir, GetAbsOrigin(), 2.5f );
			}
#endif
		}
		else
		{
			info.SetDamage( sk_xorteb_dispel_damage_npc.GetFloat() * m_flDispelDamageScale );
			if ( !bMachine )
			{
				CalculateExplosiveDamageForce( &info, vecDir, GetAbsOrigin(), 2.5f );
			}
		}

		if ( pBCC && !bMachine )
		{
			Vector vecForward;
			AngleVectors( GetAbsAngles(), &vecForward );

			float flFalloff = 1.0f - flDist / ( sk_xorteb_dispel_range.GetFloat() * 2 );
			float flForce = sk_xorteb_dispel_force.GetFloat() * flFalloff;
			flForce *= fabs( DotProduct( vecForward, vecDir ) );

			pBCC->RemoveFlag( FL_ONGROUND );
			pBCC->SetGroundEntity( NULL );

			if ( flForce > 0 && flFalloff > 0 )
			{
				if ( pBCC->IsPlayer() )
				{
					if ( sk_xorteb_dispel_punch_angle.GetFloat() > 0 )
					{
						QAngle angles;
						VectorAngles( -vecDir, angles );

						float flPunch = sk_xorteb_dispel_punch_angle.GetFloat() * flFalloff;
#ifdef _MSC_VER
						pBCC->ViewPunch( QAngle( -flPunch, 0, clamp( TransformAnglesToLocalSpace( angles, pEntity->EntityToWorldTransform() ).y, -flPunch, flPunch ) ) );
#else
						QAngle angPunch = TransformAnglesToLocalSpace( angles, pEntity->EntityToWorldTransform() );
						angPunch.z = clamp( angPunch.y, -flPunch, flPunch );
						angPunch.x = -flPunch;
						angPunch.y = 0;
						pBCC->ViewPunch( angPunch );
#endif
					}
				}

				vecDir.x *= flForce;
				vecDir.y *= flForce;
				vecDir.z = flFalloff * sk_xorteb_dispel_forcez.GetFloat();
				pBCC->ApplyAbsVelocityImpulse( vecDir );
			}
		}

		pEntity->TakeDamage( info );
	}
}

CNPC_XortEB::CBreakGlassFilter::CBreakGlassFilter( Ray_t &ray, CBaseEntity *pOwner, bool bDamageGlass )
{
	m_bDamageGlass = bDamageGlass;
	m_pRay = &ray;
	m_hOwner = pOwner;
}

CAI_Hint *CNPC_XortEB::FindHealNode( float flRadius )
{
	CHintCriteria hintCriteria;
	hintCriteria.SetHintType( HINT_XORT_HEAL_NODE );
	hintCriteria.SetFlag( 0 );
	hintCriteria.AddIncludePosition( GetAbsOrigin(), flRadius );

	if ( strlen( STRING( m_szHealNodeGrpName ) ) > 1 )
	{
		hintCriteria.SetGroup( m_szHealNodeGrpName );
	}

	CUtlVector< CAI_Hint * > hintList;
	float flNearestDistSqr = FLT_MAX;
	float flBestDistSqr = FLT_MAX;
	CAI_Hint *pNearestHint = NULL;
	CAI_Hint *pBestHint = NULL;

	if ( CAI_HintManager::FindAllHints( this, GetAbsOrigin(), hintCriteria, &hintList ) > 0 )
	{
		for ( CAI_Hint *pHint : hintList )
		{
			if ( IsUnreachable( pHint ) )
				continue;

			float flDistSqr = ( pHint->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr();
			if ( flDistSqr < flNearestDistSqr )
			{
				flNearestDistSqr = flDistSqr;
				pNearestHint = pHint;
			}

			if ( !pHint->IsLocked() && flDistSqr < flBestDistSqr )
			{
				flBestDistSqr = flDistSqr;
				pBestHint = pHint;
			}
		}
	}

	if ( pBestHint )
		return pBestHint;
	if ( pNearestHint )
		return pNearestHint;

	return NULL;
}

void CNPC_XortEB::Activate( void )
{
	BaseClass::Activate();

	if ( !m_bCanFindFearNodes )
	{
		m_bHasFearNodes = false;
	}
	else
	{
		m_bHasFearNodes = ( FindFearNode( XORT_NODE_SEARCH_RADIUS ) != NULL );
	}

	if ( m_bCanFindHealingNodes )
	{
		m_bCanFindHealingNodes = ( FindHealNode( XORT_NODE_SEARCH_RADIUS ) != NULL );
	}
}

void CNPC_XortEB::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
#ifdef _MSC_VER
	case TASK_XORTEB_DISABLE_RUNAWAY_INTERRUPTS:
		m_fNoInterruptTimer = gpGlobals->curtime + sk_xorteb_interrupt_disable_time.GetFloat();
		TaskComplete();
		break;

	case TASK_XORTEB_ENABLE_RUNAWAY_INTERRUPTS:
		m_fNoInterruptTimer = -1.0f;
		TaskComplete();
		break;

	case TASK_XORTEB_DODGE_GESTURE_CHECK_ENABLE:
		ResetDodges_Gesture();
		m_DodgeGes_bCanDo = true;
		TaskComplete();
		break;

	case TASK_XORTEB_DODGE_GESTURE_CHECK_DISABLE:
		ResetDodges_Gesture();
		m_DodgeGes_bCanDo = false;
		TaskComplete();
		break;

	case TASK_XORTEB_DODGEMAIN_EXECUTE:
		SetIdealActivity( (Activity)m_DodgeMain_nLastRight );
		ResetActivity();
		break;

	case TASK_XORTEB_DISABLE_DODGE_MAIN:
		ResetDodges_Main();
		m_DodgeMain_bCanDo = false;
		TaskComplete();
		break;

	case TASK_XORTEB_ENABLE_DODGE_MAIN:
		ResetDodges_Main();
		m_DodgeMain_bCanDo = true;
		TaskComplete();
		break;

	case TASK_XORTEB_DODGE_MAIN_RESTORE_PREV_SCHEDULE:
		TaskComplete();
		break;

	case TASK_XORTEB_FIND_FEAR_NODE:
		{
			m_pFoundHint = FindFearNode( sk_xorteb_fear_node_search_rad.GetFloat() );
			if ( m_pFoundHint )
			{
				AI_NavGoal_t goal( GOALTYPE_LOCATION, m_pFoundHint->GetAbsOrigin(), ACT_RUN );
				if ( !GetNavigator()->SetGoal( goal ) )
				{
					TaskFail( FAIL_NO_ROUTE );
					return;
				}
				TaskComplete();
				return;
			}
			else
			{
				TaskFail( FAIL_NO_HINT_NODE );
				return;
			}
		}

	case TASK_XORTEB_FIND_HEAL_NODE:
		{
			m_pFoundHint = FindHealNode( sk_xorteb_fear_node_search_rad.GetFloat() );
			if ( m_pFoundHint )
			{
				AI_NavGoal_t goal( GOALTYPE_LOCATION, m_pFoundHint->GetAbsOrigin(), ACT_RUN );
				if ( !GetNavigator()->SetGoal( goal ) )
				{
					TaskFail( FAIL_NO_ROUTE );
					return;
				}
				TaskComplete();
				return;
			}
			else
			{
				TaskFail( FAIL_NO_HINT_NODE );
				return;
			}
		}

	case TASK_ANNOUNCE_ATTACK:
		{
			Vector vecForward, vecRight, vecUp;
			GetVectors( &vecForward, &vecRight, &vecUp );

			Vector vecSrc;
			VectorAdd( GetAbsOrigin(), GetViewOffset(), vecSrc );
			float flCone = sk_xorteb_zap_cone.GetFloat();

			if ( GetEnemy() )
			{
				if ( FVisible( GetEnemy(), MASK_BLOCKLOS ) )
				{
					m_vShotDirection = GetShootEnemyDir( vecSrc, GetEnemy()->IsPlayer() );
				}
				else
				{
					m_vShotDirection = GetActualShootTrajectory( vecSrc );
				}

				if ( !GetEnemy()->IsPlayer() )
				{
					flCone = sk_xorteb_zap_cone_non_player.GetFloat();
				}
			}
			else
			{
				m_vShotDirection = GetActualShootTrajectory( vecSrc );
			}

			Vector2D vecShot2D = m_vShotDirection.AsVector2D();
			vecShot2D.NormalizeInPlace();

			if ( DotProduct2D( vecShot2D, BodyDirection2D().AsVector2D() ) < flCone )
			{
				m_vShotDirection = vecForward;
			}

			TaskComplete();
		}
		break;
#else
	case TASK_ANNOUNCE_ATTACK:
		{
			Vector vecForward, vecRight, vecUp;
			GetVectors( &vecForward, &vecRight, &vecUp );

			Vector vecSrc = GetAbsOrigin() + GetViewOffset();
			float flCone = sk_xorteb_zap_cone.GetFloat();

			if ( GetEnemy() )
			{
				if ( FVisible( GetEnemy(), MASK_BLOCKLOS ) )
				{
					m_vShotDirection = GetShootEnemyDir( vecSrc, GetEnemy()->IsPlayer() );
				}
				else
				{
					m_vShotDirection = GetActualShootTrajectory( vecSrc );
				}

				if ( !GetEnemy()->IsPlayer() )
				{
					flCone = sk_xorteb_zap_cone_non_player.GetFloat();
				}
			}
			else
			{
				m_vShotDirection = GetActualShootTrajectory( vecSrc );
			}

			Vector2D vecShot2D = m_vShotDirection.AsVector2D();
			Vector2DNormalize( vecShot2D );

			if ( DotProduct2D( vecShot2D, BodyDirection2D().AsVector2D() ) < flCone )
			{
				m_vShotDirection = vecForward;
			}

			TaskComplete();
		}
		break;

	case TASK_XORTEB_FIND_FEAR_NODE:
		{
			m_pFoundHint = FindFearNode( sk_xorteb_fear_node_search_rad.GetFloat() );
			if ( m_pFoundHint )
			{
				AI_NavGoal_t goal( GOALTYPE_LOCATION, m_pFoundHint->GetAbsOrigin(), ACT_RUN );
				if ( GetNavigator()->SetGoal( goal ) )
				{
					TaskComplete();
				}
				else
				{
					TaskFail( FAIL_NO_ROUTE );
				}
			}
			else
			{
				TaskFail( FAIL_NO_HINT_NODE );
			}
		}
		break;

	case TASK_XORTEB_FIND_HEAL_NODE:
		{
			m_pFoundHint = FindHealNode( sk_xorteb_fear_node_search_rad.GetFloat() );
			if ( m_pFoundHint )
			{
				AI_NavGoal_t goal( GOALTYPE_LOCATION, m_pFoundHint->GetAbsOrigin(), ACT_RUN );
				if ( GetNavigator()->SetGoal( goal ) )
				{
					TaskComplete();
				}
				else
				{
					TaskFail( FAIL_NO_ROUTE );
				}
			}
			else
			{
				TaskFail( FAIL_NO_HINT_NODE );
			}
		}
		break;

	case TASK_XORTEB_DODGE_GESTURE_CHECK_ENABLE:
		ResetDodges_Gesture();
		m_DodgeGes_bCanDo = true;
		TaskComplete();
		break;

	case TASK_XORTEB_DODGE_GESTURE_CHECK_DISABLE:
		ResetDodges_Gesture();
		m_DodgeGes_bCanDo = false;
		TaskComplete();
		break;

	case TASK_XORTEB_DODGEMAIN_EXECUTE:
		SetIdealActivity( (Activity)m_DodgeMain_nLastRight );
		ResetActivity();
		break;

	case TASK_XORTEB_DISABLE_RUNAWAY_INTERRUPTS:
		m_fNoInterruptTimer = gpGlobals->curtime + sk_xorteb_interrupt_disable_time.GetFloat();
		TaskComplete();
		return;

	case TASK_XORTEB_ENABLE_DODGE_MAIN:
		ResetDodges_Main();
		m_DodgeMain_bCanDo = true;
		TaskComplete();
		break;

	case TASK_XORTEB_DODGE_MAIN_RESTORE_PREV_SCHEDULE:
		TaskComplete();
		break;

	case TASK_XORTEB_DISABLE_DODGE_MAIN:
		ResetDodges_Main();
		m_DodgeMain_bCanDo = false;
		TaskComplete();
		break;

	case TASK_XORTEB_ENABLE_RUNAWAY_INTERRUPTS:
		m_fNoInterruptTimer = -1.0f;
		TaskComplete();
		break;
#endif

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

// Tells other npc_xortEB about an attacker. They become afraid only if it is the player. flRadius is ignored: it
// always uses the damage call radius.
void CNPC_XortEB::IamInDangerCall( CBaseEntity *pAttacker, bool bDamage, bool bEveryone, float flRadius )
{
	Remember( bits_MEMORY_PROVOKED );

	int nRadiusCalled = 0;
	int nSquadCalled = 0;

	if ( pAttacker )
	{
		Vector vecAttackerPos = pAttacker->GetAbsOrigin();

		if ( bEveryone )
		{
			CBaseEntity *pEntity;
			for ( CEntitySphereQuery sphere( GetAbsOrigin(), m_fDamageCallRadius, FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
			{
				CNPC_XortEB *pXort = dynamic_cast< CNPC_XortEB * >( pEntity );
				if ( !pXort || pXort == this )
					continue;

				pXort->Remember( bits_MEMORY_PROVOKED );
				pXort->UpdateEnemyMemory( pAttacker, vecAttackerPos );

				if ( pAttacker->IsPlayer() )
				{
					if ( pXort->m_pSquad )
					{
						pXort->AddFearPoints( sk_xorteb_fp_squad_mem_death_in_vision.GetInt() );
					}
					else
					{
						pXort->AddFearPoints( sk_xorteb_fp_friendly_death_vision.GetInt() );
					}
				}

				nRadiusCalled++;
			}
		}

		if ( bDamage && m_pSquad )
		{
			AISquadIter_t iter;
			for ( CAI_BaseNPC *pMember = m_pSquad->GetFirstMember( &iter ); pMember; pMember = m_pSquad->GetNextMember( &iter ) )
			{
				pMember->Remember( bits_MEMORY_PROVOKED );
				pMember->UpdateEnemyMemory( pAttacker, vecAttackerPos );

				CNPC_XortEB *pXort = dynamic_cast< CNPC_XortEB * >( pMember );
				if ( pXort && pAttacker->IsPlayer() && pXort != this )
				{
					pXort->AddFearPoints( sk_xorteb_fp_squad_mem_death.GetInt() );
					nSquadCalled++;
				}
			}

			m_bUnknown136c = true;
		}
	}

	char szText[256];
	V_sprintf_safe( szText, "SquadMemberCalled - %d  InRadiusCalled - %d", nRadiusCalled, nSquadCalled );
}

void CNPC_XortEB::CallForHelp( CBaseEntity *pAttacker, bool bDamage, bool bEveryone, float flRadius )
{
	IamInDangerCall( pAttacker, bDamage, bEveryone, flRadius );
}

// Only runs if it is hit again after the killing blow, so dying doesn't call for help by itself
int CNPC_XortEB::OnTakeDamage_Dying( const CTakeDamageInfo &info )
{
	if ( !m_bDeathCallDone )
	{
		IamInDangerCall( info.GetAttacker(), true, m_nDamageCall_IgnoreRadius > 0, m_fDamageCallRadius );
		m_bDeathCallDone = true;
	}

	return BaseClass::OnTakeDamage_Dying( info );
}

int CNPC_XortEB::OnTakeDamage_Dead( const CTakeDamageInfo &info )
{
	if ( !m_bDeathCallDone )
	{
		IamInDangerCall( info.GetAttacker(), true, m_nDamageCall_IgnoreRadius > 0, m_fDamageCallRadius );
		m_bDeathCallDone = true;
	}

	return BaseClass::OnTakeDamage_Dead( info );
}

void CNPC_XortEB::AliveDeadXortsInRadius( int &nAlive, int &nDead )
{
	nAlive = 0;
	nDead = 0;

	CBaseEntity *pEntity;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_xorteb_fear_deadalive_detect_rad.GetFloat(), FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		CNPC_XortEB *pXort = dynamic_cast< CNPC_XortEB * >( pEntity );
		if ( pXort == this )
			continue;

		if ( !pXort )
			continue;

		if ( !pXort->IsAlive() )
		{
			nDead++;
		}
		else
		{
			nAlive++;
		}
	}

	char szText[256];
	V_sprintf_safe( szText, "Num Alive %d - Dead %d in Radius", nAlive, nDead );
}

bool CNPC_XortEB::CreateBehaviors( void )
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_FollowBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

void CNPC_XortEB::OnRestore( void )
{
	BaseClass::OnRestore();
	SetUpDodges();
}

int CNPC_XortEB::OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo )
{
	if ( ( inputInfo.GetDamageType() & DMG_SLASH ) && inputInfo.GetAttacker() && IRelationType( inputInfo.GetAttacker() ) == D_NU )
		return 0;

	CTakeDamageInfo info = inputInfo;

	if ( inputInfo.GetDamageType() & DMG_BULLET )
	{
		if ( inputInfo.GetAmmoType() != GetAmmoDef()->Index( "357" ) )
		{
			if ( inputInfo.GetDamageType() & DMG_BUCKSHOT )
				info.ScaleDamage( sk_xorteb_buckshot_dmg_scale.GetFloat() );
			else
				info.ScaleDamage( sk_xorteb_bullet_dmg_scale.GetFloat() );
		}
		else
		{
			info.ScaleDamage( sk_xorteb_357_dmg_scale.GetFloat() );
		}
	}

	int ret = BaseClass::OnTakeDamage_Alive( info );

	if ( inputInfo.GetAttacker()->IsPlayer() )
	{
		AddFearPoints( sk_xorteb_fp_damage_from_player.GetInt() );

		if ( gpGlobals->curtime > m_flNextDamageCallTime )
		{
			m_flNextDamageCallTime = gpGlobals->curtime + sk_xorteb_dmg_call_cooldown.GetFloat();
			IamInDangerCall( info.GetAttacker(), true, m_nDamageCall_IgnoreRadius > 0, m_fDamageCallRadius );
		}
	}

	return ret;
}

void CNPC_XortEB::Event_Killed( const CTakeDamageInfo &info )
{
	EntityMessageBegin( this, true );
		WRITE_BYTE( 3 );
		WRITE_LONG( entindex() );
	MessageEnd();

	BaseClass::Event_Killed( info );
}

void CNPC_XortEB::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( nEvent == AE_VORTIGAUNT_CLAW_LEFT || nEvent == AE_VORTIGAUNT_CLAW_RIGHT )
	{
		// This trace already does the damage and TakeDamage() below does it again, so a claw hit costs 40, not 20
		CBaseEntity *pHurt = CheckTraceHullAttack( sk_xorteb_claw_range.GetFloat(), Vector( -20, -20, -20 ), Vector( 20, 20, 20 ), sk_xorteb_dmg_claw.GetFloat(), DMG_SLASH );
		if ( pHurt )
		{
			CTakeDamageInfo info( this, this, sk_xorteb_dmg_claw.GetFloat(), DMG_SLASH );
			CalculateMeleeDamageForce( &info, GetAbsVelocity(), pHurt->GetAbsOrigin() );
			pHurt->TakeDamage( info );

			if ( pHurt->IsPlayer() )
			{
				pHurt->ViewPunch( UTIL_QAngleFromConVar( ( nEvent == AE_VORTIGAUNT_CLAW_LEFT ) ? sk_alien_slave_viewpunch_claw_left : sk_alien_slave_viewpunch_claw_right ) );
			}
		}
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_ZAP_POWERUP )
	{
		m_flPlaybackRate = 1.0f;

		EntityMessageBegin( this, true );
			WRITE_BYTE( 0 );
			WRITE_LONG( entindex() );
		MessageEnd();

		CSoundParameters params;
		if ( GetParametersForSound( "NPC_Vortigaunt.ZapPowerup", params, NULL ) )
		{
			EmitSound_t ep( params );
			ep.m_nPitch = 150;

			CPASAttenuationFilter filter( this );
			EmitSound( filter, entindex(), ep );
		}
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_ZAP_SHOOT )
	{
		StopLoopingSounds();
		ZapBeam();
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_ZAP_DONE )
	{
		StopLoopingSounds();
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_SWING_SOUND )
	{
		EmitSound( "NPC_Vortigaunt.Swing" );
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_SHOOT_SOUNDSTART )
	{
		CSoundParameters params;
		if ( GetParametersForSound( "NPC_Vortigaunt.StartShootLoop", params, NULL ) )
		{
			EmitSound_t ep( params );
			ep.m_nPitch = 150;

			CPASAttenuationFilter filter( this );
			EmitSound( filter, entindex(), ep );
		}
		return;
	}
	if ( nEvent == AE_NPC_LEFTFOOT )
	{
		EmitSound( "NPC_Vortigaunt.FootstepLeft", pEvent->eventtime );
		return;
	}
	if ( nEvent == AE_NPC_RIGHTFOOT )
	{
		EmitSound( "NPC_Vortigaunt.FootstepRight", pEvent->eventtime );
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_START_DISPEL )
	{
		CSoundParameters params;
		if ( GetParametersForSound( "NPC_Vortigaunt.DispelImpact", params, NULL ) )
		{
			CPASAttenuationFilter filter( this );

			EmitSound_t ep( params );
			ep.m_nChannel = CHAN_BODY;
			EmitSound( filter, entindex(), ep );
		}
		return;
	}
	else if ( nEvent == AE_VORTIGAUNT_ACCEL_DISPEL || nEvent == AE_VORTIGAUNT_START_HEAL_GLOW )
	{
	}
	else if ( nEvent == AE_VORTIGAUNT_DISPEL )
	{
		DispelAttack();
		StopLoopingSounds();
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

int CNPC_XortEB::TranslateSchedule( int scheduleType )
{
	switch ( scheduleType )
	{
	case SCHED_CHASE_ENEMY_FAILED:
		return SCHED_ESTABLISH_LINE_OF_FIRE;

	case SCHED_MELEE_ATTACK1:
		return SCHED_XORTEB_MELEE_ATTACK1;

	case SCHED_MELEE_ATTACK2:
		return SCHED_XORTEB_DISPEL_ATTACK_NOFACING;

	case SCHED_RANGE_ATTACK1:
		return SCHED_XORTEB_RANGE_ATTACK;

	case SCHED_CHASE_ENEMY:
		if ( m_pSquad && GetEnemy() && FVisible( GetEnemy(), MASK_BLOCKLOS ) && ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() ).Length() > 256 )
		{
			if ( !OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, ( m_pSquad->GetVisibleSquadMembers( this ) > 2 ) ) )
				return SCHED_TAKE_COVER_FROM_ENEMY;
		}
		return SCHED_XORTEB_CHASE_ENEMY;

	case SCHED_STANDOFF:
		return TranslateSchedule( SCHED_CHASE_ENEMY );

	case SCHED_TAKE_COVER_FROM_ENEMY:
		return SCHED_XORTEB_TAKE_COVER;

	case SCHED_COWER:
		return SCHED_TAKE_COVER_FROM_ENEMY;
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

Activity CNPC_XortEB::NPC_TranslateActivity( Activity eNewActivity )
{
	return BaseClass::NPC_TranslateActivity( eNewActivity );
}

void CNPC_XortEB::GatherConditions( void )
{
	ClearCondition( COND_XORTEB_INTERRUPT_RUN_TO_HEAL );
	ClearCondition( COND_XORTEB_INTERRUPT_HEALING );
	ClearCondition( COND_XORTEB_INTERRUPT_FEAR );
	ClearCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL );
	ClearCondition( COND_XORTEB_CAN_DODGEMAIN );

	BaseClass::GatherConditions();

	if ( gpGlobals->curtime < m_fNoInterruptTimer )
	{
		ClearCondition( COND_SEE_PLAYER );
		ClearCondition( COND_SEE_ENEMY );
		ClearCondition( COND_XORTEB_FORCE_DISPEL );
		ClearCondition( COND_CAN_RANGE_ATTACK1 );
		ClearCondition( COND_CAN_RANGE_ATTACK2 );
		ClearCondition( COND_CAN_MELEE_ATTACK1 );
		ClearCondition( COND_CAN_MELEE_ATTACK2 );
	}

	int nHealth = GetHealth();
	if ( m_bCanFindHealingNodes && ( nHealth > m_nHealBreakThreshold || !m_bHealingEnabled ) )
	{
		SetCondition( COND_XORTEB_INTERRUPT_HEALING );
		ClearCondition( COND_XORTEB_SEARCH_FEAR_NODE );
	}

	if ( m_bCanFindHealingNodes && !m_bHealingEnabled && nHealth < m_nHealSearchThreshold && !IsCurSchedule( SCHED_XORTEB_RUN_TO_HEAL_NODE ) && !IsCurSchedule( SCHED_XORTEB_STAY_FOR_HEAL ) && m_nFearLevel > -2 )
	{
		SetCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL );
	}

	if ( GetEnemy() )
	{
		m_flDistToEnemy = EnemyDistance( GetEnemy() );

		if ( m_DodgeMain_bCanDo && sk_xorteb_dodge_main_enabled.GetBool() && ( GetEnemy()->IsPlayer() || sk_xorteb_dodge_main_enabled_npc.GetBool() ) )
		{
				float flCurTime = gpGlobals->curtime;
				int i = 0;
				for ( ; i < m_DodgeMain_Slots.Count(); i++ )
				{
					if ( m_DodgeMain_Slots[i] > flCurTime )
						break;
				}
				if ( i > 0 )
				{
					m_DodgeMain_Slots.RemoveMultipleFromHead( i );
				}

				if ( m_DodgeMain_Slots.Count() < m_DodgeMain_nMaxSlots && flCurTime > m_DodgeMain_CheckTime )
				{
					// -1 counts as yes here, so a free slot is used almost at once. Only a passed roll while not
					// aimed at stops it.
					if ( UpdateEnemyGunDirectionAvoidance( false, flCurTime, sk_xorteb_dodge_chance_main.GetInt() ) )
					{
						m_DodgeMain_nLastRight = 0;

						int nActivity = TestAndSelectSideStepRandomly();
						if ( nActivity > 0 )
						{
							if ( nActivity == ACT_VORT_DODGE_RIGHT )
							{
								m_DodgeMain_nLastRight = ACT_VORT_DODGE_RIGHT;
								SetCondition( COND_XORTEB_CAN_DODGEMAIN );
							}
							else if ( nActivity == ACT_VORT_DODGE_LEFT )
							{
								m_DodgeMain_nLastRight = ACT_VORT_DODGE_LEFT;
								SetCondition( COND_XORTEB_CAN_DODGEMAIN );
							}
						}
					}
				}
		}

		if ( !HasCondition( COND_CAN_MELEE_ATTACK2 ) )
		{
			int nEnemies = 0;

			CBaseEntity *pEntity;
			for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_xorteb_dispel_range.GetFloat(), FL_CLIENT | FL_FAKECLIENT | FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
			{
				Relationship_t *pRel = FindEntityRelationship( pEntity );
				if ( pEntity && ( pRel->disposition == D_HT || pRel->disposition == D_FR ) )
				{
					nEnemies++;
				}
			}

			// Three or more in range: dispel right away, whatever the cooldown
			if ( nEnemies >= sk_xorteb_dispel_evil_forced_num_enemy_threshold.GetInt() )
			{
				int nHalf = nEnemies / 2;
				if ( !( IsCurSchedule( SCHED_MELEE_ATTACK2 ) || IsCurSchedule( SCHED_XORTEB_DISPEL_ATTACK ) || IsCurSchedule( SCHED_XORTEB_DISPEL_ATTACK_NOFACING ) ) || nHalf >= sk_xorteb_dispel_evil_forced_num_enemy_threshold.GetInt() )
				{
					SetCondition( COND_XORTEB_FORCE_DISPEL );
				}
			}
		}
	}

	if ( m_bDisableSpells )
	{
		ClearCondition( COND_XORTEB_FORCE_DISPEL );
		ClearCondition( COND_CAN_RANGE_ATTACK1 );
		ClearCondition( COND_CAN_RANGE_ATTACK2 );
		ClearCondition( COND_CAN_MELEE_ATTACK2 );
	}
}

void CNPC_XortEB::PrescheduleThink( void )
{
	// Level -2 below -200 points, -1 below -100, 1 above 100, 2 above 200. Points never fade with time.
	if ( m_nFearPoints < 0 )
	{
		if ( m_nFearPoints < sk_xorteb_level_threshold_brave_2.GetInt() )
		{
			m_nFearLevel = -2;
		}
		else if ( m_nFearPoints < sk_xorteb_level_threshold_brave_1.GetInt() )
		{
			m_nFearLevel = -1;
		}
		else
		{
			m_nFearLevel = 0;
		}
	}
	else
	{
		// No effect: the tests below set the level again
		if ( !strcmp( GetEntityName().ToCStr(), "v03" ) )
		{
			m_nFearLevel = 2;
		}

		if ( m_nFearPoints > sk_xorteb_level_threshold_afraid_2.GetInt() )
		{
			m_nFearLevel = 2;
		}
		else if ( m_nFearPoints > sk_xorteb_level_threshold_afraid_1.GetInt() )
		{
			m_nFearLevel = 1;
		}
		else
		{
			m_nFearLevel = 0;
		}
	}

	BaseClass::PrescheduleThink();
}

int CNPC_XortEB::SelectSchedule( void )
{
	if ( m_bPlayTeleportAnimOnSpawn )
	{
		m_bPlayTeleportAnimOnSpawn = false;
		return SCHED_XORTEB_TELEPORT;
	}

	if ( m_NPCState == NPC_STATE_COMBAT )
		return SelectCombatSchedule();

	if ( HasCondition( COND_XORTEB_CAN_SEARCH_FOR_HEAL ) )
		return SCHED_XORTEB_RUN_TO_HEAL_NODE;

	BehaviorSelectSchedule();
	return BaseClass::SelectSchedule();
}

void CNPC_XortEB::OnScheduleChange( void )
{
	StopLoopingSounds();

	BaseClass::OnScheduleChange();
}

int CNPC_XortEB::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
{
	int nSchedule = BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );

	if ( GetEnemy() )
	{
		if ( failedSchedule == SCHED_BACK_AWAY_FROM_ENEMY || failedSchedule == SCHED_TAKE_COVER_FROM_ENEMY || failedSchedule == SCHED_XORTEB_TAKE_COVER )
		{
			if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
				return SCHED_MELEE_ATTACK1;

			if ( ( m_nFearLevel == 1 && RandomInt( 0, 100 ) < 50 ) || ( m_nFearLevel >= 2 && RandomInt( 0, 100 ) < 70 ) )
			{
				if ( m_bHasFearNodes )
				{
					m_failSchedule = SCHED_XORTEB_WET_MY_PANTS;
					return SCHED_XORTEB_RUN_TO_FEAR_HINT_NODE;
				}
			}

			// The clamp gives at least 1, so this is never less than twice the cvar: 100 with the default of 50
			int nDispelChance = (int)( sk_xorteb_cornered_force_dispel_chance.GetInt() + sk_xorteb_cornered_force_dispel_chance.GetInt() * ( clamp<int>( +m_nFearLevel, -3, -1 ) * -1.0 ) );

			if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) && m_flDistToEnemy < sk_xorteb_dispel_range.GetFloat() && ( m_nFearLevel <= -2 || RandomInt( 0, 100 ) < nDispelChance ) )
				return SCHED_MELEE_ATTACK2;

			if ( m_nFearLevel >= 1 )
				return SCHED_RUN_FROM_ENEMY;
		}
	}

	if ( nSchedule != SCHED_FAIL )
	{
		m_failSchedule = -1;
		return nSchedule;
	}

	return SCHED_FAIL;
}

bool CNPC_XortEB::IsInterruptable( void )
{
	if ( IsCurSchedule( SCHED_XORTEB_RANGE_ATTACK ) )
		return false;

	return BaseClass::IsInterruptable();
}

// IsCurSchedule() compares with the schedule before TranslateSchedule(), which for a normal zap is
// SCHED_RANGE_ATTACK1. So the first test here and in IsInterruptable() doesn't protect a normal zap.
bool CNPC_XortEB::CanFlinch( void )
{
	if ( IsCurSchedule( SCHED_XORTEB_RANGE_ATTACK ) || IsCurSchedule( SCHED_MELEE_ATTACK1 ) || IsCurSchedule( SCHED_MELEE_ATTACK2 ) )
		return false;

	return BaseClass::CanFlinch();
}

inline bool CNPC_XortEB::FValidateHintType( CAI_Hint *pHint )
{
	if ( pHint->HintType() == HINT_XORT_FEAR_NODE || pHint->HintType() == HINT_XORT_HEAL_NODE )
		return true;

	return BaseClass::FValidateHintType( pHint );
}

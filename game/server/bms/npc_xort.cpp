//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_xort, the Xen vortigaunt that npc_alien_controller and npc_xontroller can possess. The one on
//			Earth, npc_alien_slave, is a separate copy of this code in npc_xortEB.cpp.
//
// Three states, key "XortState": 0 neutral (hates nobody), 1 evil (the default), 2 possessed by a controller.
// Freed slaves go back to neutral. In code: 70 health, and:
//	Zap		from 70 units to any distance it can see, every 6 s, 30 damage (skill.cfg)
//	Claw	within 75 units, 20 damage applied twice (see HandleAnimEvent)
//	Dispel	shock wave when an enemy is within 192 units, every 10 s, 25 damage and a throw
// Evil ones collect fear points: being hurt and losing friends adds, hitting the player subtracts. Past 100 and
// 200 they run and cower more, below -100 and -200 they chase more (PrescheduleThink).
//
// skill.cfg has most sk_xort_* lines commented out, so nearly all the defaults below are what the game uses.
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
#include "ai_senses.h"
#include "ai_squad.h"
#include "ai_squadslot.h"
#include "npc_xort.h"
#include "npc_xontroller.h"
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
#include "shake.h"
#include "itempents.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Healing only happens between the XortEnableHealing and XortDisableHealing inputs. The thresholds are fractions
// of full health; each slave picks its own between min and max when it spawns.
ConVar sk_xort_health( "sk_xort_health", "70", FCVAR_CHEAT );
ConVar sk_xort_health_regen_rate( "sk_xort_health_regen_rate", "5", FCVAR_CHEAT );	// health per second
ConVar sk_xort_healing_search_threshold_min( "sk_xort_healing_search_threshold_min", "0.1", FCVAR_CHEAT );
ConVar sk_xort_healing_search_threshold_max( "sk_xort_healing_search_threshold_max", "0.5", FCVAR_CHEAT );
ConVar sk_xort_healing_break_threshold_min( "sk_xort_healing_break_threshold_min", "0.8", FCVAR_CHEAT );
ConVar sk_xort_healing_break_threshold_max( "sk_xort_healing_break_threshold_max", "1", FCVAR_CHEAT );
ConVar sk_xort_zap_cone( "sk_xort_zap_cone", "0.86602540378443864676372317075294", FCVAR_CHEAT );	// cosine of 30 degrees; outside it the zap doesn't follow the enemy
ConVar sk_xort_dmg_zap( "sk_xort_dmg_zap", "30", FCVAR_CHEAT );	// skill.cfg sets this twice, 25 and then 30, and the last one counts
ConVar sk_xort_charge_time( "sk_xort_charge_time", "1.5", FCVAR_CHEAT );	// not seconds: multiplies the length of the zap animation
ConVar sk_xort_zap_cooldown( "sk_xort_zap_cooldown", "6", FCVAR_CHEAT );
ConVar sk_xort_dmg_claw( "sk_xort_dmg_claw", "20", 0 );
ConVar sk_xort_claw_range( "sk_xort_claw_range", "75", 0 );
ConVar sk_xort_dispel_damage( "sk_xort_dispel_dmg", "25", FCVAR_CHEAT );
ConVar sk_xort_dispel_force( "sk_xort_dispel_force", "450", FCVAR_CHEAT );
ConVar sk_xort_dispel_forcez( "sk_xort_dispel_forcez", "256", FCVAR_CHEAT );
ConVar sk_xort_dispel_punch_angle( "sk_xort_dispel_angle", "0", FCVAR_CHEAT );	// view kick for players in degrees, off at 0
ConVar sk_xort_dispel_range( "sk_xort_dispel_range", "192", 0 );	// where it starts one; the wave itself reaches 1.5 times this
ConVar sk_xort_dispel_time( "sk_xort_dispel_time", "10", FCVAR_CHEAT );
ConVar sk_xort_dispel_enable( "sk_xort_dispel_enable", "1", FCVAR_CHEAT );	// not used; the "bDisableSpells" key turns off dispel and zap
ConVar sk_xort_dispel_possed_forced_chance( "sk_xort_dispel_possed_chance", "40", FCVAR_CHEAT );	// not used
ConVar sk_xort_dispel_possed_forced_num_enemy_threshold( "sk_xort_dispel_possed_forced_num_enemy_threshold", "2", FCVAR_CHEAT );	// this many enemies in range make it dispel at once, cooldown or not
ConVar sk_xort_dispel_evil_forced_time( "sk_xort_dispel_evil_forced_time", "20", FCVAR_CHEAT );	// not used
ConVar sk_xort_dispel_evil_forced_num_enemy_threshold( "sk_xort_dispel_evil_forced_num_enemy_threshold", "3", FCVAR_CHEAT );
ConVar sk_xort_bullet_dmg_scale( "sk_xort_bullet_dmg_scale", "1", FCVAR_CHEAT );
ConVar sk_xort_357_dmg_scale( "sk_xort_357_dmg_scale", "1", FCVAR_CHEAT );	// applied twice, in TraceAttack and OnTakeDamage_Alive: 2 gives 4 times the damage
ConVar sk_xort_buckshot_dmg_scale( "sk_xort_buckshot_dmg_scale", "1", FCVAR_CHEAT );
ConVar gib_system_allow_xort_fx( "sv_gib_system_allow_xort_fx", "1", FCVAR_ARCHIVE );	// not used
ConVar sk_xort_fear_hp_threshold_inner( "sk_xort_fear_hp_threshold_inner", "20", FCVAR_CHEAT, "approx 1/3 of max health" );	// not used, nor is the next one
ConVar sk_xort_fear_hp_threshold_outer( "sk_xort_fear_hp_threshold_outer", "35", FCVAR_CHEAT, "approx 1/2 of max health" );
ConVar sk_xort_controlled_to_passive_dmg_time_threshold( "sk_xort_controlled_to_passive_dmg_time_threshold", "10", FCVAR_CHEAT );	// not used
ConVar sk_xort_controlled_to_passive_dmg_time_threshold_from_player( "sk_xort_controlled_to_passive_dmg_time_threshold_from_player", "-1", FCVAR_CHEAT );	// no effect at normal values, see ChangeXortState
ConVar sk_xort_dmg_call_everyone_ignore_radius( "sk_xort_dmg_call_everyone", "1", FCVAR_CHEAT );	// 0 = calls only its squad, 1 = also every npc_xort within the radius
ConVar sk_xort_dmg_call_radius( "sk_xort_dmg_call_radius", "1100", FCVAR_CHEAT );
ConVar sk_xort_dmg_call_cooldown( "sk_xort_dmg_call_cooldown", "20000.0", FCVAR_CHEAT );	// seconds; each heavy hit after a call takes half of this off
ConVar sk_xort_dmg_call_hp_threshold_for_neutrals( "sk_xort_dmg_call_hp_threshold_for_neutrals", "0.5", FCVAR_CHEAT );	// see OnTakeDamage_Alive; only used with dumb mode off
ConVar sk_xort_alert_call_everyone( "sk_xort_alert_call_everyone", "1", FCVAR_CHEAT );
ConVar sk_xort_alert_call_radius( "sk_xort_alert_call_radius", "1100", FCVAR_CHEAT );	// no effect: the call uses sk_xort_dmg_call_radius
ConVar sk_xort_alert_call_cooldown( "sk_xort_alert_call_cooldown", "6.0", FCVAR_CHEAT );	// not used, nor is the next one: it calls once in its life
ConVar sk_xort_alert_call_chance_out_of_100( "sk_xort_alert_call_chance_out_of_100", "60", FCVAR_CHEAT );
ConVar sk_xort_dumb_mode_enabled( "sk_xort_dumb_mode_enabled", "1", FCVAR_CHEAT );	// 1 = neutral slaves never turn on whoever hurts them; 1 shipped
ConVar sk_xort_fear_deadalive_detect_rad( "sk_xort_fear_deadalive_detect_rad", "1100", FCVAR_CHEAT );	// only read by AliveDeadXortsInRadius(), which nothing calls
ConVar sk_xort_cornered_force_dispel_chance( "sk_xort_cornered_force_dispel_chance", "50", FCVAR_CHEAT, "Chance out of 100" );
ConVar sk_xort_evade_cooldown( "sk_xort_evade_cooldown", "10", FCVAR_CHEAT );	// not used, nor is the next one
ConVar sk_xort_evade_stuck_threshold_time( "sk_xort_evade_stuck_threshold_time", "9999", FCVAR_CHEAT );
ConVar sk_xort_possessed_cooldown_multiplier( "sk_xort_possessed_cooldown_multiplier", "0.8", FCVAR_CHEAT );
ConVar sk_xort_possessed_anim_multiplier( "sk_xort_possessed_anim_multiplier", "0.8", FCVAR_CHEAT );
ConVar sk_xort_possessed_dmg_multiplier( "sk_xort_possessed_dmg_multiplier", "1.1", FCVAR_CHEAT );
ConVar sk_xort_possession_break_attempt_cooldown( "sk_xort_possession_break_attempt_cooldown", "5", FCVAR_CHEAT );	// seconds, plus up to 1; the map key wins if set
ConVar sk_xort_possession_break_attempt_chance( "sk_xort_possession_break_chance", "40", FCVAR_CHEAT );	// percent chance to stop and struggle
ConVar sk_xort_possession_break_exit_chance( "sk_xort_possession_break_exit_chance", "25", FCVAR_CHEAT );	// percent chance that a struggle frees it
ConVar sk_xort_zap_evil_ignore_chance( "sk_xort_zap_evil_ignore_chance", "40", FCVAR_CHEAT );	// not used
ConVar sk_xort_zap_attack_slots( "sk_xort_zap_attack_slots", "2", FCVAR_CHEAT, "-1 to disable the slot system. Determines max number of xort that can zap you at same time. " );	// per squad, at most 10
ConVar sk_xort_zap_attack_slots_possessed( "sk_xort_zap_attack_slots_possessed", "3", FCVAR_CHEAT, "-1 to disable the slot system. Determines max number of xort that can zap you at same time. " );	// not used
ConVar sk_xort_state_override( "sk_xort_state_override", "-1", FCVAR_CHEAT, "-1:OFF, 0:Neutral 1:Evil 2:Possed 3:Dispel" );	// 0-2 hit one slave and reset to -1; 3 stays on for all of them
ConVar sk_xort_fear_node_search_rad( "sk_xort_fear_node_search_rad", "1100", FCVAR_CHEAT );	// used for heal nodes too
ConVar sk_xort_heal_node_search_rad( "sk_xort_heal_node_search_rad", "600", FCVAR_CHEAT );	// not used, nor are the next two
ConVar sk_xort_break_the_spell_cooldown( "sk_xort_break_the_spell_cooldown", "5", FCVAR_CHEAT );
ConVar sk_xort_break_the_spell_chance( "sk_xort_break_the_spell_chance", "25", FCVAR_CHEAT, "Porbability 0-100" );
// Fear points and the fear level they give (-2 bravest, 2 most afraid). sk_xort_fp_* are the points for each event.
ConVar sk_xort_level_threshold_brave_2( "sk_xort_level_threshold_brave_2", "-200", FCVAR_CHEAT );
ConVar sk_xort_level_threshold_brave_1( "sk_xort_level_threshold_brave_1", "-100", FCVAR_CHEAT );
ConVar sk_xort_level_threshold_afraid_1( "sk_xort_level_threshold_afraid_1", "100", FCVAR_CHEAT );
ConVar sk_xort_level_threshold_afraid_2( "sk_xort_level_threshold_afraid_2", "200", FCVAR_CHEAT );
ConVar sk_xort_fp_squad_mem_death( "sk_xort_fp_squad_mem_death", "40", FCVAR_CHEAT );
ConVar sk_xort_fp_squad_mem_death_in_vision( "sk_xort_fp_squad_mem_death_in_vision", "50", FCVAR_CHEAT );
ConVar sk_xort_fp_friendly_death_vision( "sk_xort_fp_friendly_death_vision", "20", FCVAR_CHEAT );
ConVar sk_xort_fp_damage_from_player( "sk_xort_fp_damage_from_player", "10", FCVAR_CHEAT );
ConVar sk_xort_fp_sees_dead_body( "sk_xort_fp_sees_dead_body", "15", FCVAR_CHEAT );	// not used
ConVar sk_xort_fp_damage_enemy( "sk_xort_fp_damage_enemy", "-20", FCVAR_CHEAT );	// hit the player with a dispel
ConVar sk_xort_fp_damage_enemy_with_zap( "sk_xort_fp_damage_enemy_with_zap", "-20", FCVAR_CHEAT );	// hit the player with a zap
ConVar sk_xort_fp_squad_mem_damage( "sk_xort_fp_squad_mem_damage", "-5", FCVAR_CHEAT );	// not used


#define XORT_NODE_SEARCH_RADIUS	999999.0f

extern bool IsPlayerHoldingItem( CBaseEntity *pEntity );
extern bool BreakOrDropPlayerHeldItem( CBaseEntity *pBreaker, CBaseEntity *pHeld, CTakeDamageInfo *pInfo, float flDamage );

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

// shared with npc_xortEB.cpp, which declares them extern
int AE_VORTIGAUNT_START_HEAL_GLOW;
int ACT_VORTIGAUNT_CALL_FOR_HELP;
int ACT_VORTIGAUNT_CHATTER;
int ACT_IDLE_TO_SCARED;
int ACT_SCARED_IDLE;
int ACT_SCARED_IDLE_LOOPED;
int ACT_SCARED_TO_IDLE;
int ACT_VORT_DODGE_LEFT;
int ACT_VORT_DODGE_RIGHT;
int ACT_TELEPORT_LAND;

int ACT_IDLE_TO_POSSESSED;
int ACT_POSSESSED_IDLE;
int ACT_POSSESSED_TO_IDLE;

void CNPC_Xort::InputDisableHealing( inputdata_t &inputdata )
{
	m_bHealingEnabled = false;
}

void CNPC_Xort::InputAddFearPoints( inputdata_t &inputdata )
{
	AddFearPoints( inputdata.value.Int() );
}

Class_T	CNPC_Xort::Classify( void )
{
	return CLASS_ALIEN_MILITARY;
}

int CNPC_Xort::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( flDist > sk_xort_claw_range.GetFloat() )
		return COND_TOO_FAR_TO_ATTACK;

	return COND_CAN_MELEE_ATTACK1;
}

Vector CNPC_Xort::FacingPosition( void )
{
	return WorldSpaceCenter();
}

Vector CNPC_Xort::GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget )
{
	return VECTOR_CONE_1DEGREES;
}

float CNPC_Xort::InnateRange1MaxRange( void )
{
	return 512.0f * 512.0f;
}

TraceType_t CNPC_Xort::CBreakGlassFilter::GetTraceType() const
{
	return TRACE_EVERYTHING;
}

float CNPC_Xort::SequenceDuration( CStudioHdr *pStudioHdr, int iSequence )
{
	if ( GetActivity() == ACT_VORTIGAUNT_DISPEL )
	{
		return BaseClass::SequenceDuration( pStudioHdr, iSequence ) * m_flAnimRateScale;
	}

	switch ( GetActivity() )
	{
	case ACT_RANGE_ATTACK1:
		if ( sk_xort_charge_time.GetFloat() > 0.0f )
			return BaseClass::SequenceDuration( pStudioHdr, iSequence ) * ( sk_xort_charge_time.GetFloat() * m_flAnimRateScale );
		break;
	}

	return BaseClass::SequenceDuration( pStudioHdr, iSequence );
}

int CNPC_Xort::SelectWeightedSequence( Activity activity )
{
	if ( activity == ACT_RUN )
		return m_nRunZapSequence;						// it always runs with the "run_zap" sequence

	return BaseClass::SelectWeightedSequence( activity );
}

void CNPC_Xort::InputEnableHealing( inputdata_t &inputdata )
{
	m_bHealingEnabled = true;
	SetSchedule( SCHED_XORT_STAY_FOR_HEAL );
}

void CNPC_Xort::InputStartScriptedFearSchedule( inputdata_t &inputdata )
{
	SetSchedule( SCHED_XORT_RUN_TO_FEAR_HINT_NODE_SCRIPTED_LOOPED );
}

void CNPC_Xort::Precache()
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

void CNPC_Xort::IdleSound( void )
{
	EmitSound( "NPC_Vortigaunt.Idle" );
}

void CNPC_Xort::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "NPC_Vortigaunt.Death" );
}

void CNPC_Xort::StopLoopingSounds( void )
{
	StopSound( "NPC_Vortigaunt.StartHealLoop" );
	StopSound( "NPC_Vortigaunt.StartShootLoop" );
	StopSound( "NPC_Vortigaunt.SuitCharge" );
	StopSound( "NPC_Vortigaunt.ZapPowerup" );

	BaseClass::StopLoopingSounds();
}

void CNPC_Xort::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_XORT_DODGE_LEFT:
		AutoMovement();
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;

	case TASK_XORT_DODGE_RIGHT:
		AutoMovement();
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;

	case TASK_GET_PATH_TO_ENEMY_LOS:
		{
			Task_t lkpTask = { TASK_GET_PATH_TO_ENEMY_LKP_LOS, pTask->flTaskData };
			RunTask( &lkpTask );
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

void CNPC_Xort::PainSound( const CTakeDamageInfo &info )
{
	if ( gpGlobals->curtime > m_flNextPainSoundTime )
	{
		EmitSound( "NPC_Vortigaunt.Pain" );
		m_flNextPainSoundTime = gpGlobals->curtime + RandomFloat( 1.0f, 4.0f );
	}
}

Vector CNPC_Xort::BodyTarget( const Vector &posSrc, bool bNoisy )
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

bool CNPC_Xort::ShouldPlayIdleSound( void )
{
	if ( m_spawnflags & SF_NPC_GAG )
		return false;

	if ( gpGlobals->curtime < m_flNextIdleSoundTime )
		return false;

	m_flNextIdleSoundTime = gpGlobals->curtime + RandomFloat( 3.0f, 6.0f );
	return ( random->RandomInt( 0, 2 ) == 0 );
}

float CNPC_Xort::MaxYawSpeed( void )
{
	float flSpeed;
	if ( m_nXortState == XORT_STATE_POSSESSED )
	{
		switch ( GetActivity() )
		{
		case ACT_IDLE:
		case ACT_WALK:
			flSpeed = 50;
			break;
		case ACT_RUN:
			flSpeed = 70;
			break;
		default:
			flSpeed = 90;
			break;
		}
	}
	else if ( m_nXortState == XORT_STATE_EVIL )
	{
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
	}
	else
	{
		switch ( GetActivity() )
		{
		case ACT_IDLE:
		case ACT_WALK:
			flSpeed = 45;
			break;
		case ACT_RUN:
			flSpeed = 45;
			break;
		default:
			flSpeed = 45;
			break;
		}
	}

	return flSpeed;
}

void CNPC_Xort::Touch( CBaseEntity *pOther )
{
	BaseClass::Touch( pOther );

	if ( m_nXortState == XORT_STATE_NEUTRAL && pOther->IsPlayer() )
		SetCondition( COND_GIVE_WAY );
}

Disposition_t CNPC_Xort::IRelationType( CBaseEntity *pTarget )
{
	if ( m_nXortState == XORT_STATE_NEUTRAL )
		return D_NU;

	if ( pTarget->Classify() == CLASS_SNARK )
		return D_HT;

	if ( m_nXortState == XORT_STATE_NEUTRAL )			// never reached: neutral already returned above
		return m_arrHateRelationOverrides[ pTarget->Classify() ] ? D_HT : D_NU;

	return BaseClass::IRelationType( pTarget );
}

int CNPC_Xort::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( m_bDisableSpells && m_nXortState != XORT_STATE_POSSESSED )
		return COND_NONE;

	if ( gpGlobals->curtime < m_flNextZapTime )
		return COND_NONE;

	if ( IsCurSchedule( SCHED_SCENE_GENERIC ) )
		return COND_NONE;

	if ( flDist <= 70 )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > InnateRange1MaxRange() )
		// Never true in practice: InnateRange1MaxRange() returns 262144 units, so only sight limits the zap
		return COND_TOO_FAR_TO_ATTACK;

	return ( flDot < 0.707106781187 ) ? COND_NOT_FACING_ATTACK : COND_CAN_RANGE_ATTACK1;
}

int CNPC_Xort::MeleeAttack2Conditions( float flDot, float flDist )
{
	if ( m_bDisableSpells && m_nXortState != XORT_STATE_POSSESSED )
		return COND_NONE;

	if ( gpGlobals->curtime < m_flNextDispelTime )
		return COND_NONE;

	if ( flDist > sk_xort_dispel_range.GetFloat() )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK2;
}

bool CNPC_Xort::CBreakGlassFilter::ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
{
	CBaseEntity *pEntity = gEntList.GetBaseEntity( pHandleEntity->GetRefEHandle() );
	if ( !pEntity || pEntity == m_hOwner.Get() || ( m_bDamageGlass && pEntity->Classify() == CLASS_ALIEN_MILITARY ) )
		return false;

	if ( pEntity->m_takedamage != DAMAGE_YES || pEntity->IsPlayer() )
		return true;

	if ( ( !pEntity->IsNPC() || pEntity->Classify() != CLASS_BULLSEYE ) && !FClassnameIs( pEntity, "func_breakable_surf" ) )
		return true;

	// A zap that starts on glass or an npc_bullseye does its damage in a small blast there and carries on
	if ( m_bDamageGlass )
	{
		trace_t tr;
		UTIL_TraceLine( m_pRay->m_Start, m_pRay->m_Start + m_pRay->m_Delta, MASK_SHOT, m_hOwner, COLLISION_GROUP_NONE, &tr );

		if ( tr.DidHit() && tr.m_pEnt == pEntity )
		{
			CTakeDamageInfo info( m_hOwner, m_hOwner, sk_xort_dmg_zap.GetInt(), DMG_SHOCK | DMG_BULLET );
			RadiusDamage( info, tr.endpos, info.GetDamage() * 2.5f, CLASS_SNARK, m_hOwner );
		}
	}

	return false;
}

void CNPC_Xort::TraceAttack( const CTakeDamageInfo &inputInfo, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	CTakeDamageInfo info = inputInfo;

	if ( info.GetDamageType() & DMG_BULLET )
	{
		if ( info.GetAmmoType() == GetAmmoDef()->Index( "357" ) )
		{
			info.ScaleDamage( sk_xort_357_dmg_scale.GetFloat() );
		}
	}

	BaseClass::TraceAttack( info, vecDir, ptr, NULL );
}

void CNPC_Xort::NPCThink( void )
{
	if ( m_bHealingEnabled )
	{
		float flRegen = sk_xort_health_regen_rate.GetFloat() * gpGlobals->frametime + m_flHealthRegenAccum;
		int nRegen = (int)flRegen;
		m_flHealthRegenAccum = flRegen - nRegen;
		nRegen += m_iHealth;
		m_iHealth = MIN( nRegen, GetMaxHealth() );
	}

	BaseClass::NPCThink();
}

bool CNPC_Xort::InnateWeaponLOSCondition( const Vector &ownerPos, const Vector &targetPos, bool bSetConditions )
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

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// Input XortChangeState: 0 neutral, 1 evil, 2 possessed. Forced, so 0 also calms a slave the player has provoked.
//-----------------------------------------------------------------------------
void CNPC_Xort::InputChangeXortState( inputdata_t &inputdata )
{
	ChangeXortState( (XORT_STATE_TYPE)inputdata.value.Int(), true );
}

// Makes it run to fear nodes (AI hint type 1202) even when its fear points are low
void CNPC_Xort::InputInduceAfraidFromControllers( inputdata_t &inputdata )
{
	m_bAfraidOfControllers = inputdata.value.Bool();

	m_bHasFearNodes = ( FindFearNode( XORT_NODE_SEARCH_RADIUS ) != NULL );
	if ( m_bHasFearNodes )
		DevMsg( "FEAR NODES - FOUND \n" );
	else
		DevMsg( "FEAR NODES - NONE \n" );
}

#line 616


void CNPC_Xort::AddFearPoints( int nPoints )
{
	m_nFearPoints += nPoints;
}

void CNPC_Xort::ChangeXortState( XORT_STATE_TYPE eState, bool bForce )
{
	if ( !bForce && m_nXortState == eState )
		return;

	m_flCooldownScale = 1.0f;
	m_flDamageScale = 1.0f;
	m_flAnimRateScale = 1.0f;

	switch ( m_nXortState )
	{
#ifdef _MSC_VER
	case XORT_STATE_NEUTRAL:
		if ( eState == XORT_STATE_NEUTRAL )
			eState = XORT_STATE_NEUTRAL;
		break;
#endif

	case XORT_STATE_EVIL:
		if ( eState == XORT_STATE_NEUTRAL && !bForce )
		{
			if ( gpGlobals->curtime - m_flUnknown1340 < sk_xort_controlled_to_passive_dmg_time_threshold_from_player.GetFloat() || HasMemory( bits_MEMORY_PROVOKED ) )
				eState = XORT_STATE_EVIL;
			else if ( m_arrHateRelationOverrides[CLASS_PLAYER] )
				eState = XORT_STATE_EVIL;
		}
		break;

	case XORT_STATE_POSSESSED:
		if ( eState == XORT_STATE_NEUTRAL && !bForce )
		{
			// m_flUnknown1340 is always -999, so this can't be true with the default of -1
			if ( gpGlobals->curtime - m_flUnknown1340 < sk_xort_controlled_to_passive_dmg_time_threshold_from_player.GetFloat() )
				eState = XORT_STATE_EVIL;
		}

		SetSchedule( SCHED_XORT_POSSESS_EXIT );
		StopSound( "sfx.scripted.vort_mindcontrol01" );
		break;
	}

	m_nXortState = eState;

	switch ( eState )
	{
	case XORT_STATE_NEUTRAL:
		V_memset( m_arrHateRelationOverrides, 0, sizeof( m_arrHateRelationOverrides ) );
		SetState( NPC_STATE_IDLE );

		EntityMessageBegin( this, true );
			WRITE_BYTE( 2 );
			WRITE_LONG( entindex() );
		MessageEnd();
		break;

	case XORT_STATE_EVIL:
		SetState( NPC_STATE_IDLE );
		break;

	case XORT_STATE_POSSESSED:
		SetSchedule( SCHED_XORT_POSSESS_ENTER );
		SetState( NPC_STATE_COMBAT );
		m_flCooldownScale = sk_xort_possessed_cooldown_multiplier.GetFloat();
		m_flDamageScale = sk_xort_possessed_dmg_multiplier.GetFloat();
		m_flAnimRateScale = sk_xort_possessed_anim_multiplier.GetFloat();

		m_fPossesBreakAttempTime = gpGlobals->curtime + ( ( m_fPossesBreakCooldownOVerride > 0.001f ) ? m_fPossesBreakCooldownOVerride : sk_xort_possession_break_attempt_cooldown.GetFloat() ) + RandomFloat( 0, 1 );
		EmitSound( "sfx.scripted.vort_mindcontrol01" );
		break;
	}
}

void CNPC_Xort::Spawn( void )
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
	m_iHealth = sk_xort_health.GetFloat();
	SetViewOffset( Vector( 0, 0, 64 ) );
	m_HackedGunPos = Vector( 0, 0, 48 );

	CapabilitiesAdd( bits_CAP_SQUAD | bits_CAP_NO_HIT_SQUADMATES | bits_CAP_FRIENDLY_DMG_IMMUNE );
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK2 );
	CapabilitiesAdd( bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE | bits_CAP_AIM_GUN );

	m_flEyeIntegRate = 0.6f;
	m_takedamage = DAMAGE_YES;
	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );

	NPCInit();

	memset( m_arrHateRelationOverrides, 0, sizeof( m_arrHateRelationOverrides ) );

	m_BodyTargetBone = LookupBone( "ValveBiped.spine3" );
	m_nRunZapSequence = LookupSequence( "run_zap" );
	m_nXortStateInitial = m_nXortState;

	if ( m_nDamageCall_IgnoreRadius < 0 )
	{
		m_nDamageCall_IgnoreRadius = ( sk_xort_dmg_call_everyone_ignore_radius.GetInt() > 0 );
	}

	if ( m_fDamageCallRadius < 0.0f )
	{
		m_fDamageCallRadius = sk_xort_dmg_call_radius.GetFloat();
	}

	if ( m_nAlertCallEveryone < 0 )
	{
		m_nAlertCallEveryone = ( sk_xort_alert_call_everyone.GetInt() > 0 );
	}

	if ( m_fAlertCallRadius < 0.0f )
	{
		m_fAlertCallRadius = sk_xort_alert_call_radius.GetFloat();
	}

	m_nXortStateInitial = m_nXortState;
	ChangeXortState( (XORT_STATE_TYPE)m_nXortState.Get(), true );

	int nBreakMin = sk_xort_healing_break_threshold_min.GetFloat() * sk_xort_health.GetFloat();
	int nBreakMax = sk_xort_healing_break_threshold_max.GetFloat() * sk_xort_health.GetFloat();
	m_nHealBreakThreshold = RandomInt( nBreakMin, nBreakMax );

	int nSearchMin = sk_xort_healing_search_threshold_min.GetFloat() * sk_xort_health.GetFloat();
	int nSearchMax = sk_xort_healing_search_threshold_max.GetFloat() * sk_xort_health.GetFloat();
	m_nHealSearchThreshold = RandomInt( nSearchMin, nSearchMax );
	m_nFearPoints = ( m_nFearLevel + 3 ) * 100 - 300;
}

// Picks a side at random and needs only half a body width of free floor. If just the other side is free it still
// steps to the side it picked first, so it can dodge into a wall.
int CNPC_Xort::TestAndSelectSideStepRandomly( void )
{
	int nDir = ( RandomInt( 0, 100 ) < 50 ) ? 1 : -1;

	static float staticMyWidth = CollisionProp()->OBBSize().x * 0.5f;

	Vector vecRight;
	GetVectors( NULL, &vecRight, NULL );
	Vector vecStart = GetAbsOrigin();

	Vector vecEnd = vecStart + vecRight * nDir * staticMyWidth;
	if ( TestSideStepDodge( vecStart, vecEnd ) )
		return ( nDir > 0 ) ? SCHED_XORT_SIDESTEP_RIGHT : SCHED_XORT_SIDESTEP_LEFT;
	vecEnd = vecStart - vecRight * nDir * staticMyWidth;
	if ( TestSideStepDodge( vecStart, vecEnd ) )
		return ( nDir > 0 ) ? SCHED_XORT_SIDESTEP_RIGHT : SCHED_XORT_SIDESTEP_LEFT;

	return SCHED_NONE;
}

// Fear points above 100. Above 200 its only attack here is the claw; it runs to a heal or
// fear node, or just away.
int CNPC_Xort::SelectCombatScheduleEvil_Afraid( void )
{
	int nSched = SelectFlinchSchedule();
	if ( nSched != SCHED_NONE )
		return nSched;

	if ( HasCondition( COND_NEW_ENEMY ) && gpGlobals->curtime - GetEnemies()->FirstTimeSeen( GetEnemy() ) < 2.0 )
		return SCHED_WAKE_ANGRY;

	if ( IsCurSchedule( SCHED_WAKE_ANGRY ) && HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) )
	{
		m_failSchedule = SCHED_FEAR_FACE;
		return SCHED_XORT_RUN_TO_HEAL_NODE;
	}

	if ( HasCondition( COND_ENEMY_DEAD ) )
	{
		SetEnemy( NULL );
		if ( ChooseEnemy() )
			ClearCondition( COND_ENEMY_DEAD );

#ifdef _MSC_VER
		int nExtra = ( m_nFearLevel - 1 > 0 ) ? m_nFearLevel - 1 : 0;
		if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 50 + nExtra * 10 )
#else
		int nChance = 50;
		if ( m_nFearLevel > 1 )
			nChance += ( m_nFearLevel - 1 ) * 10;

		if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < nChance )
#endif
			return SCHED_XORT_RUN_TO_HEAL_NODE;

		SetState( NPC_STATE_ALERT );
		return SelectSchedule();
	}

	if ( IRelationType( GetEnemy() ) == D_FR )
	{
		if ( HasCondition( COND_SEE_ENEMY ) || HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) )
		{
			FearSound();
			if ( m_bHasFearNodes )
				m_failSchedule = SCHED_XORT_RUN_TO_FEAR_HINT_NODE;
			else
				m_failSchedule = SCHED_XORT_WET_MY_PANTS;
			return SCHED_RUN_FROM_ENEMY;
		}

		AI_EnemyInfo_t *pMemory = GetEnemies()->Find( GetEnemy() );
		if ( ( pMemory && pMemory->bUnforgettable ) || ( GetEnemyLastTimeSeen() > ( gpGlobals->curtime - 5.0 ) ) )
		{
			if ( FInAimCone( GetEnemy()->EyePosition() ) && m_nFearLevel < 2 )
				return SCHED_COMBAT_STAND;

			if ( m_nFearLevel > 1 )
				return SCHED_XORT_WET_MY_PANTS;

			return SCHED_FEAR_FACE;
		}
	}

	if ( ( IsCurSchedule( SCHED_RANGE_ATTACK1 ) && RandomInt( 0, 100 ) < 50 ) ||
		 ( ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) ) && RandomInt( 0, 100 ) < 30 && !IsCurSchedule( SCHED_XORT_SIDESTEP_LEFT ) && !IsCurSchedule( SCHED_XORT_SIDESTEP_RIGHT ) ) )
	{
		int nSideStep = TestAndSelectSideStepRandomly();
		if ( nSideStep )
			return nSideStep;
	}

#ifdef _MSC_VER
	int nExtra2 = ( m_nFearLevel - 1 > 0 ) ? m_nFearLevel - 1 : 0;
	if ( m_bHasFearNodes && m_bAfraidOfControllers && RandomInt( 0, 100 ) < 50 + nExtra2 * 10 )
#else
	int nChance = 50;
	if ( m_nFearLevel > 1 )
		nChance += ( m_nFearLevel - 1 ) * 10;

	if ( m_bHasFearNodes && m_bAfraidOfControllers && RandomInt( 0, 100 ) < nChance )
#endif
		return SCHED_XORT_RUN_TO_FEAR_HINT_NODE;

	if ( m_nFearLevel > 1 )
	{
#ifdef _MSC_VER
		if ( !HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		{
			if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && ( RandomInt( 0, 100 ) < 50 || m_nFearLevel > 1 ) )
			{
				if ( m_bHasFearNodes )
					m_failSchedule = SCHED_XORT_RUN_TO_FEAR_HINT_NODE;
				else
					m_failSchedule = SCHED_RUN_FROM_ENEMY;
				return SCHED_XORT_RUN_TO_HEAL_NODE;
			}

			if ( m_bHasFearNodes && ( RandomInt( 0, 100 ) < 50 || m_nFearLevel > 1 ) )
			{
				m_failSchedule = SCHED_XORT_WET_MY_PANTS;
				return SCHED_XORT_RUN_TO_FEAR_HINT_NODE;
			}

			return SCHED_RUN_FROM_ENEMY;
		}

		return SCHED_MELEE_ATTACK1;
#else
		if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			return SCHED_MELEE_ATTACK1;

		if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && ( RandomInt( 0, 100 ) < 50 || m_nFearLevel > 1 ) )
		{
			if ( m_bHasFearNodes )
				m_failSchedule = SCHED_XORT_RUN_TO_FEAR_HINT_NODE;
			else
				m_failSchedule = SCHED_RUN_FROM_ENEMY;
			return SCHED_XORT_RUN_TO_HEAL_NODE;
		}

		if ( m_bHasFearNodes && ( RandomInt( 0, 100 ) < 50 || m_nFearLevel > 1 ) )
		{
			m_failSchedule = SCHED_XORT_WET_MY_PANTS;
			return SCHED_XORT_RUN_TO_FEAR_HINT_NODE;
		}

		return SCHED_RUN_FROM_ENEMY;
#endif
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) && RandomInt( 0, 100 ) < 40 )
		return SCHED_XORT_DISPEL_ATTACK_NOFACING;

	if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 60 )
		return SCHED_XORT_RUN_TO_HEAL_NODE;

	if ( !HasCondition( COND_SEE_ENEMY ) )
	{
		if ( HasCondition( COND_ENEMY_OCCLUDED ) && HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 60 )
			return SCHED_XORT_RUN_TO_HEAL_NODE;

		if ( !HasCondition( COND_ENEMY_OCCLUDED ) )
			return SCHED_COMBAT_FACE;

		if ( m_nFearLevel > 1 && !IsCurSchedule( SCHED_TAKE_COVER_FROM_ENEMY ) )
			return SCHED_TAKE_COVER_FROM_ENEMY;

		return SCHED_ESTABLISH_LINE_OF_FIRE;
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
			int nSlots = sk_xort_zap_attack_slots.GetInt();
			if ( nSlots < 1 )
				return SCHED_RANGE_ATTACK1;

			if ( OccupyStrategySlotRange( SQUAD_SLOT_XORT_ZAP_ATTACK_1, MIN( SQUAD_SLOT_XORT_ZAP_ATTACK_1 + nSlots - 1, SQUAD_SLOT_XORT_ZAP_ATTACK_10 ) ) )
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
			if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 60 )
				return SCHED_XORT_RUN_TO_HEAL_NODE;

			if ( HasCondition( COND_TOO_FAR_TO_ATTACK ) )
				return SCHED_CHASE_ENEMY;
		}

		if ( m_bHasFearNodes && m_bAfraidOfControllers && !IsCurSchedule( SCHED_XORT_RUN_TO_FEAR_HINT_NODE ) )
			return SCHED_XORT_RUN_TO_FEAR_HINT_NODE;

		if ( m_nFearLevel < 2 && !IsCurSchedule( SCHED_CHASE_ENEMY ) && RandomInt( 0, 100 ) < 50 )
			return SCHED_CHASE_ENEMY;

		return SCHED_TAKE_COVER_FROM_ENEMY;
	}
}

bool CNPC_Xort::TestSideStepDodge( Vector vecStart, Vector vecEnd )
{
	AIMoveTrace_t moveTrace;
	GetMoveProbe()->MoveLimit( NAV_GROUND, vecStart, vecEnd, MASK_NPCSOLID_BRUSHONLY, GetEnemy(), &moveTrace );
	if ( IsMoveBlocked( moveTrace ) )
		return false;
	return true;
}

// Fear points from -100 to 100. Half the time it steps aside after a zap, and 30% of the time when hurt. If all
// zap slots of its squad are taken, it closes in half the time instead.
int CNPC_Xort::SelectCombatScheduleEvil( void )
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
		if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) )
			return SCHED_XORT_RUN_TO_HEAL_NODE;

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

	if ( ( IsCurSchedule( SCHED_RANGE_ATTACK1 ) && RandomInt( 0, 100 ) < 50 ) ||
		 ( ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) ) && RandomInt( 0, 100 ) < 30 && !IsCurSchedule( SCHED_XORT_SIDESTEP_LEFT ) && !IsCurSchedule( SCHED_XORT_SIDESTEP_RIGHT ) ) )
	{
		int nSideStep = TestAndSelectSideStepRandomly();
		if ( nSideStep )
			return nSideStep;
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) && RandomInt( 0, 100 ) < 50 )
		return SCHED_XORT_DISPEL_ATTACK_NOFACING;

	if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 20 )
		return SCHED_XORT_RUN_TO_HEAL_NODE;

	if ( m_bHasFearNodes && m_bAfraidOfControllers && RandomInt( 0, 100 ) < 50 )
		return SCHED_XORT_RUN_TO_FEAR_HINT_NODE;

	if ( !HasCondition( COND_SEE_ENEMY ) )
	{
		if ( !HasCondition( COND_ENEMY_OCCLUDED ) )
			return SCHED_COMBAT_FACE;

		if ( HasCondition( COND_ENEMY_OCCLUDED ) && HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 30 )
			return SCHED_XORT_RUN_TO_HEAL_NODE;

		if ( m_bHasFearNodes && m_bAfraidOfControllers && RandomInt( 0, 100 ) < 30 )
			return SCHED_XORT_RUN_TO_FEAR_HINT_NODE;

		return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	int nSlots = sk_xort_zap_attack_slots.GetInt();
	bool bOccupied = OccupyStrategySlotRange( SQUAD_SLOT_XORT_ZAP_ATTACK_1, MIN( SQUAD_SLOT_XORT_ZAP_ATTACK_1 + nSlots - 1, SQUAD_SLOT_XORT_ZAP_ATTACK_10 ) );
	if ( !bOccupied && RandomInt( 0, 100 ) < 50 )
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
		int nSlots = sk_xort_zap_attack_slots.GetInt();
		if ( nSlots < 1 || bOccupied )
			return SCHED_RANGE_ATTACK1;
	}

	if ( HasCondition( COND_NOT_FACING_ATTACK ) )
		return SCHED_COMBAT_FACE;

	if ( !HasCondition( COND_CAN_RANGE_ATTACK1 ) && !HasCondition( COND_CAN_MELEE_ATTACK1 ) )
	{
		if ( HasCondition( COND_TOO_FAR_TO_ATTACK ) )
			return SCHED_CHASE_ENEMY;

		if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 20 )
			return SCHED_XORT_RUN_TO_HEAL_NODE;

		return SCHED_CHASE_ENEMY;
	}

	if ( !IsCurSchedule( SCHED_CHASE_ENEMY ) && RandomInt( 0, 100 ) < 60 )
		return SCHED_CHASE_ENEMY;

	return SCHED_TAKE_COVER_FROM_ENEMY;
}

// Fear points below -100. Closes in 90% of the time while others hold the zap slots, and heals only 10% of the time.
int CNPC_Xort::SelectCombatScheduleEvil_Brave( void )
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
		if ( !HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) )
			return SelectSchedule();

		return SCHED_XORT_RUN_TO_HEAL_NODE;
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

	if ( ( IsCurSchedule( SCHED_RANGE_ATTACK1 ) && RandomInt( 0, 100 ) < 50 ) ||
		 ( ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) ) && RandomInt( 0, 100 ) < 30 && !IsCurSchedule( SCHED_XORT_SIDESTEP_LEFT ) && !IsCurSchedule( SCHED_XORT_SIDESTEP_RIGHT ) ) )
	{
		int nSideStep = TestAndSelectSideStepRandomly();
		if ( nSideStep )
			return nSideStep;
	}

	if ( !HasCondition( COND_SEE_ENEMY ) )
	{
		if ( !HasCondition( COND_ENEMY_OCCLUDED ) )
			return SCHED_COMBAT_FACE;

		return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	int nSlots = sk_xort_zap_attack_slots.GetInt();
	bool bOccupied = OccupyStrategySlotRange( SQUAD_SLOT_XORT_ZAP_ATTACK_1, MIN( SQUAD_SLOT_XORT_ZAP_ATTACK_1 + nSlots - 1, SQUAD_SLOT_XORT_ZAP_ATTACK_10 ) );
	if ( !bOccupied && RandomInt( 0, 100 ) < 90 )
		return SCHED_CHASE_ENEMY;

	if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) && RandomInt( 0, 100 ) < 75 )
		return SCHED_XORT_DISPEL_ATTACK_NOFACING;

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
		int nSlots = sk_xort_zap_attack_slots.GetInt();
		if ( nSlots < 1 || bOccupied )
			return SCHED_RANGE_ATTACK1;
	}

	if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 10 )
		return SCHED_XORT_RUN_TO_HEAL_NODE;

	if ( HasCondition( COND_NOT_FACING_ATTACK ) )
		return SCHED_COMBAT_FACE;

	if ( !HasCondition( COND_CAN_RANGE_ATTACK1 ) && !HasCondition( COND_CAN_MELEE_ATTACK1 ) )
	{
		if ( HasCondition( COND_TOO_FAR_TO_ATTACK ) )
			return SCHED_CHASE_ENEMY;

		return SCHED_CHASE_ENEMY;
	}

	float flBraveness = clamp( (float)m_nFearLevel * -1.0f, 0.0f, 4.0f );
	int nChance = (int)( flBraveness * 10.0f + 60.0f );
	if ( !IsCurSchedule( SCHED_CHASE_ENEMY ) && RandomInt( 0, 100 ) < nChance )
		return SCHED_CHASE_ENEMY;

	return SCHED_TAKE_COVER_FROM_ENEMY;
}

// Never flees or heals. Now and then it tries to break free of the controller.
int CNPC_Xort::SelectCombatScheduleEvilPossessed( void )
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
		if ( !HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) )
			return SelectSchedule();

		return SCHED_XORT_RUN_TO_HEAL_NODE;
	}

	if ( !HasCondition( COND_SEE_ENEMY ) )
	{
		if ( !HasCondition( COND_ENEMY_OCCLUDED ) )
			return SCHED_COMBAT_FACE;

		return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	if ( ( IsCurSchedule( SCHED_RANGE_ATTACK1 ) && RandomInt( 0, 100 ) < 50 ) ||
		 ( ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) ) && RandomInt( 0, 100 ) < 30 && !IsCurSchedule( SCHED_XORT_SIDESTEP_LEFT ) && !IsCurSchedule( SCHED_XORT_SIDESTEP_RIGHT ) ) )
	{
		int nSideStep = TestAndSelectSideStepRandomly();
		if ( nSideStep )
			return nSideStep;
	}

#ifdef _MSC_VER
	if ( gpGlobals->curtime > m_fPossesBreakAttempTime )
	{
		float flCooldown = ( m_fPossesBreakCooldownOVerride > 0.001f ) ? m_fPossesBreakCooldownOVerride : sk_xort_possession_break_attempt_cooldown.GetFloat();

		m_fPossesBreakAttempTime = gpGlobals->curtime + flCooldown + RandomFloat( 0, 1 );
#else
	float flCurTime = gpGlobals->curtime;
	if ( flCurTime > m_fPossesBreakAttempTime )
	{
		float flCooldown = ( m_fPossesBreakCooldownOVerride > 0.001f ) ? m_fPossesBreakCooldownOVerride : sk_xort_possession_break_attempt_cooldown.GetFloat();

		m_fPossesBreakAttempTime = flCurTime + flCooldown + RandomFloat( 0, 1 );
#endif

		if ( RandomInt( 0, 100 ) < sk_xort_possession_break_attempt_chance.GetFloat() )
			return SCHED_XORT_POSSESS_TRYING_TO_EXIT;
	}

	int nSlots = sk_xort_zap_attack_slots.GetInt();
	bool bOccupied = OccupyStrategySlotRange( SQUAD_SLOT_XORT_ZAP_ATTACK_1, MIN( SQUAD_SLOT_XORT_ZAP_ATTACK_1 + nSlots - 1, SQUAD_SLOT_XORT_ZAP_ATTACK_10 ) );
	if ( !bOccupied )
		return SCHED_CHASE_ENEMY;

	if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) && RandomInt( 0, 100 ) < 40 )
		return SCHED_XORT_DISPEL_ATTACK_NOFACING;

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
		if ( sk_xort_zap_attack_slots.GetInt() < 1 || bOccupied )
			return SCHED_RANGE_ATTACK1;
	}

	if ( HasCondition( COND_NOT_FACING_ATTACK ) )
		return SCHED_COMBAT_FACE;

	if ( !HasCondition( COND_CAN_RANGE_ATTACK1 ) && !HasCondition( COND_CAN_MELEE_ATTACK1 ) )
	{
		if ( HasCondition( COND_TOO_FAR_TO_ATTACK ) )
			return SCHED_CHASE_ENEMY;

		return SCHED_CHASE_ENEMY;
	}

	if ( !IsCurSchedule( SCHED_CHASE_ENEMY ) && RandomInt( 0, 100 ) < 90 )
		return SCHED_CHASE_ENEMY;

	return SCHED_TAKE_COVER_FROM_ENEMY;
}

CAI_Hint *CNPC_Xort::FindFearNode( float flRadius )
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

void CNPC_Xort::Activate( void )
{
	BaseClass::Activate();

	m_bHasFearNodes = ( FindFearNode( XORT_NODE_SEARCH_RADIUS ) != NULL );
	if ( m_bHasFearNodes )
		DevMsg( "FEAR NODES - FOUND \n" );
	else
		DevMsg( "FEAR NODES - NONE \n" );
}

// The shot itself, from animation event AE_VORTIGAUNT_ZAP_SHOOT. The direction was chosen when the attack started
// (TASK_ANNOUNCE_ATTACK). It turns to where the enemy is now only if that is within sk_xort_zap_cone of both that
// direction and the body, so moving far enough sideways during the charge makes it miss.
void CNPC_Xort::ZapBeam( void )
{
	m_bUnknown137c = false;
	m_flNextZapTime = gpGlobals->curtime + sk_xort_zap_cooldown.GetFloat() * m_flCooldownScale;

	Vector vecForward;
	GetVectors( &vecForward, NULL, NULL );

	Vector vecSrc = GetAbsOrigin() + GetViewOffset();
	Vector vecAim;
	vecAim = m_vShotDirection;

	if ( GetEnemy() && FVisible( GetEnemy(), MASK_BLOCKLOS, NULL ) )
	{
		Vector vecShootDir = GetShootEnemyDir( vecSrc, GetEnemy()->IsPlayer() );
		Vector2D vecShootDir2D = vecShootDir.AsVector2D();
		Vector2DNormalize( vecShootDir2D );
		if ( DotProduct2D( BodyDirection2D().AsVector2D(), vecShootDir2D ) >= sk_xort_zap_cone.GetFloat() &&
			 DotProduct2D( vecShootDir2D, vecAim.AsVector2D() ) >= sk_xort_zap_cone.GetFloat() )
		{
			vecAim = vecShootDir;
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
		CTakeDamageInfo dmgInfo( this, this, sk_xort_dmg_zap.GetFloat() * m_flDamageScale, DMG_SHOCK );
		dmgInfo.SetDamagePosition( tr.endpos );
		dmgInfo.SetDamageForce( 10 * 100 * 12 * vecAim );

		if ( pEntity == UTIL_GetLocalPlayer() )			// singleplayer only
		{
			m_nFearPoints += (int)sk_xort_fp_damage_enemy_with_zap.GetFloat();
		}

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

// Full damage to everyone it hates within 1.5 * sk_xort_dispel_range (288 units), through walls too. The throw
// fades with distance, and is weakest for targets straight to its left or right.
void CNPC_Xort::DispelAttack( void )
{
	EntityMessageBegin( this, true );
		WRITE_BYTE( 2 );
		WRITE_LONG( entindex() );
	MessageEnd();

	m_flNextDispelTime = gpGlobals->curtime + sk_xort_dispel_time.GetFloat() * m_flCooldownScale;

	UTIL_ScreenShake( GetAbsOrigin(), 20.0f, 150.0f, 1.0f, 1250.0f, SHAKE_START );

	CBroadcastRecipientFilter filter;
	te->BeamRingPoint( filter, 0, GetAbsOrigin(),	//origin
		64,			//start radius
		800,		//end radius
		m_nLightningSprite, //texture
		0,			//halo index
		0,			//start frame
		2,			//framerate
		0.1f,		//life
		128,		//width
		0,			//spread
		0,			//amplitude
		255,	//r
		255,	//g
		225,	//b
		32,		//a
		0,		//speed
		FBEAM_FADEOUT
		);

	te->BeamRingPoint( filter, 0, GetAbsOrigin() + Vector( 0, 0, 16 ),	//origin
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
		200,	//a
		0,		//speed
		FBEAM_FADEOUT
		);

	CEffectData data;
	data.m_vOrigin = GetAbsOrigin();
	DispatchEffect( "VortDispel", data );

	CTakeDamageInfo info;
	info.SetAttacker( this );
	info.SetInflictor( this );
	info.SetDamageType( DMG_SONIC );

	CBaseEntity *pEntity;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_xort_dispel_range.GetFloat() * 1.5f, FL_CLIENT | FL_FAKECLIENT | FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		CBaseCombatCharacter *pBCC = NULL;
		if ( pEntity->IsPlayer() || pEntity->IsNPC() )
		{
			pBCC = dynamic_cast< CBaseCombatCharacter * >( pEntity );
			if ( IRelationType( pBCC ) != D_HT )
				continue;
		}

		info.SetDamage( sk_xort_dispel_damage.GetFloat() * m_flDamageScale );

		Vector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();
		float flDist = VectorNormalize( vecDir );

		if ( pEntity->IsPlayer() )
		{
			m_nFearPoints += (int)sk_xort_fp_damage_enemy.GetFloat();
			CalculateExplosiveDamageForce( &info, vecDir, GetAbsOrigin(), 2.5f );
		}
		else if ( pEntity->Classify() != CLASS_MACHINE )
		{
			CalculateExplosiveDamageForce( &info, vecDir, GetAbsOrigin(), 2.5f );
		}

		if ( pBCC )
		{
			Vector vecForward;
			AngleVectors( GetAbsAngles(), &vecForward );

			float flFalloff = 1.0f - flDist / ( sk_xort_dispel_range.GetFloat() * 2 );
			float flForce = sk_xort_dispel_force.GetFloat() * flFalloff;
			flForce *= fabs( DotProduct( vecForward, vecDir ) );

			pBCC->RemoveFlag( FL_ONGROUND );
			pBCC->SetGroundEntity( NULL );

			if ( flForce > 0 && flFalloff > 0 )
			{
				if ( pBCC->IsPlayer() )
				{
					if ( sk_xort_dispel_punch_angle.GetFloat() > 0 )
					{
						QAngle angPunch;
						VectorAngles( -vecDir, angPunch );

						float flPunch = sk_xort_dispel_punch_angle.GetFloat() * flFalloff;
#ifdef _MSC_VER
						pBCC->ViewPunch( QAngle( -flPunch, 0, clamp( TransformAnglesToLocalSpace( angPunch, pEntity->EntityToWorldTransform() ).y, -flPunch, flPunch ) ) );
#else
						QAngle angLocal = TransformAnglesToLocalSpace( angPunch, pEntity->EntityToWorldTransform() );
						angLocal.z = clamp( angLocal.y, -flPunch, flPunch );
						angLocal.x = -flPunch;
						angLocal.y = 0;
						pBCC->ViewPunch( angLocal );
#endif
					}
				}

				vecDir.x *= flForce;
				vecDir.y *= flForce;
				vecDir.z = flFalloff * sk_xort_dispel_forcez.GetFloat();
				pBCC->ApplyAbsVelocityImpulse( vecDir );
			}
		}

		pEntity->TakeDamage( info );
	}
}

// Called by npc_alien_controller and npc_xontroller. Neutral slaves can be taken as well as evil ones.
void CNPC_Xort::SetAlienControllerOwner( const CBaseEntity *pOwner )
{
	if ( m_nXortState == XORT_STATE_POSSESSED || m_hXontrollerOwner.Get() )
		return;

	m_hXontrollerOwner = const_cast<CBaseEntity *>( pOwner );
	ChangeXortState( XORT_STATE_POSSESSED, false );
}

void CNPC_Xort::NotifyAboutAlienControllerOwnerRelease( const CBaseEntity *pOwner )
{
	if ( m_nXortState != XORT_STATE_POSSESSED || m_hXontrollerOwner.Get() != pOwner )
		return;

	m_hXontrollerOwner = NULL;
	ChangeXortState( XORT_STATE_NEUTRAL, false );
}

CNPC_Xort::CBreakGlassFilter::CBreakGlassFilter( Ray_t &ray, CBaseEntity *pOwner, bool bDamageGlass )
{
	m_bDamageGlass = bDamageGlass;
	m_pRay = &ray;
	m_hOwner = pOwner;
}

// Nearest free heal node (info_hint type 1204), or the nearest one in use if all are taken
CAI_Hint *CNPC_Xort::FindHealNode( float flRadius )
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

void CNPC_Xort::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_XORT_DODGE_LEFT:
		SetIdealActivity( (Activity)ACT_VORT_DODGE_LEFT );
		ResetActivity();
		break;

	case TASK_XORT_DODGE_RIGHT:
		SetIdealActivity( (Activity)ACT_VORT_DODGE_RIGHT );
		ResetActivity();
		break;

	case TASK_XORT_CHECK_POSSESS_BREAK:
		{
			if ( RandomInt( 0, 100 ) < sk_xort_possession_break_exit_chance.GetFloat() )	// the struggle animation just ended
			{
				if ( m_hXontrollerOwner.Get() )
				{
					static_cast<CNPC_Xontroller *>( m_hXontrollerOwner.Get() )->ReleasePawn( this );
					ChangeXortState( XORT_STATE_NEUTRAL, false );
				}
			}

			TaskComplete();
		}
		break;

	case TASK_XORT_FIND_FEAR_NODE:
		{
			m_pXortHint = FindFearNode( sk_xort_fear_node_search_rad.GetFloat() );
			if ( m_pXortHint )
			{
				AI_NavGoal_t goal( GOALTYPE_LOCATION, m_pXortHint->GetAbsOrigin(), ACT_RUN );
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

	case TASK_XORT_FIND_HEAL_NODE:
		{
			m_pXortHint = FindHealNode( sk_xort_fear_node_search_rad.GetFloat() );
			if ( m_pXortHint )
			{
				AI_NavGoal_t goal( GOALTYPE_LOCATION, m_pXortHint->GetAbsOrigin(), ACT_RUN );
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

			Vector vecSrc = GetAbsOrigin() + GetViewOffset();
			if ( GetEnemy() && FVisible( GetEnemy(), MASK_BLOCKLOS, NULL ) )
				m_vShotDirection = GetShootEnemyDir( vecSrc, GetEnemy()->IsPlayer() );
			else
				m_vShotDirection = GetActualShootTrajectory( vecSrc );

			Vector2D vecShootDir2D = m_vShotDirection.AsVector2D();
			vecShootDir2D.NormalizeInPlace();
			if ( DotProduct2D( vecShootDir2D, BodyDirection2D().AsVector2D() ) < sk_xort_zap_cone.GetFloat() )
				m_vShotDirection = vecForward;

			TaskComplete();
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

void CNPC_Xort::AliveDeadXortsInRadius( int &nAlive, int &nDead )
{
	nAlive = 0;
	nDead = 0;

	CBaseEntity *pEntity;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_xort_fear_deadalive_detect_rad.GetFloat(), FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		CNPC_Xort *pXort = dynamic_cast< CNPC_Xort * >( pEntity );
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

// Called when an evil one is hurt or first sees an enemy. Tells other npc_xort about the attacker and adds to
// their fear points. flRadius is ignored: it always uses the damage call radius. The loop includes this slave
// itself, so it frightens itself as well.
void CNPC_Xort::IamInDangerCall( CBaseEntity *pAttacker, bool bDamage, bool bEveryone, float flRadius )
{
	Remember( bits_MEMORY_PROVOKED );

	int nRadiusCalled = 0;
	int nSquadCalled = 0;

	if ( pAttacker )
	{
		bool bAttackerIsPlayer = ( pAttacker == UTIL_GetLocalPlayer() );
		Vector vecAttackerPos = pAttacker->GetAbsOrigin();

		if ( bEveryone )
		{
			m_arrHateRelationOverrides[ pAttacker->Classify() ] = true;

			CBaseEntity *pEntity;
			for ( CEntitySphereQuery sphere( GetAbsOrigin(), m_fDamageCallRadius, FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
			{
				CNPC_Xort *pXort = dynamic_cast< CNPC_Xort * >( pEntity );
				if ( !pXort )
					continue;

				if ( pXort->FVisible( this, MASK_BLOCKLOS, NULL ) && pXort->FVisible( pAttacker, MASK_BLOCKLOS, NULL ) )
				{
					if ( bAttackerIsPlayer && m_nXortState == XORT_STATE_NEUTRAL )
						pXort->ChangeXortState( XORT_STATE_EVIL, false );

					pXort->m_arrHateRelationOverrides[ pAttacker->Classify() ] = true;
				}

				pXort->Remember( bits_MEMORY_PROVOKED );
				pXort->UpdateEnemyMemory( pAttacker, vecAttackerPos, NULL );
				pXort->m_nFearPoints += sk_xort_fp_friendly_death_vision.GetInt();	// despite the name, for every call and without needing to see it
				if ( pXort->m_pSquad )
					pXort->m_nFearPoints += sk_xort_fp_squad_mem_death_in_vision.GetInt();

				nRadiusCalled++;
			}
		}

		if ( bDamage && m_pSquad )
		{
			AISquadIter_t iter;
			for ( CAI_BaseNPC *pMember = m_pSquad->GetFirstMember( &iter ); pMember; pMember = m_pSquad->GetNextMember( &iter ) )
			{
				pMember->Remember( bits_MEMORY_PROVOKED );
				pMember->UpdateEnemyMemory( pAttacker, vecAttackerPos, NULL );

				CNPC_Xort *pXort = dynamic_cast< CNPC_Xort * >( pMember );
				if ( !pXort )
					continue;

				pXort->m_nFearPoints += sk_xort_fp_squad_mem_death.GetInt();
				if ( !m_bSquadCalled )
				{
					if ( bAttackerIsPlayer && m_nXortState == XORT_STATE_NEUTRAL )
						pXort->ChangeXortState( XORT_STATE_EVIL, false );

					pXort->m_arrHateRelationOverrides[ pAttacker->Classify() ] = true;
				}

				nSquadCalled++;
			}

			m_bSquadCalled = true;
		}
	}

	char szText[256];
	V_sprintf_safe( szText, "SquadMemberCalled - %d  InRadiusCalled - %d", nRadiusCalled, nSquadCalled );
}

void CNPC_Xort::CallForHelp( CBaseEntity *pAttacker, bool bDamage, bool bEveryone, float flRadius )
{
	IamInDangerCall( pAttacker, bDamage, bEveryone, flRadius );
}

void CNPC_Xort::AlertSound( void )
{
	EmitSound( "NPC_Vortigaunt.Alert" );

	if ( GetEnemy() )
	{
		Vector vecEnemyPos = GetEnemy()->GetAbsOrigin();

		if ( m_nXortState == XORT_STATE_EVIL && !m_bAlertCallDone )
		{
			bool bCallAll = m_nAlertCallEveryone > 0;
			float flRadius = m_fAlertCallRadius;
			CBaseEntity *pEnemy = GetEnemy();
			IamInDangerCall( pEnemy, true, bCallAll, flRadius );
			m_bAlertCallDone = true;
		}
	}
}

// Only runs if it is hit again after the killing blow, so dying doesn't call for help by itself
int CNPC_Xort::OnTakeDamage_Dying( const CTakeDamageInfo &info )
{
	if ( m_nXortState != XORT_STATE_POSSESSED && ( !sk_xort_dumb_mode_enabled.GetBool() || m_nXortState == XORT_STATE_EVIL ) && !m_bDeathCallDone )
	{
		IamInDangerCall( info.GetAttacker(), true, m_nDamageCall_IgnoreRadius > 0, m_fDamageCallRadius );
		m_bDeathCallDone = true;
	}

	return BaseClass::OnTakeDamage_Dying( info );
}

int CNPC_Xort::OnTakeDamage_Dead( const CTakeDamageInfo &info )
{
	if ( m_nXortState != XORT_STATE_POSSESSED && ( !sk_xort_dumb_mode_enabled.GetBool() || m_nXortState == XORT_STATE_EVIL ) && !m_bDeathCallDone )
	{
		IamInDangerCall( info.GetAttacker(), true, m_nDamageCall_IgnoreRadius > 0, m_fDamageCallRadius );
		m_bDeathCallDone = true;
	}

	return BaseClass::OnTakeDamage_Dead( info );
}

AI_BEGIN_CUSTOM_NPC( npc_xort, CNPC_Xort )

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
	DECLARE_ACTIVITY( ACT_IDLE_TO_POSSESSED )
	DECLARE_ACTIVITY( ACT_POSSESSED_IDLE )
	DECLARE_ACTIVITY( ACT_POSSESSED_TO_IDLE )
	DECLARE_ACTIVITY( ACT_VORTIGAUNT_CALL_FOR_HELP )
	DECLARE_ACTIVITY( ACT_VORTIGAUNT_CHATTER )
	DECLARE_ACTIVITY( ACT_IDLE_TO_SCARED )
	DECLARE_ACTIVITY( ACT_SCARED_IDLE )
	DECLARE_ACTIVITY( ACT_SCARED_IDLE_LOOPED )
	DECLARE_ACTIVITY( ACT_SCARED_TO_IDLE )
	DECLARE_ACTIVITY( ACT_VORT_DODGE_LEFT )
	DECLARE_ACTIVITY( ACT_VORT_DODGE_RIGHT )
	DECLARE_ACTIVITY( ACT_TELEPORT_LAND )

	DECLARE_TASK( TASK_XORT_STRAFE_LEFT )
	DECLARE_TASK( TASK_XORT_STRAFE_RIGHT )
	DECLARE_TASK( TASK_XORT_FIND_FEAR_NODE )
	DECLARE_TASK( TASK_XORT_FIND_HEAL_NODE )
	DECLARE_TASK( TASK_XORT_HEALING_IDLE )
	DECLARE_TASK( TASK_XORT_POSSESSED_ENTER )
	DECLARE_TASK( TASK_XORT_POSSESSED_TRY_TO_EXIT )
	DECLARE_TASK( TASK_XORT_POSSESSED_EXIT )
	DECLARE_TASK( TASK_XORT_CALL_FOR_HELP )
	DECLARE_TASK( TASK_XORT_CHECK_SIDESTEP )
	DECLARE_TASK( TASK_XORT_CHECK_POSSESS_BREAK )
	DECLARE_TASK( TASK_XORT_DODGE_LEFT )
	DECLARE_TASK( TASK_XORT_DODGE_RIGHT )

	DECLARE_CONDITION( COND_XORT_SEARCH_FEAR_NODE )
	DECLARE_CONDITION( COND_XORT_CORNERED )
	DECLARE_CONDITION( COND_XORT_FORCE_DISPEL )
	DECLARE_CONDITION( COND_XORT_INTERRUPT_FEAR )
	DECLARE_CONDITION( COND_XORT_INTERRUPT_FEAR_SCRIPTED )
	DECLARE_CONDITION( COND_XORT_INTERRUPT_RUN_TO_HEAL )
	DECLARE_CONDITION( COND_XORT_INTERRUPT_HEALING )
	DECLARE_CONDITION( COND_XORT_CAN_SEARCH_FOR_HEAL )
	DECLARE_CONDITION( COND_XORT_CAN_SIDESTEP )

	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_1 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_2 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_3 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_4 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_5 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_6 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_7 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_8 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_9 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_XORT_ZAP_ATTACK_10 )

	DEFINE_SCHEDULE
	(
		SCHED_XORT_WET_MY_PANTS,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_IDLE_TO_SCARED"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_SCARED_IDLE"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_SCARED_TO_IDLE"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_POSSESS_ENTER,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_IDLE_TO_POSSESSED"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_POSSESS_TRYING_TO_EXIT,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_POSSESSED_IDLE"
		"		TASK_XORT_CHECK_POSSESS_BREAK	0"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_POSSESS_EXIT,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_POSSESSED_TO_IDLE"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_SIDESTEP_LEFT,

		"	Tasks"
		"		TASK_XORT_DODGE_LEFT		0"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_SIDESTEP_RIGHT,

		"	Tasks"
		"		TASK_XORT_DODGE_RIGHT		0"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_RANGE_ATTACK,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_ENEMY					0"
		"		TASK_ANNOUNCE_ATTACK			0"
		"		TASK_RANGE_ATTACK1				0"
		"		TASK_WAIT						0.2"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_STRAFE_LEFT,

		"	Tasks"
		"		TASK_XORT_STRAFE_LEFT			0"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_STRAFE_RIGHT,

		"	Tasks"
		"		TASK_XORT_STRAFE_RIGHT			0"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_TAKE_COVER,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT						0.2"
		"		TASK_FIND_COVER_FROM_ENEMY		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_REMEMBER					MEMORY:INCOVER"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_IDLE"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2       COND_SEE_ENEMY       COND_SEE_PLAYER"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_RUN_TO_FEAR_HINT_NODE_SCRIPTED_LOOPED,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT						0.2"
		"		TASK_XORT_FIND_FEAR_NODE		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_REMEMBER					MEMORY:INCOVER"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_IDLE_TO_SCARED"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_SCARED_IDLE_LOOPED"
		"		TASK_WAIT_INDEFINITE			0"
		"	Interrupts"
		"		COND_XORT_INTERRUPT_FEAR_SCRIPTED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_RUN_TO_FEAR_HINT_NODE_LOOPED,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT						0.2"
		"		TASK_XORT_FIND_FEAR_NODE		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_REMEMBER					MEMORY:INCOVER"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_IDLE_TO_SCARED"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_SCARED_IDLE_LOOPED"
		"		TASK_WAIT_INDEFINITE			0"
		"	Interrupts"
		"		COND_XORT_INTERRUPT_FEAR_SCRIPTED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_RUN_TO_FEAR_HINT_NODE,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT						0.2"
		"		TASK_XORT_FIND_FEAR_NODE		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_REMEMBER					MEMORY:INCOVER"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_IDLE_TO_SCARED"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_SCARED_IDLE"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_SCARED_TO_IDLE"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_XORT_INTERRUPT_FEAR_SCRIPTED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_RUN_TO_HEAL_NODE,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_XORT_FIND_HEAL_NODE		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_REMEMBER					MEMORY:INCOVER"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_IDLE"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_XORT_INTERRUPT_RUN_TO_HEAL"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_STAY_FOR_HEAL,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT						0.2"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_IDLE"
		"		TASK_FACE_ENEMY					0"
		"		TASK_XORT_HEALING_IDLE			0"
		"	Interrupts"
		"		COND_XORT_INTERRUPT_HEALING"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_TAKE_COVER_STRAFE,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_FIND_COVER_FROM_ENEMY		0"
		"		TASK_STRAFE_PATH				0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_REMEMBER					MEMORY:INCOVER"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_IDLE"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2       COND_SEE_ENEMY       COND_SEE_PLAYER"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_DISPEL_ATTACK,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_FACE_ENEMY			0"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_VORTIGAUNT_DISPEL"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_DISPEL_ATTACK_NOFACING,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_VORTIGAUNT_DISPEL"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_CHASE_ENEMY,

		"	Tasks"
		"		TASK_FACE_ENEMY					0"
		"		TASK_STOP_MOVING				0"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_CHASE_ENEMY_FAILED"
		"		TASK_GET_CHASE_PATH_TO_ENEMY	300"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_LOST_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_BETTER_WEAPON_AVAILABLE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_CHASE_ENEMY_STRAFE,

		"	Tasks"
		"		TASK_FACE_ENEMY					0"
		"		TASK_STOP_MOVING				0"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_CHASE_ENEMY_FAILED"
		"		TASK_GET_CHASE_PATH_TO_ENEMY	300"
		"		TASK_STRAFE_PATH				0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_LOST_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_BETTER_WEAPON_AVAILABLE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XORT_TELEPORT,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_TELEPORT_LAND"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

AI_END_CUSTOM_NPC()

#line 576
BEGIN_DATADESC( CNPC_Xort )
	DEFINE_FIELD( m_BodyTargetBone, FIELD_INTEGER ),
	DEFINE_FIELD( m_vShotDirection, FIELD_VECTOR ),
	DEFINE_FIELD( m_nLightningSprite, FIELD_INTEGER ),
	DEFINE_FIELD( m_flNextPainSoundTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_nRunZapSequence, FIELD_INTEGER ),
	DEFINE_FIELD( m_nXortStateInitial, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_nXortState, FIELD_INTEGER, "XortState" ),	// 0 neutral, 1 evil, 2 possessed
	DEFINE_ARRAY( m_arrHateRelationOverrides, FIELD_BOOLEAN, 27 ),
	DEFINE_FIELD( m_hXontrollerOwner, FIELD_EHANDLE ),
	DEFINE_FIELD( m_nFearLevel, FIELD_INTEGER ),		// this and the call fields below are not map keys
	DEFINE_FIELD( m_nFearPoints, FIELD_INTEGER ),
	DEFINE_FIELD( m_nDamageCall_IgnoreRadius, FIELD_INTEGER ),
	DEFINE_FIELD( m_fDamageCallRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_nAlertCallEveryone, FIELD_INTEGER ),
	DEFINE_FIELD( m_fAlertCallRadius, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_szFearNodeGrpName, FIELD_STRING, "FearNodesGroupName" ),
	DEFINE_KEYFIELD( m_szHealNodeGrpName, FIELD_STRING, "HealNodesGroupName" ),
	DEFINE_FIELD( m_fPossesBreakAttempTime, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_fPossesBreakCooldownOVerride, FIELD_FLOAT, "PossesBreakCooldownOVerride" ),	// seconds between tries to break free
	DEFINE_KEYFIELD( m_bPlayTeleportAnimOnSpawn, FIELD_BOOLEAN, "bPlayTeleportAnimOnSpawn" ),
	DEFINE_KEYFIELD( m_bMakeThemStationary, FIELD_BOOLEAN, "bMakeThemStationary" ),	// only stops neutral ones stepping aside for the player
	DEFINE_KEYFIELD( m_bDisableSpells, FIELD_BOOLEAN, "bDisableSpells" ),	// no zap or dispel, unless possessed
	DEFINE_KEYFIELD( m_bCanFindHealingNodes, FIELD_BOOLEAN, "CanUseHealingNodes" ),	// this and the next one do nothing here, only on npc_xortEB
	DEFINE_KEYFIELD( m_bCanFindFearNodes, FIELD_BOOLEAN, "CanUseFearNodes" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "XortEnableHealing", InputEnableHealing ),	// heals until XortDisableHealing, even if it walks away
	DEFINE_INPUTFUNC( FIELD_VOID, "XortDisableHealing", InputDisableHealing ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StartScriptedFearSchedule", InputStartScriptedFearSchedule ),
	DEFINE_INPUTFUNC( FIELD_BOOLEAN, "InduceAfraidFromControllers", InputInduceAfraidFromControllers ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "XortChangeState", InputChangeXortState ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "InputAddFearPoints", InputAddFearPoints ),
	DEFINE_OUTPUT( m_OnKilledByPlayer, "OnKilledByPlayer" ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CNPC_Xort, DT_NPC_Xort )
	SendPropInt( SENDINFO( m_nXortState ) ),
	SendPropEHandle( SENDINFO( m_hXontrollerOwner ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( npc_xort, CNPC_Xort );


#line 2266

bool CNPC_Xort::CreateBehaviors( void )
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_FollowBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CNPC_Xort::CNPC_Xort()
	: m_nXortState( XORT_STATE_EVIL )
{
	m_flNextPainSoundTime = 0;
	m_nFearLevel = 0;
	m_flDistToEnemy = 0;
	m_flUnknown133c = -999.0f;
	m_flUnknown1340 = -999.0f;
	m_flNextDispelTime = 0;
	m_flUnknown1348 = 0;
	m_flUnknown134c = 0;
	m_flNextZapTime = 0;
	m_nDamageCall_IgnoreRadius = -1;
	m_fDamageCallRadius = -1.0f;
	m_flNextDamageCallTime = 0;
	m_nAlertCallEveryone = -1;
	m_fAlertCallRadius = -1.0f;
	m_flUnknown136c = 0;
	m_flCooldownScale = 1.0f;
	m_flDamageScale = 1.0f;
	m_bUnknown137c = false;
	m_flAnimRateScale = 1.0f;
	m_bHealingEnabled = false;
	m_flHealthRegenAccum = 0;
	m_nHealBreakThreshold = 0;
	m_nHealSearchThreshold = -1;
	m_bAfraidOfControllers = false;
	m_bSquadCalled = false;
	m_bHasFearNodes = false;
	m_nFearPoints = 0;
	m_nUnknown1394 = 0;
	m_bAlertCallDone = false;
	m_bDeathCallDone = false;
	m_pXortHint = NULL;
	m_szFearNodeGrpName = NULL_STRING;
	m_szHealNodeGrpName = NULL_STRING;
	m_fPossesBreakAttempTime = 0;
	m_fPossesBreakCooldownOVerride = -1.0f;
	m_bPlayTeleportAnimOnSpawn = false;
	m_bMakeThemStationary = false;
	m_bDisableSpells = false;
	m_bCanFindHealingNodes = true;
	m_bCanFindFearNodes = true;
}

void CNPC_Xort::OnRestore( void )
{
	BaseClass::OnRestore();
}

int CNPC_Xort::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	if ( ( info.GetDamageType() & DMG_SLASH ) && info.GetAttacker() && IRelationType( info.GetAttacker() ) == D_NU )
		return 0;

	if ( info.GetAttacker()->IsPlayer() )
		m_nFearPoints += sk_xort_fp_damage_from_player.GetInt();

	CTakeDamageInfo newInfo = info;
	if ( info.GetDamageType() & DMG_BULLET )
	{
		float flScale;
		if ( info.GetAmmoType() != GetAmmoDef()->Index( "357" ) )
		{
			if ( info.GetDamageType() & DMG_BUCKSHOT )
				flScale = sk_xort_buckshot_dmg_scale.GetFloat();
			else
				flScale = sk_xort_bullet_dmg_scale.GetFloat();
		}
		else
		{
			flScale = sk_xort_357_dmg_scale.GetFloat();
		}

		newInfo.ScaleDamage( flScale );
	}

	int nRet = BaseClass::OnTakeDamage_Alive( newInfo );

	// The threshold does nothing: health / max health is an integer division, 0 for any slave that isn't at full
	// health. With dumb mode off, a neutral slave calls for help on any damage.
	if ( gpGlobals->curtime > m_flNextDamageCallTime &&
		 ( m_nXortState == XORT_STATE_EVIL ||
		   ( !sk_xort_dumb_mode_enabled.GetBool() && (float)( GetHealth() / GetMaxHealth() ) < sk_xort_dmg_call_hp_threshold_for_neutrals.GetFloat() && m_nXortState == XORT_STATE_NEUTRAL ) ) )
	{
		m_flNextDamageCallTime = gpGlobals->curtime + sk_xort_dmg_call_cooldown.GetFloat();
		IamInDangerCall( newInfo.GetAttacker(), true, m_nDamageCall_IgnoreRadius > 0, m_fDamageCallRadius );
	}
	else if ( HasCondition( COND_HEAVY_DAMAGE ) )
	{
		m_flNextDamageCallTime -= fabsf( sk_xort_dmg_call_cooldown.GetFloat() * 0.5f );
	}

	return nRet;
}

void CNPC_Xort::Event_Killed( const CTakeDamageInfo &info )
{
	if ( info.GetAttacker()->IsPlayer() )
		m_OnKilledByPlayer.FireOutput( this, this );

	EntityMessageBegin( this, true );
		WRITE_BYTE( 3 );
		WRITE_LONG( entindex() );
	MessageEnd();

	m_hXontrollerOwner = NULL;

	ChangeXortState( XORT_STATE_NEUTRAL, false );

	BaseClass::Event_Killed( info );
}

void CNPC_Xort::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( nEvent == AE_VORTIGAUNT_CLAW_LEFT || nEvent == AE_VORTIGAUNT_CLAW_RIGHT )
	{
		// This trace already does the damage and TakeDamage() below does it again, so a claw hit costs 40, not 20
		CBaseEntity *pHurt = CheckTraceHullAttack( sk_xort_claw_range.GetFloat(), Vector( -20, -20, -20 ), Vector( 20, 20, 20 ), sk_xort_dmg_claw.GetFloat(), DMG_SLASH );
		if ( pHurt )
		{
			CTakeDamageInfo info( this, this, sk_xort_dmg_claw.GetFloat(), DMG_SLASH );
			CalculateMeleeDamageForce( &info, GetAbsVelocity(), pHurt->GetAbsOrigin() );
			pHurt->TakeDamage( info );

			if ( pHurt->IsPlayer() )
				pHurt->ViewPunch( UTIL_QAngleFromConVar( ( nEvent == AE_VORTIGAUNT_CLAW_LEFT ) ? sk_alien_slave_viewpunch_claw_left : sk_alien_slave_viewpunch_claw_right ) );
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

int CNPC_Xort::TranslateSchedule( int scheduleType )
{
	switch ( scheduleType )
	{
	case SCHED_FAIL:
		if ( m_nXortState != XORT_STATE_NEUTRAL && HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			return SCHED_MELEE_ATTACK1;

		if ( m_nXortState == XORT_STATE_POSSESSED && HasCondition( COND_CAN_RANGE_ATTACK1 ) )
			return SCHED_XORT_RANGE_ATTACK;
		break;

	case SCHED_CHASE_ENEMY_FAILED:
		return SCHED_ESTABLISH_LINE_OF_FIRE;

	case SCHED_RANGE_ATTACK1:
		if ( m_nXortState == XORT_STATE_POSSESSED && HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			return SCHED_MELEE_ATTACK1;

		return SCHED_XORT_RANGE_ATTACK;

	case SCHED_CHASE_ENEMY:
		if ( m_nXortState != XORT_STATE_POSSESSED && m_pSquad && GetEnemy() && FVisible( GetEnemy(), MASK_BLOCKLOS ) )
		{
			float flDist = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() ).Length();
			if ( flDist > 256 )
			{
				if ( !OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, ( m_pSquad->GetVisibleSquadMembers( this ) > 2 ) ) )
					return SCHED_TAKE_COVER_FROM_ENEMY;
			}
		}
		return SCHED_XORT_CHASE_ENEMY;

	case SCHED_COWER:
		return SCHED_TAKE_COVER_FROM_ENEMY;

	case SCHED_STANDOFF:
		return TranslateSchedule( SCHED_CHASE_ENEMY );

	case SCHED_ALERT_STAND:
	case SCHED_TAKE_COVER_FROM_ENEMY:
		return SCHED_XORT_TAKE_COVER;

	case SCHED_MELEE_ATTACK2:
		return SCHED_XORT_DISPEL_ATTACK_NOFACING;
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

Activity CNPC_Xort::NPC_TranslateActivity( Activity eNewActivity )
{
	if ( m_nXortState == XORT_STATE_POSSESSED )
	{
		if ( m_NPCState == NPC_STATE_COMBAT || m_NPCState == NPC_STATE_ALERT )
		{
			switch ( eNewActivity )
			{
			case ACT_IDLE:
				return ACT_IDLE_STIMULATED;
			case ACT_WALK:
				return ACT_WALK_AIM;
			default:
				break;
			}
		}
		if ( m_NPCState == NPC_STATE_IDLE && !IsMoving() )
		{
			return ACT_IDLE_ANGRY;
		}
	}

	return BaseClass::NPC_TranslateActivity( eNewActivity );
}

// Low health sets COND_XORT_CAN_SEARCH_FOR_HEAL even on maps without heal nodes. Enough enemies in dispel range set
// COND_XORT_FORCE_DISPEL, which skips the cooldown.
void CNPC_Xort::GatherConditions( void )
{
	ClearCondition( COND_XORT_INTERRUPT_RUN_TO_HEAL );
	ClearCondition( COND_XORT_INTERRUPT_HEALING );
	ClearCondition( COND_XORT_INTERRUPT_FEAR );
	ClearCondition( COND_XORT_CAN_SEARCH_FOR_HEAL );
	ClearCondition( COND_XORT_CAN_SIDESTEP );

	BaseClass::GatherConditions();

	int nHealth = GetHealth();
	if ( nHealth > m_nHealBreakThreshold || !m_bHealingEnabled )
	{
		SetCondition( COND_XORT_INTERRUPT_HEALING );
		ClearCondition( COND_XORT_SEARCH_FEAR_NODE );

		if ( !m_bHealingEnabled && nHealth < m_nHealSearchThreshold && !IsCurSchedule( SCHED_XORT_RUN_TO_HEAL_NODE ) && !IsCurSchedule( SCHED_XORT_STAY_FOR_HEAL ) && m_nFearLevel > -2 )
			SetCondition( COND_XORT_CAN_SEARCH_FOR_HEAL );
	}

	if ( m_nXortState == XORT_STATE_POSSESSED || m_nFearLevel <= -2 )
	{
		ClearCondition( COND_XORT_SEARCH_FEAR_NODE );
		SetCondition( COND_XORT_INTERRUPT_FEAR );
		SetCondition( COND_XORT_INTERRUPT_RUN_TO_HEAL );

		if ( IsCurSchedule( SCHED_XORT_RUN_TO_FEAR_HINT_NODE_SCRIPTED_LOOPED ) || IsCurSchedule( SCHED_XORT_RUN_TO_FEAR_HINT_NODE_LOOPED ) )
			SetCondition( COND_XORT_INTERRUPT_FEAR_SCRIPTED );
	}
	else if ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) )
	{
		if ( GetEnemy() && IRelationType( GetEnemy() ) == D_HT )
			SetCondition( COND_XORT_INTERRUPT_FEAR );
	}

	if ( GetEnemy() )
	{
		m_flDistToEnemy = EnemyDistance( GetEnemy() );

		if ( !HasCondition( COND_CAN_MELEE_ATTACK2 ) )
		{
			int nEnemies = 0;
			CBaseEntity *pEntity;
			for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_xort_dispel_range.GetFloat(), FL_CLIENT | FL_FAKECLIENT | FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
			{
				Relationship_t *pRel = FindEntityRelationship( pEntity );
				if ( pEntity && ( pRel->disposition == D_HT || pRel->disposition == D_FR ) )
					nEnemies++;
			}

			if ( ( m_nXortState == XORT_STATE_POSSESSED && nEnemies >= sk_xort_dispel_possed_forced_num_enemy_threshold.GetInt() ) ||
				 ( m_nXortState == XORT_STATE_EVIL && nEnemies >= sk_xort_dispel_evil_forced_num_enemy_threshold.GetInt() ) )
			{
				int nHalf = nEnemies / 2;
				if ( !( IsCurSchedule( SCHED_MELEE_ATTACK2 ) || IsCurSchedule( SCHED_XORT_DISPEL_ATTACK ) || IsCurSchedule( SCHED_XORT_DISPEL_ATTACK_NOFACING ) ) ||
					 nHalf >= sk_xort_dispel_evil_forced_num_enemy_threshold.GetInt() )
				{
					SetCondition( COND_XORT_FORCE_DISPEL );
				}
			}
		}
	}

	if ( m_bDisableSpells && m_nXortState != XORT_STATE_POSSESSED )
	{
		ClearCondition( COND_XORT_FORCE_DISPEL );
		ClearCondition( COND_CAN_RANGE_ATTACK1 );
		ClearCondition( COND_CAN_RANGE_ATTACK2 );
		ClearCondition( COND_CAN_MELEE_ATTACK2 );
	}
}

void CNPC_Xort::PrescheduleThink( void )
{
	// Level -2 below -200 points, -1 below -100, 1 above 100, 2 above 200. Points never fade with time.
	if ( m_nFearPoints < 0 )
	{
		if ( m_nFearPoints < sk_xort_level_threshold_brave_2.GetInt() )
		{
			m_nFearLevel = -2;
		}
		else if ( m_nFearPoints < sk_xort_level_threshold_brave_1.GetInt() )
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
		if ( m_nFearPoints > sk_xort_level_threshold_afraid_2.GetInt() )
		{
			m_nFearLevel = 2;
		}
		else if ( m_nFearPoints > sk_xort_level_threshold_afraid_1.GetInt() )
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

int CNPC_Xort::SelectCombatScheduleNeutral( void )
{
	if ( GetEnemy() )
	{
		if ( m_bHasFearNodes && m_bAfraidOfControllers )
		{
			m_failSchedule = SCHED_XORT_TAKE_COVER;
			return SCHED_XORT_RUN_TO_FEAR_HINT_NODE;
		}

		if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) && RandomInt( 0, 100 ) < 50 )
			return SCHED_XORT_RUN_TO_HEAL_NODE;

		if ( ( HasCondition( COND_HEAVY_DAMAGE ) && m_nFearLevel > 1 ) || ( HasCondition( COND_LIGHT_DAMAGE ) && m_nFearLevel >= 2 ) )
		if ( !HasCondition( COND_CAN_MELEE_ATTACK1 ) && RandomInt( 0, 100 ) < 50 )
		{
			m_failSchedule = SCHED_RUN_FROM_ENEMY;
			return SCHED_TAKE_COVER_FROM_ENEMY;
		}
	}

	if ( !m_bMakeThemStationary && HasCondition( COND_GIVE_WAY ) )
		return SCHED_MOVE_AWAY;

	return BaseClass::SelectSchedule();
}

int CNPC_Xort::SelectCombatSchedule( void )
{
	if ( HasCondition( COND_XORT_FORCE_DISPEL ) )
	{
		ClearCondition( COND_XORT_FORCE_DISPEL );
		return SCHED_MELEE_ATTACK2;
	}

	switch ( m_nXortState )
	{
	case XORT_STATE_POSSESSED:
		return SelectCombatScheduleEvilPossessed();

	case XORT_STATE_EVIL:
		if ( m_nFearLevel < 0 )
			return SelectCombatScheduleEvil_Brave();

		if ( m_nFearLevel > 0 )
			return SelectCombatScheduleEvil_Afraid();

		return SelectCombatScheduleEvil();
	}

	return SelectCombatScheduleNeutral();
}

int CNPC_Xort::SelectSchedule( void )
{
	if ( m_bPlayTeleportAnimOnSpawn )
	{
		m_bPlayTeleportAnimOnSpawn = false;
		return SCHED_XORT_TELEPORT;
	}

	// The first slave to get here takes the change and resets the cvar. 3 returns before the reset, so all keep dispelling.
	if ( sk_xort_state_override.GetInt() >= 0 )
	{
		if ( sk_xort_state_override.GetInt() >= XORT_STATE_NEUTRAL && sk_xort_state_override.GetInt() <= XORT_STATE_POSSESSED )
		{
			ChangeXortState( (XORT_STATE_TYPE)sk_xort_state_override.GetInt(), true );
		}
		else if ( sk_xort_state_override.GetInt() == XORT_STATE_DISPEL )
		{
			return SCHED_MELEE_ATTACK2;
		}

		sk_xort_state_override.SetValue( -1 );

		if ( m_nXortState != XORT_STATE_POSSESSED )
			m_hXontrollerOwner = NULL;
	}

	if ( m_NPCState == NPC_STATE_COMBAT )
		return SelectCombatSchedule();

	if ( m_bHasFearNodes && m_bAfraidOfControllers && m_nFearLevel > -2 )
	{
		m_failSchedule = SCHED_XORT_TAKE_COVER;
		return SCHED_XORT_RUN_TO_FEAR_HINT_NODE_LOOPED;
	}

	if ( HasCondition( COND_XORT_CAN_SEARCH_FOR_HEAL ) )
		return SCHED_XORT_RUN_TO_HEAL_NODE;

	if ( m_nXortState == XORT_STATE_NEUTRAL )
	{
		if ( HasCondition( COND_XORT_SEARCH_FEAR_NODE ) && !HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		{
			m_failSchedule = SCHED_CHASE_ENEMY;
			return SCHED_TAKE_COVER_FROM_ENEMY;
		}

		if ( !m_bMakeThemStationary && HasCondition( COND_GIVE_WAY ) )
			return SCHED_MOVE_AWAY;
	}

	BehaviorSelectSchedule();
	return BaseClass::SelectSchedule();
}

void CNPC_Xort::OnScheduleChange( void )
{
	StopLoopingSounds();

	BaseClass::OnScheduleChange();
}

int CNPC_Xort::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
{
	int nSchedule = BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );

	if ( GetEnemy() && m_nXortState != XORT_STATE_NEUTRAL )
	{
		if ( failedSchedule == SCHED_BACK_AWAY_FROM_ENEMY || failedSchedule == SCHED_TAKE_COVER_FROM_ENEMY || failedSchedule == SCHED_XORT_TAKE_COVER )
		{
			if ( m_nFearLevel >= 2 )
				return SCHED_XORT_WET_MY_PANTS;

			if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
				return SCHED_MELEE_ATTACK1;

			if ( ( m_nFearLevel >= 1 && RandomInt( 0, 100 ) < 40 ) || ( m_nFearLevel >= 2 && RandomInt( 0, 100 ) < 70 ) )
			{
				if ( !m_bHasFearNodes )
					return SCHED_XORT_WET_MY_PANTS;

				m_failSchedule = SCHED_XORT_WET_MY_PANTS;
				return SCHED_XORT_RUN_TO_FEAR_HINT_NODE;
			}

			// The clamp gives at least 1, so this is never less than twice the cvar: 100 with the default of 50
			int nDispelChance = (int)( sk_xort_cornered_force_dispel_chance.GetInt() + sk_xort_cornered_force_dispel_chance.GetInt() * ( clamp<int>( +m_nFearLevel, -3, -1 ) * -1.0 ) );

			if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) && m_flDistToEnemy < sk_xort_dispel_range.GetFloat() )
			{
				if ( m_nFearLevel <= -2 || RandomInt( 0, 100 ) < nDispelChance )
					return SCHED_MELEE_ATTACK2;
			}

			if ( GetSenses()->CanSeeEntity( GetEnemy() ) )
			{
				if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
				{
					if ( m_nXortState == XORT_STATE_POSSESSED || m_nFearLevel < -1 )
						return SCHED_XORT_RANGE_ATTACK;
				}
			}

			if ( m_nFearLevel >= 1 )
			{
				if ( RandomInt( 0, 100 ) < 51 )
					return SCHED_RUN_FROM_ENEMY;

				return SCHED_XORT_WET_MY_PANTS;
			}
		}

		if ( failedSchedule == SCHED_CHASE_ENEMY )
		{
			if ( GetSenses()->CanSeeEntity( GetEnemy() ) && HasCondition( COND_CAN_RANGE_ATTACK1 ) && m_nXortState == XORT_STATE_POSSESSED )
				return SCHED_XORT_RANGE_ATTACK;
		}
	}

	if ( nSchedule != SCHED_FAIL )
	{
		m_failSchedule = -1;
		return nSchedule;
	}

	return SCHED_FAIL;
}

bool CNPC_Xort::IsInterruptable( void )
{
	if ( IsCurSchedule( SCHED_XORT_RANGE_ATTACK ) )
		return false;

	return BaseClass::IsInterruptable();
}

// IsCurSchedule() compares with the schedule before TranslateSchedule(), which for a normal zap is
// SCHED_RANGE_ATTACK1. So the first test here and in IsInterruptable() doesn't protect a normal zap.
bool CNPC_Xort::CanFlinch( void )
{
	if ( IsCurSchedule( SCHED_XORT_RANGE_ATTACK ) || IsCurSchedule( SCHED_MELEE_ATTACK1 ) || IsCurSchedule( SCHED_MELEE_ATTACK2 ) || m_nXortState == XORT_STATE_POSSESSED )
		return false;

	return BaseClass::CanFlinch();
}

//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "soundenvelope.h"
#include "ai_basenpc.h"
#include "ai_squadslot.h"
#include "ai_hint.h"
#include "ai_localnavigator.h"
#include "ai_memory.h"
#include "ai_moveprobe.h"
#include "npcevent.h"
#include "IEffects.h"
#include "ndebugoverlay.h"
#include "soundent.h"
#include "ai_squad.h"
#include "ai_network.h"
#include "ai_pathfinder.h"
#include "ai_navigator.h"
#include "ai_senses.h"
#include "iservervehicle.h"
#include "player_pickup.h"
#include "decals.h"
#include "te_effect_dispatch.h"
#include "particle_system.h"
#include "achievementmgr.h"
#include "baseachievement.h"
#include "Sprite.h"
#include "physics_prop_ragdoll.h"
#include "bms_basedetenator.h"
#include "hl2_shareddefs.h"
#include "npc_gonarcMortar.h"
#include "shot_manipulator.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#define	SF_GONARCH_SERVERSIDE_RAGDOLL	( 1 << 16 )
#define SF_GONARCH_INSIDE_FOOTSTEPS	( 1 << 17 )
#define	MIN_BLAST_DAMAGE		25.0f
#define MIN_CRUSH_DAMAGE		20.0f
extern const char *DetenatorIDToClassname( int iDetonatorID );

inline void TraceHull_SkipPhysics( const Vector &vecAbsStart, const Vector &vecAbsEnd, const Vector &hullMin, 
					 const Vector &hullMax,	unsigned int mask, const CBaseEntity *ignore, 
					 int collisionGroup, trace_t *ptr, float minMass );

ConVar g_Gonarch_hemorrhage( "g_Gonarch_hemorrhage", "1", 0, "If 1, guard will emit a bleeding particle effect when wounded." );
ConVar sk_gonarch_health( "sk_gonarch_health", "1500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_health2( "sk_gonarch_health2", "999999", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_health3( "sk_gonarch_health3", "2500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_health_custom_ai( "sk_gonarch_health_custom_ai", "3000", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gonarch_slap( "dev_gonarch_slap", "-1", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_touchkill_radius( "sk_gonarch_touchkill_radius", "256", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_dmg_scale_blast( "sk_gonarch_dmg_scale_blast", "1", FCVAR_GAMEDLL );
ConVar sk_gonarch_shove_pitfall_time_threshold( "sk_gonarch_shove_pitfall_time_threshold", "3", FCVAR_GAMEDLL );
ConVar sk_gonarch_throw_mass_min( "sk_gonarch_throw_mass_min", "8", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_throw_mass_max( "sk_gonarch_throw_mass_max", "2500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar g_debug_gonarch( "g_debug_gonarch", "0", FCVAR_GAMEDLL );
ConVar sk_gonarch_dmg_charge( "sk_gonarch_dmg_charge", "50", FCVAR_GAMEDLL );
ConVar sk_gonarch_dmg_shove( "sk_gonarch_dmg_shove", "40", FCVAR_GAMEDLL );
ConVar sk_gonarch_dmg_shove_mapB_chase( "sk_gonarch_dmg_shove_mapB_chase", "64", FCVAR_GAMEDLL );
ConVar sk_gonarch_dmg_shove_mapC_chase( "sk_gonarch_dmg_shove_mapC_chase", "64", FCVAR_GAMEDLL );
ConVar sk_gonarch_dmg_shove_mapa_caves_chase( "sk_gonarch_dmg_shove_mapa_caves_chase", "64", FCVAR_GAMEDLL );
ConVar sk_gonarch_spherical_viewcone( "sk_gonarch_spherical_viewcone", "1", FCVAR_GAMEDLL );
ConVar sk_gonarch_hp_tracker_time( "sk_gonarch_hp_tracker_time", "3", FCVAR_GAMEDLL );
ConVar sk_gonarch_hp_tracker_threashold( "sk_gonarch_hp_tracker_threashold", "50", FCVAR_GAMEDLL );
ConVar sk_gonarch_hp_tracker_interrupt_chance( "sk_gonarch_hp_tracker_interrupt_chance", "90", FCVAR_GAMEDLL );
ConVar sk_gonarch_hp_tracker_interrupt_chance_fa( "sk_gonarch_hp_tracker_interrupt_chance_fa", "80", FCVAR_GAMEDLL );
ConVar sk_gonarch_spit_range_min( "sk_gonarch_spit_range_min", "400", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_range_min_fa( "sk_gonarch_spit_range_min_fa", "400", FCVAR_GAMEDLL|FCVAR_CHEAT, "Final Arena" );
ConVar sk_gonarch_spit_range_max( "sk_gonarch_spit_range_max", "9999", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_count( "sk_gonarch_spit_count", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_dmg( "sk_gonarch_spit_dmg", "100", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_blast_radius( "sk_gonarch_spit_blast_radius", "600", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_height( "sk_gonarch_spit_height", "125", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_height_insta_quickers( "sk_gonarch_spit_height_insta_quickers", "80", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_multi_bomb_target_scale( "sk_gonarch_spit_multi_bomb_target_scale", "350", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_multi_bomb_target_scale_acid( "sk_gonarch_spit_multi_bomb_target_scale_acid", "200", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_bomb_explode_delay( "sk_gonarch_spit_bomb_explode_delay", "2", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_acid_bomb_explode_delay( "sk_gonarch_spit_acid_bomb_explode_delay", "10", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_acid_bomb_damage( "sk_gonarch_spit_acid_bomb_damage", "500", FCVAR_GAMEDLL|FCVAR_CHEAT, "Damage per sec" );
ConVar sk_gonarch_spit_acid_bomb_radius( "sk_gonarch_spit_acid_bomb_radius", "150", FCVAR_GAMEDLL|FCVAR_CHEAT, "radius" );
ConVar sk_gonarch_spit_prediction_time_fa( "sk_gonarch_spit_prediction_time_fa", "0.2", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_spit_prediction_time_fa3( "sk_gonarch_spit_prediction_time_fa3", "0.4", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspit_count( "sk_gonarch_ballspit_count", "9", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspit_range_min( "sk_gonarch_ballspit_range_min", "500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspit_range_max( "sk_gonarch_ballspit_range_max", "9999", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspit_range_min_fa( "sk_gonarch_ballspit_range_min_fa", "290", FCVAR_GAMEDLL|FCVAR_CHEAT, "Final Arena" );
ConVar sk_gonarch_ballspit_range_max_fa( "sk_gonarch_ballspit_range_max_fa", "9999", FCVAR_GAMEDLL|FCVAR_CHEAT, "Final Arena" );
ConVar sk_gonarch_ballspit_speed( "sk_gonarch_ballspit_speed", "2000", 0 );
ConVar sk_gonarch_ballspit_cone_long_range( "sk_gonarch_ballspit_cone_long_range", "5 5", FCVAR_GAMEDLL|FCVAR_CHEAT|0x8000000 );
ConVar sk_gonarch_ballspit_cone_close_range( "sk_gonarch_ballspit_cone_close_range", "8 6", FCVAR_GAMEDLL|FCVAR_CHEAT|0x8000000 );
ConVar sk_gonarch_ballspit_cone_change_dist( "sk_gonarch_ballspit_cone_change_dist", "1200", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspit_prediction( "sk_gonarch_ballspit_prediction", "0", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspit_prediction_chance( "sk_gonarch_ballspit_prediction_chance", "30", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspit_prediction_time( "sk_gonarch_ballspit_prediction_time", "1.5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspitwave_dmg( "sk_gonarch_ballspitwave_dmg", "20", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspitwave_count( "sk_gonarch_ballspitwave_count", "20", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspitwave_range_min( "sk_gonarch_ballspitwave_range_min", "800", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspitwave_range_max( "sk_gonarch_ballspitwave_range_max", "9999", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_ballspitwave_range_min_fa( "sk_gonarch_ballspitwave_range_min_fa", "800", FCVAR_GAMEDLL|FCVAR_CHEAT, "Final Arena" );
ConVar sk_gonarch_ballspitwave_range_max_fa( "sk_gonarch_ballspitwave_range_max_fa", "9999", FCVAR_GAMEDLL|FCVAR_CHEAT, "Final Arena" );
ConVar sk_gonarch_ballspitwave_speed( "sk_gonarch_ballspitwave_speed", "2000", 0 );
ConVar sk_gonarch_ballwave_cone_long_range( "sk_gonarch_ballwave_cone_long_range", "16 1", FCVAR_GAMEDLL|FCVAR_CHEAT|0x8000000 );
ConVar sk_gonarch_ballwave_cone_close_range( "sk_gonarch_ballwave_cone_close_range", "24 1", FCVAR_GAMEDLL|FCVAR_CHEAT|0x8000000 );
ConVar sk_gonarch_ballwave_cone_change_dist( "sk_gonarch_ballwave_cone_change_dist", "2500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_shockwave_range( "sk_gonarch_shockwave_range", "700", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_shockwave_range_fa( "sk_gonarch_shockwave_range_fa", "700", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_shockwave_range_mapb_chase( "sk_gonarch_shockwave_range_mapb_chase", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_shockwave_range_mapc_chase( "sk_gonarch_shockwave_range_mapc_chase", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_flinch_cooldown( "sk_gonarch_flinch_cooldown", "10", FCVAR_GAMEDLL );
ConVar sk_gonarch_flinch_quick_cooldown( "sk_gonarch_flinch_quick_cooldown", "4", FCVAR_GAMEDLL );
ConVar sk_gonarch_flinch_cooldown_chase( "sk_gonarch_flinch_cooldown_chase", "4", FCVAR_GAMEDLL );
ConVar sk_gonarch_viewpunch_charge( "sk_gonarch_viewpunch_charge", "0", 0 );
ConVar sk_gonarch_viewpunch_shove( "sk_gonarch_viewpunch_shove", "0", 0 );
ConVar sk_gonarch_viewpunch_shove_nerfed( "sk_gonarch_viewpunch_shove_nerfed", "0", 0 );
ConVar sk_gonarch_armoured_area_dmg_scale( "sk_gonarch_armoured_area_dmg_scale", "0.1", FCVAR_GAMEDLL );
ConVar dev_gonarch_State( "dev_gonarch_State", "-1", FCVAR_GAMEDLL|FCVAR_CHEAT, " 0.Idle 1.Intro 2.Phase1_MapA 3.Phase2_ChaseMap 4.Final_Arena 5.Not_USed 6:Custom AI (For Modders) 7.Ball_SPIT 8.BALL_WAVE 9.Summon 10.Chase 11.Mortar 12.Charge 13.SHOCK_WAVE 14.Physx 15.Physx2 16.MortarSpam 17: IDLE_FOREVER  18: GONARCHSTATE_MAPB_CLIFF   19: Final_Arena_3\t20: Mortar_ACID   21: CrystalCave_MapC 22: Chase_MapC 23: GonA_Run_To_Cave    - More states will be added as needed " );
ConVar dev_gonarch_force_god_mode( "dev_gonarch_force_god_mode", "-1", FCVAR_GAMEDLL|FCVAR_CHEAT, "-1: ConvarOFF 0: Disable GodMode 1: Enable GodMode" );
ConVar dev_gonarch_healing_island_state( "dev_gonarch_healing_island_state", "-1", FCVAR_GAMEDLL|FCVAR_CHEAT, "-1: ConvarOFF 0: Disable HealPool 1: Enable HealPool Island" );
ConVar dev_gonarch_healing_island_run_away_time( "dev_gonarch_healing_island_run_away_time", "20", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gonarch_healing_island_run_away_damage_count( "dev_gonarch_healing_island_run_away_damage_count", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_special_mode_charge_cooldown( "sk_gonarch_special_mode_charge_cooldown", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_special_mode_spit_cooldown( "sk_gonarch_special_mode_spit_cooldown", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_special_mode_ballspit_cooldown( "sk_gonarch_special_mode_ballspit_cooldown", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_gonarch_special_mode_ballwave_cooldown( "sk_gonarch_special_mode_ballwave_cooldown", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gon_bebcrab_drop_offset( "dev_gon_bebcrab_drop_offset", "10", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_zone1( "dev_gn_zone1", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_zone2( "dev_gn_zone2", "600", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_zone3( "dev_gn_zone3", "1000", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_zone4( "dev_gn_zone4", "1500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_fa_zone1( "dev_gn_fa_zone1", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_fa_zone2( "dev_gn_fa_zone2", "600", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_fa_zone3( "dev_gn_fa_zone3", "900", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_fa_zone4( "dev_gn_fa_zone4", "1300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Summon( "dev_gn_cd_Summon", "0", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Summon_minCD( "dev_gn_cd_Summon_minCD", "8", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Summon_minCD_mapA_caves( "dev_gn_cd_Summon_minCD_mapA_caves", "6", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Summon_minCD_fa( "dev_gn_cd_Summon_minCD_fa", "6", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Summon_minCD_fa3( "dev_gn_cd_Summon_minCD_fa3", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Summon_fa( "dev_gn_cd_Summon_fa", "0", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Summon_fa3( "dev_gn_cd_Summon_fa3", "0", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Spit_minCD( "dev_gn_cd_Spit_minCD", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Spit_minCD_mapc_cave( "dev_gn_cd_Spit_minCD_mapc_cave", "2", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Spit_minCD_fa( "dev_gn_cd_Spit_minCD_fa", "4", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Spit_minCD_fa3( "dev_gn_cd_Spit_minCD_fa3", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Spit( "dev_gn_cd_Spit", "25", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Spit_mapb_cliff( "dev_gn_cd_Spit_mapb_cliff", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Spit_fa( "dev_gn_cd_Spit_fa", "30", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Spit_fa3( "dev_gn_cd_Spit_fa3", "20", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Charge_min( "dev_gn_cd_Charge_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Charge_minCD_fa( "dev_gn_cd_Charge_minCD_fa", "4", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Charge( "dev_gn_cd_Charge", "45", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Charge_fa( "dev_gn_cd_Charge_fa", "30", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_BallSpit_minCD( "dev_gn_cd_BallSpit_minCD", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_BallSpit( "dev_gn_cd_BallSpit", "60", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_BallSpitWave_minCD( "dev_gn_cd_BallSpitWave_minCD", "4", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_BallSpitWave_minCD_fa( "dev_gn_cd_BallSpitWave_minCD_fa", "6", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_BallSpitWave( "dev_gn_cd_BallSpitWave", "80", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_PhysAttack_minCD( "dev_gn_cd_PhysAttack_minCD", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_PhysAttack_minCD_fa( "dev_gn_cd_PhysAttack_minCD_fa", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_PhysAttack( "dev_gn_cd_PhysAttack", "30", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_ShockWave( "dev_gn_cd_ShockWave", "20", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_ShockWave_minCD_fa( "dev_gn_cd_ShockWave_minCD_fa", "4", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_ShockWave_minCD_mapCChase( "dev_gn_cd_ShockWave_minCD_mapCChase", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cd_Chase_min_fa( "dev_gn_cd_Chase_min_fa", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_Summon( "dev_gn_cnt_Summon", "0", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_Spit( "dev_gn_cnt_Spit", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_Spit_mapb_cliff( "dev_gn_cnt_Spit_mapb_cliff", "2", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_Spit_fa( "dev_gn_cnt_Spit_fa", "4", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_Spit_fa3( "dev_gn_cnt_Spit_fa3", "4", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_Charge( "dev_gn_cnt_Charge", "2", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_Charge_fa( "dev_gn_cnt_Charge_fa", "2", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_BallSpit( "dev_gn_cnt_BallSpit", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_BallSpit_fa( "dev_gn_cnt_BallSpit_fa", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_BallSpitWave( "dev_gn_cnt_BallSpitWave", "9", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_BallSpitWave_fa( "dev_gn_cnt_BallSpitWave_fa", "9", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_PhysAttack( "dev_gn_cnt_PhysAttack", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_cnt_ShockWave( "dev_gn_cnt_ShockWave", "2", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_SummonUn( "dev_gnwt_SummonUn", "250", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_SpitUn( "dev_gnwt_SpitUn", "400", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_BallspitUn( "dev_gnwt_BallspitUn", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_ChaseTol( "dev_gnwt_ChaseTol", "200", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_PhysAttackUn( "dev_gnwt_PhysAttackUn", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_Roar( "dev_gnwt_Roar", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_Cover( "dev_gnwt_Cover", "350", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_PatrolUn( "dev_gnwt_PatrolUn", "400", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_PhysAttackOcc( "dev_gnwt_PhysAttackOcc", "800", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_Patrol( "dev_gnwt_Patrol", "100", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_Summon( "dev_gnwt_Summon", "250", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_Spit( "dev_gnwt_Spit", "500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_Ballspit( "dev_gnwt_Ballspit", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_BallspitWave( "dev_gnwt_BallspitWave", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_Charge( "dev_gnwt_Charge", "420", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_Chase( "dev_gnwt_Chase", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_PhysAttack( "dev_gnwt_PhysAttack", "275", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_PhysAttack_InChase_mapA( "dev_gnwt_PhysAttack_InChase_mapA", "40", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_PhysAttack_InChase_1K_mapA( "dev_gnwt_PhysAttack_InChase_1K_mapA", "50", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_PhysAttack_InChase_1k( "dev_gnwt_PhysAttack_InChase_1k", "50", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_PhysAttack_InChase( "dev_gnwt_PhysAttack_InChase", "50", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_ShockWave( "dev_gnwt_ShockWave", "500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_Patrol_Chase( "dev_gnwt_Patrol_Chase", "500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_SummonUn( "dev_gnwt_fa_SummonUn", "500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_SpitUn( "dev_gnwt_fa_SpitUn", "400", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_BallspitUn( "dev_gnwt_fa_BallspitUn", "250", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_ChaseTol( "dev_gnwt_fa_ChaseTol", "600", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_PhysAttackUn( "dev_gnwt_fa_PhysAttackUn", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Roar( "dev_gnwt_fa_Roar", "300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Cover( "dev_gnwt_fa_Cover", "600", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_PatrolUn( "dev_gnwt_fa_PatrolUn", "500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_PhysAttackOcc( "dev_gnwt_fa_PhysAttackOcc", "400", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Patrol( "dev_gnwt_fa_Patrol", "100", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Summon( "dev_gnwt_fa_Summon", "200", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Spit( "dev_gnwt_fa_Spit", "500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Ballspit( "dev_gnwt_fa_Ballspit", "550", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_BallspitWave( "dev_gnwt_fa_BallspitWave", "400", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Charge( "dev_gnwt_fa_Charge", "500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Chase( "dev_gnwt_fa_Chase", "600", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Chase_2ndhalf( "dev_gnwt_fa_Chase_2ndhalf", "1200", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_PhysAttack( "dev_gnwt_fa_PhysAttack", "640", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_ShockWave( "dev_gnwt_fa_ShockWave", "350", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_PhysAttack_InChase_fa( "dev_gnwt_PhysAttack_InChase_fa", "30", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa_Patrol_Chase( "dev_gnwt_fa_Patrol_Chase", "500", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa3_Patrol( "dev_gnwt_fa3_Patrol", "1000", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa3_Summon( "dev_gnwt_fa3_Summon", "200", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa3_Spit( "dev_gnwt_fa3_Spit", "350", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gnwt_fa3_Chase( "dev_gnwt_fa3_Chase", "50", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_max_livecrabs( "dev_gn_max_livecrabs", "30", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_max_livecrabs_fa( "dev_gn_max_livecrabs_fa", "30", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_max_livecrabs_fa3( "dev_gn_max_livecrabs_fa3", "15", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_max_livecrabs_fa3_death_Seq( "dev_gn_max_livecrabs_fa3_death_Seq", "15", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_hplost_time( "dev_gn_hplost_time", "5", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_fc_max( "dev_gn_fc_max", "30", FCVAR_GAMEDLL|FCVAR_CHEAT, "", true, 0.0f, true, 9000.0f );
ConVar dev_gn_fc_min( "dev_gn_fc_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, "", true, 0.0f, true, 9000.0f );
ConVar dev_gn_fc_time_befor_next_attack( "dev_gn_fc_time_befor_next_attack", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, "", true, 0.0f, true, 9000.0f );
ConVar dev_gn_healing_forced_cove_time( "dev_gn_healing_forced_cover_time", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_mapA_min_chase_time( "dev_gn_mapA_min_chase_time", "3", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_mapA_force_attack_dist( "dev_gn_mapA_force_attack_dist", "600", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_gn_mapA_force_attack_dist_max( "dev_gn_mapA_force_attack_dist_max", "1000", FCVAR_GAMEDLL|FCVAR_CHEAT );

int g_interactionGonarchFoundPhysicsObject;
int g_interactionGonarchShovedPhysicsObject;
static int ACT_GONARCH_SEARCH;
static int ACT_GONARCH_PEEK_FLINCH;
static int ACT_GONARCH_PEEK_ENTER;
static int ACT_GONARCH_PEEK_EXIT;
static int ACT_GONARCH_PEEK1;
static int ACT_GONARCH_PEEK_SIGHTED;
static int ACT_GONARCH_CHARGE_START;
static int ACT_GONARCH_CHARGE_START_QUICK;
static int ACT_GONARCH_CHARGE_CANCEL;
static int ACT_GONARCH_CHARGE_CANCEL_QUICK;
static int ACT_GONARCH_CHARGE_RUN;
static int ACT_GONARCH_CHARGE_CRASH;
static int ACT_GONARCH_CHARGE_CRASH_QUICK;
static int ACT_GONARCH_CHARGE_STOP;
static int ACT_GONARCH_CHARGE_HIT;
static int ACT_GONARCH_CHARGE_ANTICIPATION;
static int ACT_GONARCH_SHOVE_PHYSOBJECT;
static int ACT_GONARCH_FLINCH_LIGHT;
static int ACT_GONARCH_ROAR;
static int ACT_GONARCH_ROAR_QUICK;
static int ACT_GONARCH_RUN_HURT;
static int ACT_GONARCH_PHYSHIT_FR;
static int ACT_GONARCH_PHYSHIT_FL;
static int ACT_GONARCH_PHYSHIT_RR;
static int ACT_GONARCH_PHYSHIT_RL;
static int ACT_GONARCH_PHYSHIT_FR_QUICK;
static int ACT_GONARCH_PHYSHIT_FL_QUICK;
static int ACT_GONARCH_PHYSHIT_RR_QUICK;
static int ACT_GONARCH_PHYSHIT_RL_QUICK;
static int ACT_GONARCH_SPIT_MORTAR;
static int ACT_GONARCH_SPIT_BALLSACK;
static int ACT_GONARCH_SPIT_BALLSACK_WAVE;
static int ACT_GONARCH_SPIT_MORTAR_RAPID;
static int ACT_GONARCH_RANGE_ENTER;
static int ACT_GONARCH_RANGE_SPIT;
static int ACT_GONARCH_RANGE_EXIT;
static int ACT_GONARCH_SPIT_BALLSACK_GESTURE;
static int ACT_GONARCH_SPIT_BALLSACK_WAVE_GESTURE;
static int ACT_GONARCH_BEBCRAB_SPAWN;
static int ACT_GONARCH_BEBCRAB_SPAWN_DROP;
static int ACT_GONARCH_TAUNT;
static int ACT_GONARCH_TAUNT_QUICK;
static int ACT_GONARCH_DANCE;
static int ACT_GONARCH_TAUNT_ON_DEATH;
static int ACT_GONARCH_TEABAG_ON_DEATH;
static int ACT_GONARCH_RANGE_IDLE;
static int ACT_GONARCH_SHOCKWAVE;
static int ACT_IDLE_NOLOOP;
static int AE_GONARCH_CHARGE_HIT;
static int AE_GONARCH_SHOVE_PHYSOBJECT;
static int AE_GONARCH_SHOVE;
static int AE_GONARCH_FOOTSTEP_LIGHT;
static int AE_GONARCH_FOOTSTEP_HEAVY;
static int AE_GONARCH_CHARGE_EARLYOUT;
static int AE_GONARCH_VOICE_GROWL;
static int AE_GONARCH_VOICE_BARK;
static int AE_GONARCH_VOICE_PAIN;
static int AE_GONARCH_VOICE_SQUEEZE;
static int AE_GONARCH_VOICE_SCRATCH;
static int AE_GONARCH_VOICE_GRUNT;
static int AE_GONARCH_VOICE_ROAR;
static int AE_GONARCH_SPIT_MORTAR;
static int AE_GONARCH_SPIT_MORTAR_2;
static int AE_GONARCH_SPIT_MORTAR_3;
static int AE_GONARCH_SPIT_BALLSACK;
static int AE_GONARCH_SPIT_BALLSACK_WAVE;
static int AE_GONARCH_BEBCRAB_SPAWN;
static int AE_GONARCH_BEBCRAB_SPAWN_0;
static int AE_GONARCH_BEBCRAB_SPAWN_2;
static int AE_GONARCH_BEBCRAB_SPAWN_DROP;
static int AE_GONARCH_SHOCKWAVE;
static int AE_GONARCH_SPIT_MORTAR_PRE;
static int AE_GONARCH_SCREENSHAKE;
static int AE_GONARCH_SCREENSHAKE_DYNAMIC;

enum
{
	SQUAD_SLOT_GONARCH_CHARGE = LAST_SHARED_SQUADSLOT,	// 8
};

enum
{
	TAsk_GONARCH_CHARGE = LAST_SHARED_TASK,	// 150
	TAsk_GONARCH_CHARGE_QUICK,	// 151
	TAsk_GONARCH_GET_PATH_TO_PHYSOBJECT,	// 152
	TAsk_GONARCH_SHOVE_PHYSOBJECT,	// 153
	TAsk_GONARCH_SUMMON,	// 154
	TAsk_GONARCH_SET_FLINCH_ACTIVITY,	// 155
	TAsk_GONARCH_SET_FLINCH_ACTIVITY_QUICK,	// 156
	TAsk_GONARCH_GET_PATH_TO_CHARGE_POSITION,	// 157
	TAsk_GONARCH_GET_PATH_TO_NEAREST_NODE,	// 158
	TAsk_GONARCH_GET_CHASE_PATH_ENEMY_TOLERANCE,	// 159
	TAsk_GONARCH_OPPORTUNITY_THROW,	// 160
	TAsk_GONARCH_FIND_PHYSOBJECT,	// 161
	TAsk_GONARCH_ENTER_GOD_MODE,	// 162
	TAsk_GONARCH_LEAVE_GOD_MODE,	// 163
	TAsk_GONARCH_SHOCK_WAVE,	// 164
	TAsk_GONARCH_SIDESTEP_BALLSPIT,	// 165
	TAsk_GONARCH_GESTURE_ADD,	// 166
	TAsk_GONARCH_GESTURE_ADD_WAIT,	// 167
	TAsk_GONARCH_GET_PATH_TO_TAUNTNODE,	// 168
	TAsk_GONARCH_GET_PATH_TO_TEABAG_POS,	// 169
	TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_ENABLE,	// 170
	TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE,	// 171
	TAsk_GONARCH_GET_PATH_TO_Chase_TARGET,	// 172
	TAsk_GONARCH_CLEAR_Chase_TARGET,	// 173
	TAsk_GONARCH_CALCULATE_MORTAR_FRACTAL_TARGETS,	// 174
	TAsk_GONARCH_FIND_COVER_HINT_NODE,	// 175
	TAsk_GONARCH_START_TIMED_COVER,	// 176
	TAsk_GONARCH_WAIT_TIMED_COVER,	// 177
	TAsk_GONARCH_GET_PATH_TO_ATTACK_NODES,	// 178
	TAsk_GONARCH_RESET_DEATH_TAUNTS,	// 179
	TAsk_GONARCH_GET_PATH_TO_MAPA_CAVES,	// 180
};

enum
{
	COND_GONARCH_HAS_CHARGE_TARGET = LAST_SHARED_CONDITION,	// 72
	COND_GONARCH_CAN_SUMMON,	// 73
	COND_GONARCH_CAN_CHARGE,	// 74
	COND_GONARCH_PHYSICS_TARGET_CHASE,	// 75
	COND_GONARCH_PHYSICS_TARGET,	// 76
	COND_GONARCH_PHYSICS_TARGET_INVALID,	// 77
	COND_GONARCH_SPIT,	// 78
	COND_GONARCH_SPIT_TOO_CLOSE,	// 79
	COND_GONARCH_SPIT_INVALID_DIRECTION,	// 80
	COND_GONARCH_BALLSPIT,	// 81 (in the enum, never declared)
	COND_GONARCH_BALLSPIT_TOO_CLOSE,	// 82
	COND_GONARCH_BALLSPIT_INVALID_DIRECTION,	// 83
	COND_GONARCH_BALLSPIT_WAVE,	// 84 (in the enum, never declared)
	COND_GONARCH_BALLSPIT_WAVE_TOO_CLOSE,	// 85
	COND_GONARCH_BALLSPIT_WAVE_INVALID_DIRECTION,	// 86
	COND_GONARCH_ZONE_CHANGED,	// 87
	COND_GONARCH_TAUNT,	// 88
	COND_GONARCH_SHOCK_WAVE,	// 89
	COND_GONARCH_PLAYER_DEATH_CLIFF,	// 90
	COND_GONARCH_INTERRUPT_SPECIAL,	// 91
	COND_GONARCH_FLINCH,	// 92
	COND_GONARCH_CONTINUE_CHARGE_QUICK,	// 93
	COND_GONARCH_CHASE_AFTER_QUICK_ROAR,	// 94
	COND_GONARCH_ROAR_QUICK,	// 95
	COND_GONARCH_ROAR_LONG,	// 96
	COND_GONARCH_HAS_SPIT_TARGET,	// 97
	COND_GONARCH_CAN_ATTACK,	// 98
	COND_GONARCH_SHOULD_ATTACK_MAPA_CAVES,	// 99
};

enum
{
	SCHED_GONARCH_CHARGE = LAST_SHARED_SCHEDULE,	// 88
	SCHED_GONARCH_CHARGE_QUICK,	// 89
	SCHED_GONARCH_CHARGE_CANCEL,	// 90
	SCHED_GONARCH_CHARGE_CANCEL_QUICK,	// 91
	SCHED_GONARCH_CHARGE_CRASH,	// 92
	SCHED_GONARCH_CHARGE_CRASH_QUICK,	// 93
	SCHED_GONARCH_CHARGE_TARGET,	// 94
	SCHED_GONARCH_UNUSED_95,	// 95 (in the enum, never declared)
	SCHED_GONARCH_PHYSICS_ATTACK,	// 96
	SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY,	// 97
	SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK,	// 98
	SCHED_GONARCH_FIND_CHARGE_POSITION,	// 99
	SCHED_GONARCH_MELEE_ATTACK1,	// 100
	SCHED_GONARCH_SUMMON,	// 101
	SCHED_GONARCH_SUMMON_SCRIPTED,	// 102
	SCHED_GONARCH_SUMMON_DROP,	// 103
	SCHED_GONARCH_PATROL_RUN,	// 104
	SCHED_GONARCH_ROAR,	// 105
	SCHED_GONARCH_ROAR_QUICK,	// 106
	SCHED_GONARCH_CHASE_ENEMY,	// 107
	SCHED_GONARCH_CHASE_ENEMY_TOLERANCE,	// 108
	SCHED_GONARCH_CHASE_ENEMY_TOLERANCE_TIMER,	// 109
	SCHED_GONARCH_CHASE_ENEMY_TOLERANCE_TIMER_INTERRUPTABLE,	// 110
	SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR,	// 111
	SCHED_GONARCH_FORCE_PHYSICS_ATTACK,	// 112
	SCHED_GONARCH_CANT_ATTACK,	// 113
	SCHED_GONARCH_TAKE_COVER_FROM_ENEMY,	// 114
	SCHED_GONARCH_SPIT_MORTAR,	// 115
	SCHED_GONARCH_SPIT_MORTAR_QUICK,	// 116
	SCHED_GONARCH_SPIT_MORTAR_ACID,	// 117
	SCHED_GONARCH_SPIT_MORTAR_ACID_STATIONARY,	// 118
	SCHED_GONARCH_SPIT_MORTAR_SPAM,	// 119
	SCHED_GONARCH_SPIT_BALLSACK_GESTURE,	// 120
	SCHED_GONARCH_SPIT_BALLSACK_WAVE_GESTURE,	// 121
	SCHED_GONARCH_SPIT_BALLSACK,	// 122
	SCHED_GONARCH_SPIT_BALLSACK_WAVE,	// 123
	SCHED_GONARCH_TAUNT,	// 124
	SCHED_GONARCH_TAUNT_QUICK,	// 125
	SCHED_GONARCH_FLINCH,	// 126
	SCHED_GONARCH_FLINCH_QUICK,	// 127
	SCHED_GONARCH_DANCE,	// 128
	SCHED_GONARCH_TAUNT_DANCE,	// 129
	SCHED_GONARCH_SHOCK_WAVE,	// 130
	SCHED_GONARCH_TAUNT_ON_DEATH,	// 131
	SCHED_GONARCH_TAUNT_ON_DEATH_LOOP,	// 132
	SCHED_GONARCH_TEABAG_ON_DEATH,	// 133
	SCHED_GONARCH_TEABAG_ON_DEATH_LOOP,	// 134
	SCHED_GONARCH_IDLE_INTERRUPTABLE,	// 135
	SCHED_GONARCH_BALLSPIT_AT_TARGET,	// 136
	SCHED_GONARCH_IDLE_NOLOOP,	// 137
	SCHED_GONARCH_SPIT_AT_TARGET,	// 138
	SCHED_GONARCH_CHASE_TARGET,	// 139
	SCHED_GONARCH_UNUSED_140,	// 140 (in the enum, never declared)
	SCHED_GONARCH_RUN_TO_COVER_NODE,	// 141
	SCHED_GONARCH_RUN_TO_COVER_NODE_FORCED,	// 142
	SCHED_GONARCH_ESTABLISH_LINE_OF_FIRE_FALLBACK,	// 143
	SCHED_GONARCH_CHASE_TARGET_LOWER_ARENA,	// 144
	SCHED_GONARCH_CHASE_MAPA_CAVES,	// 145
};

enum
{
	GON_ATK_SUMMON = 0,
	GON_ATK_SPIT,
	GON_ATK_CHARGE,
	GON_ATK_3,
	GON_ATK_4,
	GON_ATK_PHYSATTACK,
	GON_ATK_6,
	GON_ATK_7,
	GON_ATK_8,
	GON_ATK_CHASE,
	GON_ATK_BALLSPIT,
	GON_ATK_BALLSPITWAVE,
	GON_ATK_SHOCKWAVE,
	GON_ATK_COUNT
};

enum GONARCHSTATE_t
{
	GONARCHSTATE_IDLE = 0,
	GONARCHSTATE_INTRO,
	GONARCHSTATE_PHASE1_MAPA,
	GONARCHSTATE_PHASE2_CHASEMAP,
	GONARCHSTATE_FINAL_ARENA,
	GONARCHSTATE_NOT_USED,
	GONARCHSTATE_CUSTOM_AI,
	GONARCHSTATE_BALL_SPIT,
	GONARCHSTATE_BALL_WAVE,
	GONARCHSTATE_SUMMON,
	GONARCHSTATE_CHASE,
	GONARCHSTATE_MORTAR,
	GONARCHSTATE_CHARGE,
	GONARCHSTATE_SHOCK_WAVE,
	GONARCHSTATE_PHYSX,
	GONARCHSTATE_PHYSX2,
	GONARCHSTATE_MORTARSPAM,
	GONARCHSTATE_IDLE_FOREVER,
	GONARCHSTATE_MAPB_CLIFF,
	GONARCHSTATE_FINAL_ARENA_3,
	GONARCHSTATE_MORTAR_ACID,
	GONARCHSTATE_CRYSTALCAVE_MAPC,
	GONARCHSTATE_CHASE_MAPC,
	GONARCHSTATE_GONA_RUN_TO_CAVE,
};

struct PhysicsObjectCriteria_t
{
	CBaseEntity *pTarget;
	Vector	vecCenter;		// Center point to look around
	float	flRadius;		// Radius to search within
	float	flTargetCone;
	bool	bPreferObjectsAlongTargetVector;	// Prefer objects that we can strike easily as we move towards our target
	float	flNearRadius;						// If we won't hit the player with the object, but get this close, throw anyway
};

#ifdef BMS_WIN32_SERVER
// VC12 places the timer check between CanBecomeRagdoll and CanMoveToPoint.
#define CanAttack CanDoAttack
#endif

struct GON_ATK_STATE_t
{
	void Reset()
	{
		m_flWindow = 0;
		m_nMaxInWindow = 0;
		m_flInterval = -1.0f;
		m_flNextAttackTime = 0;
		m_AttackTimes.RemoveAll();
	}

	FORCEINLINE void DoAttack()
	{
		m_flNextAttackTime = gpGlobals->curtime + m_flInterval;
		if ( m_nMaxInWindow > 0 )
		{
			m_AttackTimes.AddToTail( gpGlobals->curtime + m_flWindow );
		}
	}

	void DoAttack( float flDelay )
	{
		m_flNextAttackTime = gpGlobals->curtime + m_flInterval;
		if ( m_nMaxInWindow > 0 )
		{
			m_AttackTimes.AddToTail( gpGlobals->curtime + m_flWindow + flDelay );
		}
	}

	void Update( float flCurTime = gpGlobals->curtime );
	bool CanAttack( float flCurTime = gpGlobals->curtime ) const;

	float	m_flNextAttackTime;
	CUtlVectorFixed< float, 500 >	m_AttackTimes;
	float	m_flInterval;
	float	m_flWindow;
	int		m_nMaxInWindow;
};

void GON_ATK_STATE_t::Update( float flCurTime )
{
	int i;
	for ( i = 0; i < m_AttackTimes.Count(); i++ )
	{
		if ( m_AttackTimes[i] > flCurTime )
			break;
	}
	if ( i > 0 )
	{
		m_AttackTimes.RemoveMultipleFromHead( i );
	}
}

bool GON_ATK_STATE_t::CanAttack( float flCurTime ) const
{
	return flCurTime > m_flNextAttackTime && ( m_AttackTimes.Count() < m_nMaxInWindow || m_nMaxInWindow == 0 );
}

struct GonarchParams_t
{
	void Reset()
	{
		m_flEnemyDist = FLT_MAX;
		m_iZone = 4;
		m_iUnknown08 = -1;
		m_flHPLost = 0;
		m_flHPLostTime = 0;
		m_bUnknown0c = false;
		m_bUnknown18 = false;
		m_flUnknown1c = -10.0f;
		m_flUnknown20 = -1.0f;
		m_flUnknown24 = -10.0f;
		m_iMaxLiveCrabs = 30;
		m_bUnknown2c = false;
		m_bHeavyDmgInterruptDisable = false;
		m_fHeavyDmgInterruptTime = 0;
		bDisableTheDisablingOfHeavyDmgInterruptDisable = false;
		m_bUnknown35 = false;
		for ( int i = 0; i < GON_ATK_COUNT; i++ )
		{
			m_AttackTimers[i].Reset();
		}
	}

	float	m_flEnemyDist;
	int		m_iZone;
	int		m_iUnknown08;
	bool	m_bUnknown0c;
	float	m_flHPLost;
	float	m_flHPLostTime;
	bool	m_bUnknown18;
	float	m_flUnknown1c;
	float	m_flUnknown20;
	float	m_flUnknown24;
	int		m_iMaxLiveCrabs;
	bool	m_bUnknown2c;
	bool	m_bHeavyDmgInterruptDisable;
	float	m_fHeavyDmgInterruptTime;
	bool	bDisableTheDisablingOfHeavyDmgInterruptDisable;
	bool	m_bUnknown35;
	GON_ATK_STATE_t	m_AttackTimers[GON_ATK_COUNT];
};

#define MAX_FAILED_PHYSOBJECTS 8


#define	ENVELOPE_CONTROLLER		(CSoundEnvelopeController::GetController())

#define GONARCH_MAX_OBJECTS				128
#define	GONARCH_MIN_OBJECT_MASS			8
#define	GONARCH_MAX_OBJECT_MASS			750
#define	GONARCH_FARTHEST_PHYSICS_OBJECT	350
#define GONARCH_OBJECTFINDING_FOV			DOT_45DEGREE // 1/sqrt(2)

//Melee definitions
#define	GONARCH_MELEE1_RANGE		256.0f
#define	GONARCH_MELEE1_CONE		-1.0f

#define	GONARCH_CHARGE_MIN			256
#define	GONARCH_CHARGE_MAX			4096

class CNPC_Gonarch : public CAI_BaseNPC
{
public:
	DECLARE_CLASS( CNPC_Gonarch, CAI_BaseNPC );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void Activate();
	virtual void OnRestore();
	virtual Class_T Classify();
	virtual float GetAutoAimRadius();
	virtual void TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 );
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void Touch( CBaseEntity* a0 );
	virtual void UpdateOnRemove();
	virtual void StopLoopingSounds();
	virtual bool BecomeRagdollOnClient( Vector const& a0 );
	virtual bool CanBecomeRagdoll();
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual void PopulatePoseParameters();
	virtual const impactdamagetable_t & GetPhysicsImpactDamageTable();
	virtual bool HandleInteraction( int a0, void* a1, CBaseCombatCharacter* a2 );
	virtual Activity NPC_TranslateActivity( Activity a0 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual int OnTakeDamage_Dying( CTakeDamageInfo const& a0 );
	virtual int OnTakeDamage_Dead( CTakeDamageInfo const& a0 );
	virtual bool ShouldGib( CTakeDamageInfo const& a0 );
	virtual CAI_Navigator * CreateNavigator();
	virtual void GatherConditions();
	virtual void PrescheduleThink();
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int a0, int a1, int a2 );
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual void BuildScheduleTestBits();
	virtual void UpdateEfficiency( bool a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual int GetSoundInterests();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
	virtual float StepHeight() const;
	virtual bool OverrideMove( float a0 );
	virtual bool OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 );
	virtual bool IsUnreachable( CBaseEntity* a0 );
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual bool IsLightDamage( CTakeDamageInfo const& a0 );
	virtual bool IsHeavyDamage( CTakeDamageInfo const& a0 );
	virtual bool ShouldProbeCollideAgainstEntity( CBaseEntity* a0 );
	virtual int SelectScheduleIntro();
	virtual int SelectScheduleDefault();
	virtual int SelectScheduleChase();
	virtual int SelectScheduleDefault2();
	virtual int SelectScheduleFinalArena();
	virtual int SelectScheduleFinalArena2();
	virtual int SelectScheduleFinalArena3();
	virtual int SelectScheduleMapBCliff();
	virtual int SelectScheduleHealingIsland( bool a0 );
	virtual int SelectScheduleMapCCrystalCaves();
	virtual int SelectScheduleMapCChase();
	virtual int SelectScheduleMapACaveRun();
	virtual void SelectModel();
	void InputSetShoveTarget( inputdata_t &inputdata );
	void InputSetChargeTarget( inputdata_t &inputdata );
	void InputClearChargeTarget( inputdata_t &inputdata );
	void InputSetBallSpitTarget( inputdata_t &inputdata );
	void InputSetMortarSpitTarget( inputdata_t &inputdata );
	void InputSetMortarSpitTarget_Single( inputdata_t &inputdata );
	void InputSetChaseTarget( inputdata_t &inputdata );
	void InputSetGoalTarget( inputdata_t &inputdata );
	void InputSetGoalTargetFinalArena3( inputdata_t &inputdata );
	void InputSetGoalTargetGonACave( inputdata_t &inputdata );
	void InputRagdoll( inputdata_t &inputdata );
	void InputSummonedCrabDied( inputdata_t &inputdata );
	void InputChangeInternalState( inputdata_t &inputdata );
	void InputChangeGodMode( inputdata_t &inputdata );
	void InputChangeNPCState( inputdata_t &inputdata );
	void InputSetPhase2( inputdata_t &inputdata );
	void InputSetPhase3( inputdata_t &inputdata );
	void InputSetAcidMortarVolume( inputdata_t &inputdata );
	void InputDoAcidMortarAttack( inputdata_t &inputdata );
	void InputTurnOnHealingPool( inputdata_t &inputdata );
	void InputTurnOFFHealingPool( inputdata_t &inputdata );
	void InputStartPlayerDeathTaunt( inputdata_t &inputdata );
	void InputPlayerFallingDown( inputdata_t &inputdata );
	void InputPlayChargeCrash( inputdata_t &inputdata );
	void InputSetHealth( inputdata_t &inputdata );
	void InputSummonFlooding( inputdata_t &inputdata );
	void InputSummonFloodingMax( inputdata_t &inputdata );
	void InputSummonFloodingMin( inputdata_t &inputdata );
	void InputSummonFloodingMinInterval( inputdata_t &inputdata );
	void InputSummonFloodingResetLiveCrabCount( inputdata_t &inputdata );
	void InputSummonDrop( inputdata_t &inputdata );
	void InputSetDamageThreshold( inputdata_t &inputdata );
	void InputSetDamageThresholdPercent( inputdata_t &inputdata );
	void InputSetModel( inputdata_t &inputdata );
	void InputEnableTouchKill( inputdata_t &inputdata );
	void InputDisableTouchKill( inputdata_t &inputdata );
	void InputSetGonarchModel( inputdata_t &inputdata );

	CNPC_Gonarch();

	class CNavigator : public CAI_ComponentWithOuter<CNPC_Gonarch, CAI_Navigator>
	{
		typedef CAI_ComponentWithOuter<CNPC_Gonarch, CAI_Navigator> BaseClass;
	public:
		CNavigator( CNPC_Gonarch *pOuter )
			:	BaseClass( pOuter )
		{
		}

		bool GetStoppingPath( CAI_WaypointList *pClippedWaypoints );
	};

	void	SetupStateData( GONARCHSTATE_t state );
	void	SetupMortarParams( GONARCHSTATE_t state );
	void	DestroyGlows( void );
	void	CreateGlow( CSprite **pSprite, const char *pAttachName );
	void	FoundEnemy( void );
	void	LostEnemy( void );
	bool	ShouldWatchEnemy( void );
	unsigned char GetBleedingLevel( void ) const;
	bool	RememberFailedPhysicsTarget( CBaseEntity *pTarget );

	inline bool CanStandAtPoint( const Vector &vecPos, Vector *pOut );
	void	GetPhysicsShoveDir( CBaseEntity *pObject, float flMass, Vector *pOut );
	void	Footstep( bool bHeavy );
	void	ChargeLookAhead( void );
	bool	EnemyIsRightInFrontOfMe( CBaseEntity **pEntity );
	bool	HandleChargeImpact( Vector vecImpact, CBaseEntity *pEntity );
	bool	ShouldCharge( const Vector &startPos, const Vector &endPos, bool bCheckForCancel );
	void	ImpactShock( const Vector &origin, float radius, float magnitude, CBaseEntity *pIgnored = NULL );
	void	Shove( void );
	void	UpdateHead( void );
	void	UpdatePhysicsTarget( bool bPreferObjectsAlongTargetVector, float flRadius, bool bSearchFromEnemy, bool bSearchFromSelf, float flTargetCone, float flNearRadius, bool bCheckTime );
	bool	CanMoveToPoint( Vector vecUnused, float flDist, Vector &vecResult );
	void	SummonCrabs( bool bQueue );
	void	SummonCrabsInternal( int nCount, int nType );
	void	SummonCrabsInternalDrop( int nCount );
	void	LaunchMortar( void );
	void	LaunchBallSpit( void );
	void	LaunchBallSpitWave( void );
	void	ShockWaveAttack( void );
	bool	CalculateSpitLocation( int iAttachment, Vector vecTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity );
	bool	CalculateSpitLocation_insta_quicker( int iAttachment, Vector vecTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity );
	bool	CalculateSpitLocationOffset( int iAttachment, Vector vecTarget, Vector vecOffset, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity );
	bool	CalculateBallSpitLocation( int iAttachment, CBaseEntity *pTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity );
	bool	CalculateBallSpitLocation2( int iAttachment, CBaseEntity *pTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity );
	bool	CalculateBallWaveLocation( int iAttachment, CBaseEntity *pTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity );
	bool	CalculateBallWaveLocation2( int iAttachment, CBaseEntity *pTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity );
	void	CalculateMortarFractalTargets( void );
	void	MaintainPhysicsTarget( void );
	void	ChargeDamage( CBaseEntity *pTarget );
	void	StartSounds( void );
	void	SetHeavyDamageAnim( const Vector &vecSource );
	float	ChargeSteer( void );
	CBaseEntity *FindPhysicsObjectTarget( const PhysicsObjectCriteria_t &criteria );
	Vector	GetPhysicsHitPosition( CBaseEntity *pObject, CBaseEntity *pTarget, Vector *vecTrajectory, float *flClearDistance );
	bool	CanStandAtShoveTarget( CBaseEntity *pShoveObject, CBaseEntity *pTarget, Vector *pOut );
	CBaseEntity *GetNextShoveTarget( CBaseEntity *pLastEntity, AISightIter_t &iter );
	CBaseEntity *GetNextTauntNode( CBaseEntity *pLastEntity );

	FORCEINLINE void AwardPitfallAchievement()
	{
		if ( m_fShoveAttackPitFallTimeLimit > gpGlobals->curtime )
		{
			CAchievementMgr *pAchievementMgr = dynamic_cast<CAchievementMgr *>( engine->GetAchievementMgr() );
			if ( pAchievementMgr )
			{
				CBaseAchievement *pAchievement = pAchievementMgr->GetAchievementByID( 38 );
				if ( !V_strncmp( pAchievement->GetMapNameFilter(), STRING( gpGlobals->mapname ), strlen( STRING( gpGlobals->mapname ) ) ) )
				{
					pAchievementMgr->OnAchievementEvent( 38, 1 );
				}
			}

			m_fShoveAttackPitFallTimeLimit = 0;
		}
	}

private:
	GonarchParams_t	myParams;	// 0xe38
	MortarParams_t	m_MortarParams;	// 0x7538
	MortarParams_t	m_MortarParams2;	// 0x7558
	bool	m_bMortarUnknown7578;
	int		m_iDeathTaunt;	// 0x757c (1 taunt, 2 teabag; read by SelectFailSchedule)
	int		m_nFlinchActivity;	// 0x7580
	int		m_nFlinchActivityQuick;	// 0x7584
	bool	m_bPlayerInHealingPool;	// 0x7588
	float	m_fPlayerInHealingPool_Time;	// 0x758c
	float	m_nPlayerInHealingPool_DmgCounter;	// 0x7590
	float	m_fHidingTime;	// 0x7594
	int	m_iNumLiveCrabs;	// 0x7598
	int	m_nFlood_NumLiveCrabs;	// 0x759c
	bool	m_bStopped;	// 0x75a0
	bool	m_bTouchKillActive;	// 0x75a1
	Vector	m_vecUnknown75a4[3];	// 0x75a4
	Vector	m_vSpitVelocity[3];	// 0x75c8
	Vector	m_vecUnknown75ec[3];	// 0x75ec
	Vector	m_vecUnknown7610[3];	// 0x7610
	Vector	m_vecUnknown7634[3];	// 0x7634
	float	m_flSearchNoiseTime;	// 0x7658
	float	m_flAngerNoiseTime;	// 0x765c
	float	m_flBreathTime;	// 0x7660
	float	m_flPhysicsCheckTime;	// 0x7664
	float	m_flNextHeavyFlinchTime;	// 0x7668
	float	m_flNextRoarTime;	// 0x766c
	int	m_iChargeMisses;	// 0x7670
	bool	m_bDecidedNotToStop;	// 0x7674
	bool	m_bFirstPlayerSpotted;	// 0x7675
	bool	m_bGodMode;	// 0x7676
	bool	m_bUnknown7677;
	bool	m_bUnknown7678;
	bool	m_bStayStaionaryFinalArena3;	// 0x7679
	bool	m_bEnableSpecialInterrupt;	// 0x767a

public:
	DEFINE_CUSTOM_AI;	// m_ScheduleLoader at 0x767b

private:
	float	m_fSpecialInterruptTime;	// 0x767c
	bool	m_bUnknown7680;
	Vector	m_vecAcidMortarLocation;	// 0x7684
	float	m_fAcidMortarRad;	// 0x7690
	Vector	m_vecPhysicsTargetStartPos;	// 0x7694
	Vector	m_vecPhysicsHitPosition;	// 0x76a0
	EHANDLE	m_hShoveTarget;	// 0x76ac
	EHANDLE	m_hChargeTarget;	// 0x76b0
	EHANDLE	m_hChargeTargetPosition;	// 0x76b4
	EHANDLE	m_hOldTarget;	// 0x76b8
	EHANDLE	m_hPhysicsTarget;	// 0x76bc
	bool	m_bUnknown76c0;
	float	m_fShoveAttackPitFallTimeLimit;	// 0x76c4
	EHANDLE	m_hMortarSpitTarget;	// 0x76c8
	Vector	m_vecMortarSpitTargetPos;	// 0x76cc
	EHANDLE	m_hBallSpitTarget;	// 0x76d8
	Vector	m_vecBallSpitTargetPos;	// 0x76dc
	bool	m_bChseTargetClear;	// 0x76e8
	EHANDLE	m_hChaseTarget;	// 0x76ec
	float	m_fTimeSinceChaseStarted;	// 0x76f0
	EHANDLE	m_hChaseTargetGonACave;	// 0x76f4
	int		m_nCrabsInSpawnQue;	// 0x76f8
	CUtlVectorFixed< EHANDLE, MAX_FAILED_PHYSOBJECTS >	m_FailedPhysicsTargets;	// 0x76fc
	CUtlVectorFixed< Vector, 9 >	m_Positions7724;	// 0x7724
	CUtlVectorFixed< Vector, 16 >	m_CoverPositionsHI;	// 0x7798 (from m_strCoverTargetsHI)
	CUtlVectorFixed< Vector, 16 >	m_AttackPositionsHI;	// 0x7860 (from m_strAttackTargetsHI)
	COutputEvent	m_OnSummon;	// 0x7928
	COutputEvent	m_OnGonarchDeathPhase1;	// 0x7940
	COutputEvent	m_OnGonarchDeathPhase2;	// 0x7958
	COutputEvent	m_OnGonarchDeathPhase3;	// 0x7970
	CSoundPatch	*m_pGrowlHighSound;	// 0x7988
	CSoundPatch	*m_pGrowlLowSound;	// 0x798c
	CSoundPatch	*m_pGrowlIdleSound;	// 0x7990
	CSoundPatch	*m_pBreathSound;	// 0x7994
	CSoundPatch	*m_pConfusedSound;	// 0x7998
	string_t	m_iszPhysicsPropClass;	// 0x799c
	string_t	m_strShoveTargets;	// 0x79a0
	string_t	m_strTauntNODETargets;	// 0x79a4
	string_t	m_strCoverTargetsHI;	// 0x79a8
	string_t	m_strAttackTargetsHI;	// 0x79ac
	CSprite	*m_hCaveGlow[2];	// 0x79b0
	int	m_tGSState;	// 0x79b8
	bool	m_bUnknown79bc = false;
	bool	m_bUnknown79bd = false;
	bool	m_bUnknown79be = false;
	bool	m_bUnknown79bf = false;
	bool	m_bUnknown79c0 = false;
	bool	m_bNeedDamageThresholdEvent;	// 0x79c1
	float	m_fDamageThreshold;	// 0x79c4
	COutputEvent	m_OnDamageThreshold;	// 0x79c8
	CNetworkVar( uint8, m_iBleedingLevel );	// 0x79e0

protected:
	int m_poseThrow;	// 0x79e4
	int m_poseHead_Yaw, m_poseHead_Pitch;
	// sizeof 31216 (0x79f0)
};

//Fast Growl (Growl High)
envelopePoint_t envGonarchFastGrowl[] =
{
	{	1.0f, 1.0f,
		0.2f, 0.4f,
	},
	{	0.1f, 0.1f,
		0.8f, 1.0f,
	},
	{	0.0f, 0.0f,
		0.4f, 0.8f,
	},
};

//Bark 1 (Growl High)
envelopePoint_t envGonarchBark1[] =
{
	{	1.0f, 1.0f,
		0.1f, 0.2f,
	},
	{	0.0f, 0.0f,
		0.4f, 0.6f,
	},
};

//Bark 2 (Confused)
envelopePoint_t envGonarchBark2[] =
{
	{	1.0f, 1.0f,
		0.1f, 0.2f,
	},
	{	0.2f, 0.3f,
		0.1f, 0.2f,
	},
	{	0.0f, 0.0f,
		0.4f, 0.6f,
	},
};

//Pain
envelopePoint_t envGonarchPain1[] =
{
	{	1.0f, 1.0f,
		0.1f, 0.2f,
	},
	{	-1.0f, -1.0f,
		0.5f, 0.8f,
	},
	{	0.1f, 0.2f,
		0.1f, 0.2f,
	},
	{	0.0f, 0.0f,
		0.5f, 0.75f,
	},
};

//Squeeze (High Growl)
envelopePoint_t envGonarchSqueeze[] =
{
	{	1.0f, 1.0f,
		0.1f, 0.2f,
	},
	{	0.0f, 0.0f,
		1.0f, 1.5f,
	},
};

//Scratch (Low Growl)
envelopePoint_t envGonarchScratch[] =
{
	{	1.0f, 1.0f,
		0.4f, 0.6f,
	},
	{	0.5f, 0.5f,
		0.4f, 0.6f,
	},
	{	0.0f, 0.0f,
		1.0f, 1.5f,
	},
};

//Grunt
envelopePoint_t envGonarchGrunt[] =
{
	{	0.6f, 1.0f,
		0.1f, 0.2f,
	},
	{	0.0f, 0.0f,
		0.1f, 0.2f,
	},
};

envelopePoint_t envGonarchGrunt2[] =
{
	{	0.2f, 0.4f,
		0.1f, 0.2f,
	},
	{	0.0f, 0.0f,
		0.4f, 0.6f,
	},
};

static impactentry_t gonarchLinearTable[] =
{
	{ 100*100,	10 },
	{ 250*250,	25 },
	{ 350*350,	50 },
	{ 500*500,	75 },
	{ 1000*1000,100 },
};

static impactentry_t gonarchAngularTable[] =
{
	{  50* 50, 10 },
	{ 100*100, 25 },
	{ 150*150, 50 },
	{ 200*200, 75 },
};

impactdamagetable_t gGonarchImpactDamageTable =
{
	gonarchLinearTable,
	gonarchAngularTable,
	
	ARRAYSIZE(gonarchLinearTable),
	ARRAYSIZE(gonarchAngularTable),

	200*200,// minimum linear speed squared
	180*180,// minimum angular speed squared (360 deg/s to cause spin/slice damage)
	15,		// can't take damage from anything under 15kg

	10,		// anything less than 10kg is "small"
	5,		// never take more than 1 pt of damage from anything under 15kg
	128*128,// <15kg objects must go faster than 36 in/s to do damage

	45,		// large mass in kg 
	2,		// large mass scale (anything over 500kg does 4X as much energy to read from damage table)
	1,		// large mass falling scale
	0,		// my min velocity
};

CNPC_Gonarch::CNPC_Gonarch()
{
	myParams.Reset();

	m_iszPhysicsPropClass = AllocPooledString( "prop_physics" );
	m_bFirstPlayerSpotted = true;
	m_tGSState = 2;
	m_flGroundSpeed = 10.0f;

	for ( int i = 0; i < 3; i++ )
	{
		m_vSpitVelocity[i] = vec3_origin;
		m_vecUnknown75a4[i] = vec3_origin;
		m_vecUnknown75ec[i] = vec3_origin;
	}

	m_vecUnknown7610[1] = vec3_origin;
	m_vecUnknown7610[0] = vec3_origin;
	m_vecUnknown7610[2] = vec3_origin;
	m_vecUnknown7634[1] = vec3_origin;
	m_vecUnknown7634[0] = vec3_origin;
	m_vecUnknown7634[2] = vec3_origin;

	m_iDeathTaunt = 0;
	m_bNeedDamageThresholdEvent = false;
	m_fDamageThreshold = FLT_MAX;
	m_bUnknown7680 = false;
	m_bUnknown7678 = false;
	m_bEnableSpecialInterrupt = false;
	m_bStayStaionaryFinalArena3 = false;
	m_vecAcidMortarLocation = vec3_origin;
	m_fAcidMortarRad = -1.0f;
	m_bMortarUnknown7578 = false;
	m_bTouchKillActive = false;
	m_bPlayerInHealingPool = false;
	m_fPlayerInHealingPool_Time = 0;
	m_nPlayerInHealingPool_DmgCounter = 0;
	m_fHidingTime = 0;
	m_iNumLiveCrabs = 0;
	m_nFlood_NumLiveCrabs = 0;
	m_bUnknown76c0 = false;
	m_fTimeSinceChaseStarted = 0;
	m_fShoveAttackPitFallTimeLimit = 0;
}

void CNPC_Gonarch::Spawn()
{
	SelectModel();
	Precache();

	SetModel( STRING( GetModelName() ) );

	m_iDeathTaunt = 0;
	myParams.Reset();
	myParams.m_flEnemyDist = FLT_MAX;

	m_hCaveGlow[0] = NULL;
	m_hCaveGlow[1] = NULL;

	SetHullType( HULL_LARGE );
	SetHullSizeNormal();
	SetDefaultEyeOffset();
	
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_STEP );
	SetCollisionGroup( BMSCOLLISION_GROUP_GONARCH );

	SetNavType( NAV_GROUND );
	SetBloodColor( BLOOD_COLOR_YELLOW );

	m_iHealth = sk_gonarch_health.GetFloat();
	m_iMaxHealth = m_iHealth;
	m_flFieldOfView	= -1.0f;
	
	m_flPhysicsCheckTime = 0;
	m_iChargeMisses = 0;
	m_flNextHeavyFlinchTime = 0;
	m_flNextRoarTime = 0;
	m_bDecidedNotToStop = false;

	ClearHintGroup();
	
	m_bStopped = false;

	m_hShoveTarget = NULL;
	m_hChargeTarget = NULL;
	m_hChargeTargetPosition = NULL;
	m_hPhysicsTarget = NULL;
	m_bUnknown76c0 = false;
	m_hMortarSpitTarget = NULL;
	m_hBallSpitTarget = NULL;
	m_hChaseTarget = NULL;
	m_bChseTargetClear = false;
	m_vecMortarSpitTargetPos = vec3_origin;
	m_vecBallSpitTargetPos = vec3_origin;
	
	m_HackedGunPos.x		= 10;
	m_HackedGunPos.y		= 0;
	m_HackedGunPos.z		= 30;

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_USE_SHOT_REGULATOR | bits_CAP_SQUAD );

	GetShotRegulator()->SetParameters( 1, 1, 0.75f, 1.5f );

	NPCInit();

	SetDistLook( 4096 );

	BaseClass::Spawn();

	// Do not dissolve
	AddEFlags( EFL_NO_DISSOLVE );

	// We get a minute of free knowledge about the target
	GetEnemies()->SetEnemyDiscardTime( 120.0f );
	GetEnemies()->SetFreeKnowledgeDuration( 60.0f );

	// We need to bloat the absbox to encompass all the hitboxes
	Vector absMin = -Vector(125,125,0);
	Vector absMax = Vector(125,125,200);

	CollisionProp()->SetSurroundingBoundsType( USE_SPECIFIED_BOUNDS, &absMin, &absMax );

	m_bUnknown7677 = false;

	switch ( m_tGSState )
	{
	case GONARCHSTATE_PHASE1_MAPA:
		m_iHealth = sk_gonarch_health.GetFloat();
		break;
	case GONARCHSTATE_PHASE2_CHASEMAP:
	case GONARCHSTATE_MAPB_CLIFF:
		m_iHealth = sk_gonarch_health2.GetFloat();
		break;
	case GONARCHSTATE_FINAL_ARENA:
	case GONARCHSTATE_NOT_USED:
		m_iHealth = sk_gonarch_health3.GetFloat();
		break;
	case GONARCHSTATE_CUSTOM_AI:
		m_iHealth = sk_gonarch_health_custom_ai.GetFloat();
		break;
	default:
		m_iHealth = sk_gonarch_health_custom_ai.GetFloat();
		break;
	}

	SetupStateData( (GONARCHSTATE_t)m_tGSState );
}

void CNPC_Gonarch::Precache()
{
	BaseClass::Precache();

	PropBreakablePrecacheAll( GetModelName() );
	PropBreakablePrecacheAll( MAKE_STRING( "models/xenians/gonarch_dmg2.mdl" ) );

	UTIL_PrecacheOther( "npc_baby_headcrab" );
	UTIL_PrecacheOther( DetenatorIDToClassname( 7 ) );

	PrecacheModel( "models/spitball_large.mdl" );
	PrecacheModel( "models/spitball_small.mdl" );

	PrecacheScriptSound( "NPC_Gonarch.Shove" );
	PrecacheScriptSound( "NPC_Gonarch.HitHard" );

	if ( HasSpawnFlags( 0x20000 ) )
	{
		PrecacheScriptSound( "NPC_Gonarch.Inside.StepLight" );
		PrecacheScriptSound( "NPC_Gonarch.Inside.StepHeavy" );
	}
	else
	{
		PrecacheScriptSound( "NPC_Gonarch.StepLight" );
		PrecacheScriptSound( "NPC_Gonarch.StepHeavy" );
	}

	PrecacheScriptSound( "NPC_Gonarch.NearStepLight" );
	PrecacheScriptSound( "NPC_Gonarch.NearStepHeavy" );
	PrecacheScriptSound( "NPC_Gonarch.FarStepLight" );
	PrecacheScriptSound( "NPC_Gonarch.FarStepHeavy" );
	PrecacheScriptSound( "NPC_Gonarch.BreatheLoop" );
	PrecacheScriptSound( "NPC_Gonarch.ShellCrack" );
	PrecacheScriptSound( "npc_gonarch.pain" );
	PrecacheModel( "sprites/grubflare1.vmt" );
	PrecacheScriptSound( "NPC_Gonarch.Anger" );
	PrecacheScriptSound( "NPC_Gonarch.Roar" );
	PrecacheScriptSound( "NPC_Gonarch.Die" );
	PrecacheScriptSound( "NPC_Gonarch.GrowlHigh" );
	PrecacheScriptSound( "NPC_Gonarch.GrowlIdle" );
	PrecacheScriptSound( "NPC_Gonarch.BreathSound" );
	PrecacheScriptSound( "NPC_Gonarch.Confused" );
	PrecacheScriptSound( "NPC_Gonarch.Fallover" );
	PrecacheScriptSound( "NPC_Gonarch.FrustratedRoar" );

	PrecacheParticleSystem( "blood_Gonarch_injured_light" );
	PrecacheParticleSystem( "blood_Gonarch_injured_heavy" );
}

void CNPC_Gonarch::Activate()
{
	BaseClass::Activate();

	// Find all nearby physics objects and add them to the list of objects we will sense
	CBaseEntity *pObject = NULL;
	while ( ( pObject = gEntList.FindEntityInSphere( pObject, WorldSpaceCenter(), 2500 ) ) != NULL )
	{
		// Can't throw around debris
		if ( pObject->GetCollisionGroup() == COLLISION_GROUP_DEBRIS )
			continue;

		// We can only throw a few types of things
		if ( !FClassnameIs( pObject, "prop_physics" ) && !FClassnameIs( pObject, "func_physbox" ) )
			continue;

		// Ensure it's mass is within range
		IPhysicsObject *pPhysObj = pObject->VPhysicsGetObject();
		if( ( pPhysObj == NULL ) || ( pPhysObj->GetMass() > sk_gonarch_throw_mass_max.GetFloat() ) || ( pPhysObj->GetMass() < sk_gonarch_throw_mass_min.GetFloat() ) )
			continue;

		// Tell the AI sensing list that we want to consider this
		g_AI_SensedObjectsManager.AddEntity( pObject );

		if ( g_debug_gonarch.GetInt() == 5 )
		{
			STRING( pObject->GetModelName() );
			pObject->m_debugOverlays |= OVERLAY_BBOX_BIT;
		}
	}
}

void CNPC_Gonarch::OnRestore()
{
	BaseClass::OnRestore();
	SetupStateData( (GONARCHSTATE_t)m_tGSState );
}

Class_T CNPC_Gonarch::Classify()
{
	return CLASS_ALIEN_MONSTER;
}

float CNPC_Gonarch::GetAutoAimRadius()
{
	return 2000.0f;
}


void CNPC_Gonarch::Event_Killed( CTakeDamageInfo const& a0 )
{
	BaseClass::Event_Killed( a0 );

	DestroyGlows();

	// If I'm bleeding, stop due to decreased pressure of hemolymph after
	// cessation of aortic contraction
	m_iBleedingLevel = 0;
}

void CNPC_Gonarch::Touch( CBaseEntity* a0 )
{
	if ( m_bTouchKillActive && a0->IsPlayer() && a0->IsAlive() )
	{
		CTakeDamageInfo info( this, this, FLT_MAX, DMG_CRUSH );
		a0->TakeDamage( info );
		return;
	}

	BaseClass::Touch( a0 );
}

void CNPC_Gonarch::UpdateOnRemove()
{
	DestroyGlows();

	// Chain to the base class
	BaseClass::UpdateOnRemove();
}

void CNPC_Gonarch::StopLoopingSounds()
{
	CSoundEnvelopeController::GetController().SoundDestroy( m_pGrowlHighSound );
	CSoundEnvelopeController::GetController().SoundDestroy( m_pGrowlIdleSound );
	CSoundEnvelopeController::GetController().SoundDestroy( m_pBreathSound );
	CSoundEnvelopeController::GetController().SoundDestroy( m_pConfusedSound );

	m_pGrowlHighSound = NULL;
	m_pGrowlIdleSound = NULL;
	m_pBreathSound = NULL;
	m_pConfusedSound = NULL;
}

bool CNPC_Gonarch::BecomeRagdollOnClient( Vector const& a0 )
{
	if ( !CanBecomeRagdoll() ) 
		return false;

	EmitSound( "NPC_Gonarch.Fallover" );

	// Become server-side ragdoll if we're flagged to do it
	if ( m_spawnflags & SF_GONARCH_SERVERSIDE_RAGDOLL )
	{
		CTakeDamageInfo	info;

		// Fake the info
		info.SetDamageType( DMG_GENERIC );
		info.SetDamageForce( a0 );
		info.SetDamagePosition( WorldSpaceCenter() );

		CBaseEntity *pRagdoll = CreateServerRagdoll( this, 0, info, COLLISION_GROUP_NONE );

		// Transfer our name to the new ragdoll
		pRagdoll->SetName( GetEntityName() );
		pRagdoll->SetCollisionGroup( COLLISION_GROUP_DEBRIS );
		
		// Get rid of our old body
		UTIL_Remove(this);

		return true;
	}

	return BaseClass::BecomeRagdollOnClient( a0 );
}

bool CNPC_Gonarch::CanBecomeRagdoll()
{
	if ( IsCurSchedule( SCHED_DIE ) )
		return true;

	return true;
}

void CNPC_Gonarch::PopulatePoseParameters()
{
	m_poseThrow = LookupPoseParameter("throw");
	m_poseHead_Pitch = LookupPoseParameter("head_pitch");
	m_poseHead_Yaw   = LookupPoseParameter("head_yaw" );

	BaseClass::PopulatePoseParameters();
}

const impactdamagetable_t & CNPC_Gonarch::GetPhysicsImpactDamageTable()
{
	return gGonarchImpactDamageTable;
}

bool CNPC_Gonarch::HandleInteraction( int a0, void* a1, CBaseCombatCharacter* a2 )
{
	// Don't chase targets that other guards in our squad may be going after!
	if ( a0 == g_interactionGonarchFoundPhysicsObject )
	{
		RememberFailedPhysicsTarget( (CBaseEntity *) a1 );
		return true;
	}

	// Mark a shoved object as being free to pursue again
	if ( a0 == g_interactionGonarchShovedPhysicsObject )
	{
		CBaseEntity *pObject = (CBaseEntity *) a1;
		m_FailedPhysicsTargets.FindAndRemove( pObject );
		return true;
	}

	return BaseClass::HandleInteraction( a0, a1, a2 );
}

Activity CNPC_Gonarch::NPC_TranslateActivity( Activity a0 )
{
	//See which run to use
	if ( ( a0 == ACT_RUN ) && IsCurSchedule( SCHED_GONARCH_CHARGE ) )
		return (Activity) ACT_GONARCH_CHARGE_RUN;

	if ( ( a0 == ACT_RUN ) && ( m_iHealth <= (m_iMaxHealth/4) ) )
		return (Activity) ACT_GONARCH_RUN_HURT;

	return a0;
}

int CNPC_Gonarch::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	if ( m_bGodMode )
		return 0;

	CTakeDamageInfo dInfo = info;

	if ( ( dInfo.GetDamageType() & DMG_BLAST ) && dInfo.GetInflictor() )
	{
		CBlackMesaBaseDetonator *pDetonator = dynamic_cast<CBlackMesaBaseDetonator *>( dInfo.GetInflictor() );
		if ( pDetonator && pDetonator->GetDetenatorID() == DETENATOR_RPG )
		{
			dInfo.ScaleDamage( sk_gonarch_dmg_scale_blast.GetFloat() );
		}
	}

	// Don't take damage from another gonarch!
	if ( dInfo.GetAttacker() && dInfo.GetAttacker() != this && FClassnameIs( dInfo.GetAttacker(), "npc_Gonarch" ) )
		return 0;

	if ( ( dInfo.GetDamageType() & DMG_CRUSH ) && !( dInfo.GetDamageType() & DMG_PHYSGUN ) )
	{
		// Don't take damage from physics objects that weren't thrown by the player.
		CBaseEntity *pInflictor = dInfo.GetInflictor();

		IPhysicsObject *pObj = pInflictor->VPhysicsGetObject();
		if ( !pObj || !( pObj->GetGameFlags() & FVPHYSICS_WAS_THROWN ) )
		{
			return 0;
		}
	}

	// Hack to make the gonarch harder in HARD
	if ( g_pGameRules->IsSkillLevel(SKILL_HARD) && !(info.GetDamageType() & DMG_CRUSH) )
	{
		if ( m_tGSState == GONARCHSTATE_FINAL_ARENA )
		{
			dInfo.SetDamage( dInfo.GetDamage() * 0.85 );
		}
		else
		{
			dInfo.ScaleDamage( 0.75f );
		}
	}

	// Cap damage taken by crushing (otherwise we can get crushed oddly)
	if ( ( dInfo.GetDamageType() & DMG_CRUSH ) && dInfo.GetDamage() > 100 )
	{
		dInfo.SetDamage( 100 );
	}

	ClearCondition( COND_GONARCH_FLINCH );
	ClearCondition( COND_GONARCH_ROAR_QUICK );
	ClearCondition( COND_GONARCH_ROAR_LONG );

	// Only take damage from what we classify as heavy damages (explosions, refrigerators, etc)
	if ( IsHeavyDamage( dInfo ) && !m_bUnknown7680 )
	{
		UTIL_ScreenShake( GetAbsOrigin(), 32.0f, 8.0f, 0.5f, 512, SHAKE_START );

		// Set our response animation
		SetHeavyDamageAnim( dInfo.GetDamagePosition() );

		SetCondition( COND_HEAVY_DAMAGE );
		SetCondition( COND_GONARCH_FLINCH );

		CEffectData data;
		data.m_vOrigin = dInfo.GetDamagePosition();
#ifdef BMS_WIN32_SERVER
		Vector vecNormal = -dInfo.GetDamageForce();
		VectorNormalize( vecNormal );
		data.m_vNormal = vecNormal;
#else
		data.m_vNormal = ( -dInfo.GetDamageForce() ).Normalized();
#endif
		DispatchEffect( "HunterDamage", data );

		// Play a sound for a physics impact
		if ( dInfo.GetDamageType() & DMG_CRUSH )
		{
			EmitSound( "NPC_Gonarch.ShellCrack" );
		}

		// Roar in pain
		EmitSound( "npc_gonarch.pain" );
	}

	if ( !IsPlayingGesture( (Activity)ACT_GONARCH_CHARGE_ANTICIPATION ) && !( info.GetDamageType() & DMG_ENERGYBEAM ) )
	{
		AddGesture( (Activity)ACT_GONARCH_FLINCH_LIGHT );
	}

	int nPreHealth = GetHealth();
	int nDamageTaken = BaseClass::OnTakeDamage_Alive( dInfo );

	if ( m_bNeedDamageThresholdEvent )
	{
		m_fDamageThreshold -= fabsf( (float)( nPreHealth - GetHealth() ) );
		if ( m_fDamageThreshold < 0 )
		{
			m_bNeedDamageThresholdEvent = false;
			Msg( "Gonarch:: DMG Threshold Event Called \n" );
			m_OnDamageThreshold.FireOutput( this, this );
		}
	}

	if ( gpGlobals->curtime - myParams.m_flHPLostTime < sk_gonarch_hp_tracker_time.GetFloat() )
	{
		myParams.m_flHPLost += nPreHealth - GetHealth();
	}
	else
	{
		myParams.m_flHPLost = nPreHealth - GetHealth();
	}
	myParams.m_flHPLostTime = gpGlobals->curtime;

	if ( nDamageTaken && m_bPlayerInHealingPool )
	{
		m_nPlayerInHealingPool_DmgCounter += 1.0f;
		if ( HasCondition( COND_HEAVY_DAMAGE ) )
		{
			m_nPlayerInHealingPool_DmgCounter += 1.0f;
		}
	}

	if ( GetHealth() < 100 )
	{
		if ( !m_bUnknown7677 )
		{
			m_iHealth = 100;
			m_bUnknown7677 = true;

			switch ( m_tGSState )
			{
			case GONARCHSTATE_PHASE1_MAPA:
				m_OnGonarchDeathPhase1.FireOutput( this, this );
				return 0;

			case GONARCHSTATE_PHASE2_CHASEMAP:
				m_OnGonarchDeathPhase2.FireOutput( this, this );
				break;

			case GONARCHSTATE_FINAL_ARENA:
				m_OnGonarchDeathPhase3.FireOutput( this, this );
				break;

			case GONARCHSTATE_FINAL_ARENA_3:
				m_OnGonarchDeathPhase3.FireOutput( this, this );
				if ( info.GetInflictor() && FClassnameIs( info.GetInflictor(), "weapon_crowbar" ) )
				{
					IAchievementMgr *pMgr = engine->GetAchievementMgr();
					if ( pMgr )
					{
						CAchievementMgr *pAchievementMgr = dynamic_cast<CAchievementMgr *>( pMgr );
						if ( pAchievementMgr )
						{
							pAchievementMgr->OnAchievementEvent( 37, 1 );
						}
					}
					m_fShoveAttackPitFallTimeLimit = 0;
				}
				break;
			}

			nDamageTaken = 0;
		}
#if defined( OSX )
		// After OnGonarchDeathPhase3, bm_c4a2c's death_relay (queued, so it runs later in the tick) gives her god mode
		// and starts script_burnout, whose end breaks her and the lair floor. Another hit in the same tick killed her
		// first: a ragdoll, no script, the floor never opened. Hold her at 100 as in phases 1 and 4.
		else if ( m_tGSState == GONARCHSTATE_PHASE1_MAPA || m_tGSState == GONARCHSTATE_FINAL_ARENA || m_tGSState == GONARCHSTATE_FINAL_ARENA_3 )
#else
		else if ( m_tGSState == GONARCHSTATE_PHASE1_MAPA || m_tGSState == GONARCHSTATE_FINAL_ARENA )
#endif
#line 1591
		{
			m_iHealth = 100;
			nDamageTaken = 0;
		}
	}

	if ( myParams.m_bHeavyDmgInterruptDisable )
	{
		if ( myParams.m_bUnknown35 )
		{
			ClearCondition( COND_HEAVY_DAMAGE );
			ClearCondition( COND_GONARCH_FLINCH );
			myParams.m_flHPLost = 0;
		}
		else
		{
			myParams.m_bHeavyDmgInterruptDisable = false;
		}
	}

	bool bHurt = GetHealth() < GetMaxHealth() * 0.6f || g_pGameRules->IsSkillLevel( SKILL_HARD );
	bool bHeavy = HasCondition( COND_HEAVY_DAMAGE ) || g_pGameRules->IsSkillLevel( SKILL_EASY );

	if ( g_pGameRules->IsSkillLevel( SKILL_EASY ) )
	{
		bHurt = false;
	}

	if ( bHurt && ( m_tGSState == GONARCHSTATE_FINAL_ARENA || m_tGSState == GONARCHSTATE_CUSTOM_AI ) )
	{
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flInterval = dev_gn_cd_Spit_minCD_fa.GetFloat() * 0.8f;
		myParams.m_AttackTimers[GON_ATK_CHASE].m_flInterval = dev_gn_cd_Chase_min_fa.GetFloat() * 0.6f;
	}

	float flInterruptChance = sk_gonarch_hp_tracker_interrupt_chance.GetInt();
	if ( m_tGSState != GONARCHSTATE_PHASE1_MAPA )
	{
		flInterruptChance = sk_gonarch_hp_tracker_interrupt_chance_fa.GetInt();
	}
	if ( m_tGSState != GONARCHSTATE_PHASE1_MAPA )
	{
		flInterruptChance *= ( !bHurt ? 1.0f : 0.7f );
	}

	bool bReact = bHeavy;
	bool bInterrupted = false;
	if ( myParams.m_flHPLost > sk_gonarch_hp_tracker_threashold.GetFloat() )
	{
		float flChaseRange = ( m_tGSState == GONARCHSTATE_PHASE1_MAPA ) ? 2000.0f : 1500.0f;
		if ( myParams.m_flEnemyDist < flChaseRange && ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) ) )
		{
			bReact = true;
			bInterrupted = true;
		}
		else if ( RandomInt( 0, 100 ) < flInterruptChance )
		{
			bReact = true;
			bInterrupted = true;
		}

		if ( bInterrupted || g_pGameRules->IsSkillLevel( SKILL_EASY ) )
		{
			SetCondition( COND_HEAVY_DAMAGE );
		}
	}

	if ( bReact && myParams.m_bUnknown35 && m_tGSState != GONARCHSTATE_CHASE_MAPC )
	{
		int nRandom = RandomInt( 0, 100 );

		if ( IsCurSchedule( SCHED_GONARCH_CHARGE ) )
		{
			bool bStopping = ( GetActivity() == ACT_GONARCH_CHARGE_STOP || GetActivity() == ACT_GONARCH_CHARGE_CRASH || GetActivity() == ACT_GONARCH_CHARGE_CRASH_QUICK ) && !bHurt;

			ClearCondition( COND_GONARCH_CONTINUE_CHARGE_QUICK );

			if ( m_tGSState != GONARCHSTATE_FINAL_ARENA && m_tGSState != GONARCHSTATE_CUSTOM_AI )
			{
				if ( !bStopping )
				{
					if ( myParams.m_iZone > ( bHurt ? 2 : 3 ) || ( bInterrupted && !bHeavy && myParams.m_iZone > 1 ) )
					{
						if ( nRandom > 90 && ( !bInterrupted || !bHeavy ) )
						{
							ClearCondition( COND_HEAVY_DAMAGE );
						}
						else
						{
							float flChance = ( bHurt && myParams.m_iZone >= 2 ) ? 10.0f : 20.0f;
							if ( nRandom > flChance || ( !bHeavy && myParams.m_iZone >= 2 ) )
							{
								ClearCondition( COND_GONARCH_FLINCH );
								SetCondition( COND_GONARCH_CONTINUE_CHARGE_QUICK );
							}
						}
					}
					else
					{
						float flChance = ( !bHurt && bHeavy ) ? 50.0f : 80.0f;
						if ( nRandom < flChance && myParams.m_iZone >= 2 )
						{
							ClearCondition( COND_GONARCH_FLINCH );
							SetCondition( COND_GONARCH_CONTINUE_CHARGE_QUICK );
						}
					}
				}
			}
			else
			{
				if ( myParams.m_iZone <= ( bHurt ? 2 : 3 ) && ( !bInterrupted || bHeavy || myParams.m_iZone < 1 ) )
				{
					float flChance = ( !bHurt && bHeavy ) ? 60.0f : 90.0f;
					if ( g_pGameRules->IsSkillLevel( SKILL_EASY ) )
						flChance = 50.0f;

					if ( nRandom < flChance && myParams.m_iZone >= 2 )
					{
						ClearCondition( COND_GONARCH_FLINCH );
						SetCondition( COND_GONARCH_CONTINUE_CHARGE_QUICK );
					}
				}
				else if ( g_pGameRules->IsSkillLevel( SKILL_HARD ) && nRandom > 80 && ( !bInterrupted || !bHeavy ) )
				{
					ClearCondition( COND_HEAVY_DAMAGE );
				}
				else
				{
					float flChance = ( bHurt && myParams.m_iZone >= 2 ) ? 5.0f : 15.0f;
					if ( nRandom > flChance || ( !bHeavy && myParams.m_iZone >= 2 ) )
					{
						ClearCondition( COND_GONARCH_FLINCH );
						SetCondition( COND_GONARCH_CONTINUE_CHARGE_QUICK );
					}
				}
			}
		}
		else if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) )
		{
			float flChance = bHurt ? 50.0f : 70.0f;
			if ( m_tGSState == GONARCHSTATE_PHASE1_MAPA || g_pGameRules->IsSkillLevel( SKILL_EASY ) )
			{
				flChance = bHurt ? 55.0f : 75.0f;
				if ( myParams.m_iZone < 2 )
					flChance = 0;
			}
			else
			{
				if ( bHurt && !bHeavy )
					flChance *= 0.5f;

				if ( myParams.m_iZone < 2 && ( !bHurt || bHeavy ) )
					flChance = 0;
			}

			if ( nRandom > flChance )
			{
				ClearCondition( COND_GONARCH_FLINCH );
				SetCondition( COND_GONARCH_CHASE_AFTER_QUICK_ROAR );
			}
			else if ( !bHeavy )
			{
				SetCondition( COND_GONARCH_ROAR_LONG );
			}
		}
		else
		{
			if ( g_pGameRules->IsSkillLevel( SKILL_EASY ) || ( myParams.m_iZone < 3 && bHeavy && m_tGSState == GONARCHSTATE_PHASE1_MAPA ) )
			{
				int nMinZone = ( GetHealth() >= GetMaxHealth() * 0.7f ) ? 1 : 0;
				if ( ( !bInterrupted || !bHeavy ) && nRandom > 50 && nMinZone < myParams.m_iZone )
				{
					ClearCondition( COND_HEAVY_DAMAGE );
					ClearCondition( COND_GONARCH_FLINCH );
				}
			}
			else
			{
				ClearCondition( COND_HEAVY_DAMAGE );
				ClearCondition( COND_GONARCH_FLINCH );
			}
		}
	}

	if ( HasCondition( COND_HEAVY_DAMAGE ) )
	{
		myParams.m_flHPLost = 0;
	}

	return nDamageTaken;
}

int CNPC_Gonarch::OnTakeDamage_Dying( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Dying( a0 );
}

int CNPC_Gonarch::OnTakeDamage_Dead( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Dead( a0 );
}

bool CNPC_Gonarch::ShouldGib( CTakeDamageInfo const& a0 )
{
	return true;
}

CAI_Navigator * CNPC_Gonarch::CreateNavigator()
{
	return new CNavigator( this );
}

void CNPC_Gonarch::GatherConditions()
{
	static int idMortar = -1;
	if ( idMortar < 0 )
		idMortar = LookupAttachment( "top_spit" );

	static int idBallSpit = -1;
	if ( idBallSpit < 0 )
		idBallSpit = LookupAttachment( "ball_spit" );

	static int idBallSpitWave = -1;
	if ( idBallSpitWave < 0 )
		idBallSpitWave = LookupAttachment( "ball_spit_wave" );

	BaseClass::GatherConditions();

	CBaseEntity *pEnemy = GetEnemy();
	myParams.m_flEnemyDist = FLT_MAX;

	// Forget attacks that left their window
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		myParams.m_AttackTimers[i].Update();
	}

	ClearCondition( COND_GONARCH_SPIT );
	ClearCondition( COND_GONARCH_SPIT_INVALID_DIRECTION );
	ClearCondition( COND_GONARCH_SPIT_TOO_CLOSE );
	ClearCondition( COND_GONARCH_BALLSPIT );
	ClearCondition( COND_GONARCH_BALLSPIT_INVALID_DIRECTION );
	ClearCondition( COND_GONARCH_BALLSPIT_TOO_CLOSE );
	ClearCondition( COND_GONARCH_BALLSPIT_WAVE );
	ClearCondition( COND_GONARCH_BALLSPIT_WAVE_INVALID_DIRECTION );
	ClearCondition( COND_GONARCH_BALLSPIT_WAVE_TOO_CLOSE );
	ClearCondition( COND_GONARCH_ZONE_CHANGED );
	ClearCondition( COND_GONARCH_SHOCK_WAVE );
	ClearCondition( COND_GONARCH_INTERRUPT_SPECIAL );

	if ( m_tGSState != GONARCHSTATE_IDLE_FOREVER && m_bEnableSpecialInterrupt && gpGlobals->curtime > m_fSpecialInterruptTime )
	{
		m_bEnableSpecialInterrupt = false;
		SetCondition( COND_GONARCH_INTERRUPT_SPECIAL );
	}

	int iOldZone = myParams.m_iZone;

	float flSpitRangeMin = sk_gonarch_spit_range_min.GetFloat();
	float flBallSpitRangeMin = sk_gonarch_ballspit_range_min.GetFloat();
	float flBallSpitWaveRangeMin = sk_gonarch_ballspitwave_range_min.GetFloat();
	float flSpitRangeMax = sk_gonarch_spit_range_min.GetFloat();
	float flBallSpitRangeMax = sk_gonarch_ballspit_range_max.GetFloat();
	float flBallSpitWaveRangeMax = sk_gonarch_ballspitwave_range_max.GetFloat();

	if ( m_tGSState == GONARCHSTATE_MAPB_CLIFF )
	{
		flSpitRangeMin = 1.0f;
		if ( !pEnemy )
		{
			SetEnemy( UTIL_GetLocalPlayer() );
			pEnemy = UTIL_GetLocalPlayer();
		}
	}

	if ( m_tGSState == GONARCHSTATE_FINAL_ARENA_3 || m_bPlayerInHealingPool )
	{
		SetEnemy( UTIL_GetLocalPlayer() );
		pEnemy = UTIL_GetLocalPlayer();
		flSpitRangeMin = 1.0f;
	}

	if ( pEnemy )
	{
		myParams.m_flEnemyDist = EnemyDistance( pEnemy );
		myParams.m_iZone = 4;

		if ( m_tGSState == GONARCHSTATE_FINAL_ARENA || m_tGSState == GONARCHSTATE_NOT_USED )
		{
			if ( myParams.m_flEnemyDist < dev_gn_fa_zone4.GetFloat() )
			{
				myParams.m_iZone = 3;
				if ( myParams.m_flEnemyDist < dev_gn_fa_zone3.GetFloat() )
				{
					myParams.m_iZone = 2;
					if ( myParams.m_flEnemyDist < dev_gn_fa_zone2.GetFloat() )
					{
						myParams.m_iZone = 1;
						if ( myParams.m_flEnemyDist < dev_gn_fa_zone1.GetFloat() )
						{
							myParams.m_iZone = 0;
						}
					}
				}
			}

			flSpitRangeMin = sk_gonarch_spit_range_min_fa.GetFloat();
			flBallSpitRangeMin = sk_gonarch_ballspit_range_min_fa.GetFloat();
			flBallSpitWaveRangeMin = sk_gonarch_ballspitwave_range_min_fa.GetFloat();
			flSpitRangeMax = sk_gonarch_spit_range_min_fa.GetFloat();
			flBallSpitRangeMax = sk_gonarch_ballspit_range_max_fa.GetFloat();
			flBallSpitWaveRangeMax = sk_gonarch_ballspitwave_range_max_fa.GetFloat();
		}
		else
		{
			if ( myParams.m_flEnemyDist < dev_gn_zone4.GetFloat() )
			{
				myParams.m_iZone = 3;
				if ( myParams.m_flEnemyDist < dev_gn_zone3.GetFloat() )
				{
					myParams.m_iZone = 2;
					if ( myParams.m_flEnemyDist < dev_gn_zone2.GetFloat() )
					{
						myParams.m_iZone = 1;
						if ( myParams.m_flEnemyDist < dev_gn_zone1.GetFloat() )
						{
							myParams.m_iZone = 0;
						}
					}
				}
			}
		}

		if ( iOldZone != myParams.m_iZone )
		{
			SetCondition( COND_GONARCH_ZONE_CHANGED );
		}

		float flShockWaveRange = sk_gonarch_shockwave_range.GetFloat();
		if ( m_tGSState == GONARCHSTATE_FINAL_ARENA || m_tGSState == GONARCHSTATE_FINAL_ARENA_3 )
		{
			flShockWaveRange = sk_gonarch_shockwave_range_fa.GetFloat();
		}
		if ( m_tGSState == GONARCHSTATE_CRYSTALCAVE_MAPC || m_tGSState == GONARCHSTATE_CHASE_MAPC )
		{
			flShockWaveRange = sk_gonarch_shockwave_range_mapc_chase.GetFloat();
		}
		if ( m_tGSState == GONARCHSTATE_PHASE2_CHASEMAP )
		{
			flShockWaveRange = sk_gonarch_shockwave_range_mapb_chase.GetFloat();
		}

		if ( m_tGSState == GONARCHSTATE_SHOCK_WAVE ||
			 ( myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].CanAttack() && myParams.m_flEnemyDist < sk_gonarch_shockwave_range.GetFloat() ) )
		{
			SetCondition( COND_GONARCH_SHOCK_WAVE );
		}
		else
		{
			ClearCondition( COND_GONARCH_SHOCK_WAVE );
		}

		if ( myParams.m_AttackTimers[GON_ATK_SPIT].CanAttack() && myParams.m_flEnemyDist > flSpitRangeMin && myParams.m_flEnemyDist < sk_gonarch_spit_range_max.GetFloat() )
		{
			bool bSpit;
			if ( m_tGSState == GONARCHSTATE_MAPB_CLIFF )
			{
#ifdef BMS_WIN32_SERVER
				Vector vecOffset = pEnemy->GetAbsOrigin() - GetAbsOrigin();
				VectorNormalize( vecOffset );
				bSpit = CalculateSpitLocationOffset( idMortar, pEnemy->GetAbsOrigin(), vecOffset * -200.0f, m_vecUnknown75a4[0], m_vecUnknown75ec[0], m_vSpitVelocity[0] );
#else
				bSpit = CalculateSpitLocationOffset( idMortar, pEnemy->GetAbsOrigin(), ( pEnemy->GetAbsOrigin() - GetAbsOrigin() ).Normalized() * -200.0f, m_vecUnknown75a4[0], m_vecUnknown75ec[0], m_vSpitVelocity[0] );
#endif
			}
			else
			{
				bSpit = CalculateSpitLocation( idMortar, pEnemy->GetAbsOrigin(), m_vecUnknown75a4[0], m_vecUnknown75ec[0], m_vSpitVelocity[0] );
			}

			if ( bSpit )
			{
				SetCondition( COND_GONARCH_SPIT );
			}
			else
			{
				ClearCondition( COND_GONARCH_SPIT );
				SetCondition( COND_GONARCH_SPIT_INVALID_DIRECTION );
			}
		}
		else if ( myParams.m_flEnemyDist < flSpitRangeMin )
		{
			SetCondition( COND_GONARCH_SPIT_TOO_CLOSE );
		}

		if ( myParams.m_AttackTimers[GON_ATK_BALLSPIT].CanAttack() && myParams.m_flEnemyDist > flBallSpitRangeMin && myParams.m_flEnemyDist < sk_gonarch_ballspit_range_max.GetFloat() )
		{
			if ( !CalculateBallSpitLocation( idBallSpit, pEnemy, m_vecUnknown7610[0], m_vecUnknown7610[2], m_vecUnknown7610[1] ) )
			{
				ClearCondition( COND_GONARCH_BALLSPIT );
				SetCondition( COND_GONARCH_BALLSPIT_INVALID_DIRECTION );
			}
			else
			{
				SetCondition( COND_GONARCH_BALLSPIT );
			}
		}
		else if ( myParams.m_flEnemyDist < flBallSpitRangeMin )
		{
			SetCondition( COND_GONARCH_BALLSPIT_TOO_CLOSE );
		}

		if ( m_tGSState == GONARCHSTATE_BALL_WAVE ||
			 ( myParams.m_AttackTimers[GON_ATK_BALLSPITWAVE].CanAttack() && myParams.m_flEnemyDist > flBallSpitWaveRangeMin && myParams.m_flEnemyDist < sk_gonarch_ballspitwave_range_max.GetFloat() ) )
		{
			if ( !CalculateBallWaveLocation2( idBallSpitWave, pEnemy, m_vecUnknown7634[0], m_vecUnknown7634[2], m_vecUnknown7634[1] ) )
			{
				ClearCondition( COND_GONARCH_BALLSPIT_WAVE );
				SetCondition( COND_GONARCH_BALLSPIT_WAVE_INVALID_DIRECTION );
			}
			else
			{
				SetCondition( COND_GONARCH_BALLSPIT_WAVE );
			}
		}
		else if ( myParams.m_flEnemyDist < flBallSpitWaveRangeMin )
		{
			SetCondition( COND_GONARCH_BALLSPIT_WAVE_TOO_CLOSE );
		}

		// Make sure our physics target is still valid
		if ( m_hPhysicsTarget != NULL && !m_bPlayerInHealingPool )
		{
			// Update our current target to make sure it's still valid
			float flTargetDistSqr = ( m_hPhysicsTarget->WorldSpaceCenter() - m_vecPhysicsTargetStartPos ).LengthSqr();
			bool bTargetMoved = ( flTargetDistSqr > Square(30*12.0f) );
			bool bEnemyCloser = ( ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr() <= flTargetDistSqr );

			// Make sure this hasn't moved too far or that the player is now closer
			if ( bTargetMoved || bEnemyCloser )
			{
				ClearCondition( COND_GONARCH_PHYSICS_TARGET );
				SetCondition( COND_GONARCH_PHYSICS_TARGET_INVALID );
				m_hPhysicsTarget = NULL;
				return;
			}
			else
			{
				SetCondition( COND_GONARCH_PHYSICS_TARGET );
				ClearCondition( COND_GONARCH_PHYSICS_TARGET_INVALID );
			}

			if ( g_debug_gonarch.GetInt() == 3 )
			{
				NDebugOverlay::Cross3D( m_hPhysicsTarget->WorldSpaceCenter(), -Vector(32,32,32), Vector(32,32,32), 255, 255, 255, true, 1.0f );
			}
		}

		if ( !myParams.m_AttackTimers[GON_ATK_PHYSATTACK].CanAttack() )
		{
			ClearCondition( COND_GONARCH_PHYSICS_TARGET_CHASE );
			ClearCondition( COND_GONARCH_PHYSICS_TARGET );
			SetCondition( COND_GONARCH_PHYSICS_TARGET_INVALID );
			m_hPhysicsTarget = NULL;
		}

		// See if we can charge the target
		if ( myParams.m_AttackTimers[GON_ATK_CHARGE].CanAttack() && ShouldCharge( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), false ) )
		{
			SetCondition( COND_GONARCH_CAN_CHARGE );
		}
		else
		{
			ClearCondition( COND_GONARCH_CAN_CHARGE );
		}
	}

	if ( m_tGSState == GONARCHSTATE_SUMMON ||
		 ( myParams.m_AttackTimers[GON_ATK_SUMMON].CanAttack() && m_iNumLiveCrabs < myParams.m_iMaxLiveCrabs - 4 ) )
	{
		SetCondition( COND_GONARCH_CAN_SUMMON );
	}
	else
	{
		ClearCondition( COND_GONARCH_CAN_SUMMON );
	}

	if ( IsCurSchedule( SCHED_GONARCH_PHYSICS_ATTACK ) )
	{
		if ( gpGlobals->curtime > m_flWaitFinished )
		{
			ClearCondition( COND_GONARCH_PHYSICS_TARGET );
			SetCondition( COND_GONARCH_PHYSICS_TARGET_INVALID );
			m_hPhysicsTarget = NULL;
		}
	}

	ClearCondition( COND_GONARCH_CAN_ATTACK );
	if ( m_bPlayerInHealingPool && ( HasCondition( COND_GONARCH_SPIT ) || HasCondition( COND_GONARCH_BALLSPIT ) || HasCondition( COND_GONARCH_PHYSICS_TARGET ) ) )
	{
		SetCondition( COND_GONARCH_CAN_ATTACK );
	}

	if ( m_tGSState == GONARCHSTATE_GONA_RUN_TO_CAVE )
	{
		bool bAttack = HasCondition( COND_CAN_MELEE_ATTACK1 );

		if ( gpGlobals->curtime > m_fTimeSinceChaseStarted )
		{
			if ( !GetEnemy() )
			{
				SetEnemy( UTIL_GetLocalPlayer() );
				pEnemy = GetEnemy();
			}

			if ( myParams.m_flHPLost > sk_gonarch_hp_tracker_threashold.GetFloat() )
			{
				bAttack = RandomInt( 0, 100 ) > 70;
			}

			if ( HasCondition( COND_HEAVY_DAMAGE ) )
			{
				bAttack = RandomInt( 0, 100 ) > 80;
			}

			Vector vecEnemyPos = pEnemy->GetAbsOrigin();
			Vector vecDelta = vecEnemyPos - GetAbsOrigin();
			vecDelta.z = 0;
			float flDist = vecDelta.Length();
			if ( flDist < dev_gn_mapA_force_attack_dist.GetFloat() )
			{
				bAttack = true;
			}

#ifdef BMS_WIN32_SERVER
			vecDelta = vecDelta.Normalized();
#else
			VectorNormalize( vecDelta );
#endif

			Vector vecForward;
			GetVectors( &vecForward, NULL, NULL );
			VectorNormalize( vecForward );

			if ( DotProduct( vecForward, vecDelta ) > 0.70710678f )
			{
				if ( flDist < dev_gn_mapA_force_attack_dist_max.GetFloat() )
				{
					bAttack = true;
				}
			}
		}

		if ( bAttack )
		{
			SetCondition( COND_GONARCH_SHOULD_ATTACK_MAPA_CAVES );
		}
	}
}

void CNPC_Gonarch::PrescheduleThink()
{
	if ( dev_gonarch_State.GetInt() >= 0 )
	{
		m_tGSState = dev_gonarch_State.GetInt();
		dev_gonarch_State.SetValue( -1 );

		if ( m_tGSState == GONARCHSTATE_MAPB_CLIFF )
		{
			if ( !GetEnemy() )
			{
				SetEnemy( UTIL_GetLocalPlayer() );
			}
		}
#line 2129

		SetupStateData( (GONARCHSTATE_t)m_tGSState );
	}

	if ( dev_gonarch_slap.GetInt() >= 0 )
	{
		CTakeDamageInfo info( UTIL_GetLocalPlayer(), UTIL_GetLocalPlayer(), FLT_MAX, DMG_DIRECT );
		TakeDamage( info );
		dev_gonarch_slap.SetValue( -1 );
	}

	if ( dev_gonarch_force_god_mode.GetInt() != -1 )
	{
		m_bGodMode = dev_gonarch_force_god_mode.GetInt() != 0;
		dev_gonarch_force_god_mode.SetValue( -1 );
	}

	if ( dev_gonarch_healing_island_state.GetInt() != -1 )
	{
		if ( dev_gonarch_healing_island_state.GetInt() == 1 )
		{
			m_bPlayerInHealingPool = true;
			m_fPlayerInHealingPool_Time = gpGlobals->curtime + dev_gonarch_healing_island_run_away_time.GetFloat();
			m_nPlayerInHealingPool_DmgCounter = 0;
		}
		else
		{
			m_bPlayerInHealingPool = false;
			m_fPlayerInHealingPool_Time = 0;
			m_nPlayerInHealingPool_DmgCounter = 0;
		}
		dev_gonarch_healing_island_state.SetValue( -1 );
	}

	if ( m_bTouchKillActive && m_tGSState != GONARCHSTATE_PHASE2_CHASEMAP && m_tGSState != GONARCHSTATE_CHASE_MAPC && m_tGSState != GONARCHSTATE_CRYSTALCAVE_MAPC )
	{
		CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
		float flDist = ( GetAbsOrigin() - pPlayer->GetAbsOrigin() ).Length();
		if ( flDist < sk_gonarch_touchkill_radius.GetFloat() )
		{
			CTakeDamageInfo info( this, this, FLT_MAX, DMG_CRUSH );
			UTIL_GetLocalPlayer()->TakeDamage( info );
		}
	}

	BaseClass::PrescheduleThink();

	if ( myParams.m_bHeavyDmgInterruptDisable )
	{
		if ( gpGlobals->curtime > myParams.m_fHeavyDmgInterruptTime || !myParams.m_bUnknown35 )
		{
			myParams.m_bHeavyDmgInterruptDisable = false;
		}
	}

	// Don't do anything after death
	if ( m_NPCState == NPC_STATE_DEAD )
		return;

	// Automatically update our physics target when chasing enemies
	if ( m_tGSState == GONARCHSTATE_CHASE_MAPC )
	{
		ClearCondition( COND_GONARCH_PHYSICS_TARGET );
		m_hPhysicsTarget = NULL;
	}
	else if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || 
		 IsCurSchedule( SCHED_GONARCH_PATROL_RUN ) ||
		 IsCurSchedule( SCHED_GONARCH_CANT_ATTACK ) ||
		 IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) ||
		 IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR ) )
	{
		bool bCheckAlongLine = ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) );
		UpdatePhysicsTarget( bCheckAlongLine, (250*12), true, true, DOT_45DEGREE, (40*12), true );
	}
	else if ( !IsCurSchedule( SCHED_GONARCH_PHYSICS_ATTACK ) )
	{
		ClearCondition( COND_GONARCH_PHYSICS_TARGET );
		m_hPhysicsTarget = NULL;
	}

	UpdateHead();

	if ( ( m_flGroundSpeed <= 0.0f ) )
	{
		if ( m_bStopped == false )
		{
			StartSounds();

			float duration = random->RandomFloat( 2.0f, 8.0f );

			ENVELOPE_CONTROLLER.SoundChangeVolume( m_pBreathSound, 0.0f, duration );
			ENVELOPE_CONTROLLER.SoundChangePitch( m_pBreathSound, random->RandomInt( 40, 60 ), duration );
			
			ENVELOPE_CONTROLLER.SoundChangeVolume( m_pGrowlIdleSound, 0.0f, duration );
			ENVELOPE_CONTROLLER.SoundChangePitch( m_pGrowlIdleSound, random->RandomInt( 120, 140 ), duration );

			m_flBreathTime = gpGlobals->curtime + duration - (duration*0.75f);
		}
		
		m_bStopped = true;

		if ( m_flBreathTime < gpGlobals->curtime )
		{
			StartSounds();

			ENVELOPE_CONTROLLER.SoundChangeVolume( m_pGrowlIdleSound, random->RandomFloat( 0.2f, 0.3f ), random->RandomFloat( 0.5f, 1.0f ) );
			ENVELOPE_CONTROLLER.SoundChangePitch( m_pGrowlIdleSound, random->RandomInt( 80, 120 ), random->RandomFloat( 0.5f, 1.0f ) );

			m_flBreathTime = gpGlobals->curtime + random->RandomFloat( 1.0f, 8.0f ) * 10.0f;
		}
	}
	else
	{
		if ( m_bStopped ) 
		{
			StartSounds();

			ENVELOPE_CONTROLLER.SoundChangeVolume( m_pBreathSound, 0.6f, random->RandomFloat( 2.0f, 4.0f ) );
			ENVELOPE_CONTROLLER.SoundChangePitch( m_pBreathSound, random->RandomInt( 140, 160 ), random->RandomFloat( 2.0f, 4.0f ) );

			ENVELOPE_CONTROLLER.SoundChangeVolume( m_pGrowlIdleSound, 0.0f, 1.0f );
			ENVELOPE_CONTROLLER.SoundChangePitch( m_pGrowlIdleSound, random->RandomInt( 90, 110 ), 0.2f );
		}

		m_bStopped = false;
	}

	// Put danger sounds out in front of us
	for ( int i = 0; i < 3; i++ )
	{
		CSoundEnt::InsertSound( SOUND_DANGER, WorldSpaceCenter() + ( BodyDirection3D() * 128 * (i+1) ), 128, 0.1f, this );		
	}

	// compute and if necessary transmit the bleeding level for the particle effect
	m_iBleedingLevel = GetBleedingLevel();
}

int CNPC_Gonarch::SelectSchedule()
{
	if ( m_NPCState != NPC_STATE_COMBAT )
	{
		BaseClass::SelectSchedule();
	}

	if ( m_hMortarSpitTarget )
		return SCHED_GONARCH_SPIT_AT_TARGET;

	if ( m_tGSState != GONARCHSTATE_GONA_RUN_TO_CAVE && m_hChaseTarget )
		return SCHED_GONARCH_CHASE_TARGET;

	if ( IsCurSchedule( SCHED_GONARCH_CHARGE_TARGET ) || IsCurSchedule( SCHED_GONARCH_FIND_CHARGE_POSITION ) )
	{
		m_bGodMode = false;
	}

	static bool bHealingFirst = true;

	if ( m_iDeathTaunt == 1 )
		return SCHED_GONARCH_TAUNT_ON_DEATH;

	if ( m_bPlayerInHealingPool && m_tGSState >= GONARCHSTATE_PHASE1_MAPA && m_tGSState <= GONARCHSTATE_CUSTOM_AI )
	{
		bool bFirst = bHealingFirst;
		bHealingFirst = false;
		return SelectScheduleHealingIsland( bFirst );
	}

	bHealingFirst = true;

	static int idMortar = -1;
	if ( idMortar < 0 )
		idMortar = LookupAttachment( "top_spit" );

	static int idBallSpit = -1;
	if ( idBallSpit < 0 )
		idBallSpit = LookupAttachment( "ball_spit" );

	static int idBallSpitWave = -1;
	if ( idBallSpitWave < 0 )
		idBallSpitWave = LookupAttachment( "ball_spit_wave" );

	switch ( m_tGSState )
	{
	case GONARCHSTATE_BALL_SPIT:
		if ( gpGlobals->curtime > m_fSpecialInterruptTime )
		{
			CalculateBallSpitLocation( idBallSpit, UTIL_GetLocalPlayer(), m_vecUnknown7610[0], m_vecUnknown7610[2], m_vecUnknown7610[1] );
			m_fSpecialInterruptTime = gpGlobals->curtime + sk_gonarch_special_mode_ballspit_cooldown.GetFloat();
			m_bEnableSpecialInterrupt = true;
			return SCHED_GONARCH_SPIT_BALLSACK;
		}
		return SCHED_GONARCH_IDLE_INTERRUPTABLE;

	case GONARCHSTATE_IDLE_FOREVER:
		return SCHED_GONARCH_IDLE_INTERRUPTABLE;

	case GONARCHSTATE_BALL_WAVE:
		if ( gpGlobals->curtime > m_fSpecialInterruptTime )
		{
			CalculateBallWaveLocation2( idBallSpitWave, UTIL_GetLocalPlayer(), m_vecUnknown7634[0], m_vecUnknown7634[2], m_vecUnknown7634[1] );
			m_fSpecialInterruptTime = gpGlobals->curtime + sk_gonarch_special_mode_ballwave_cooldown.GetFloat();
			m_bEnableSpecialInterrupt = true;
			return SCHED_GONARCH_SPIT_BALLSACK_WAVE;
		}
		return SCHED_GONARCH_IDLE_INTERRUPTABLE;

	case GONARCHSTATE_SUMMON:
		m_iNumLiveCrabs = 0;
		return SCHED_GONARCH_SUMMON;

	case GONARCHSTATE_IDLE:
		return SCHED_IDLE_STAND;

	case GONARCHSTATE_CHARGE:
		if ( gpGlobals->curtime > m_fSpecialInterruptTime )
		{
			m_fSpecialInterruptTime = gpGlobals->curtime + sk_gonarch_special_mode_charge_cooldown.GetFloat();
			m_bEnableSpecialInterrupt = true;
			return SCHED_GONARCH_CHARGE;
		}
		return SCHED_GONARCH_IDLE_INTERRUPTABLE;

	case GONARCHSTATE_CHASE:
		if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			return SCHED_GONARCH_MELEE_ATTACK1;

		if ( !IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) && !IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) )
			return SCHED_GONARCH_CHASE_ENEMY_TOLERANCE;

		return SCHED_GONARCH_TAUNT;

	case GONARCHSTATE_MORTAR:
		if ( gpGlobals->curtime > m_fSpecialInterruptTime )
		{
			bool bSpit = CalculateSpitLocation( idMortar, UTIL_GetLocalPlayer()->GetAbsOrigin(), m_vecUnknown75a4[0], m_vecUnknown75ec[0], m_vSpitVelocity[0] );
			m_fSpecialInterruptTime = gpGlobals->curtime + sk_gonarch_special_mode_spit_cooldown.GetFloat();
			m_bEnableSpecialInterrupt = true;
			return bSpit ? SCHED_GONARCH_SPIT_MORTAR_QUICK : SCHED_GONARCH_IDLE_INTERRUPTABLE;
		}
		return SCHED_GONARCH_IDLE_INTERRUPTABLE;

	case GONARCHSTATE_MORTAR_ACID:
		if ( gpGlobals->curtime > m_fSpecialInterruptTime )
		{
			bool bSpit = CalculateSpitLocation( idMortar, UTIL_GetLocalPlayer()->GetAbsOrigin(), m_vecUnknown75a4[0], m_vecUnknown75ec[0], m_vSpitVelocity[0] );
			m_fSpecialInterruptTime = gpGlobals->curtime + sk_gonarch_special_mode_spit_cooldown.GetFloat();
			m_bEnableSpecialInterrupt = true;
			return bSpit ? SCHED_GONARCH_SPIT_MORTAR_ACID : SCHED_GONARCH_IDLE_INTERRUPTABLE;
		}
		return SCHED_GONARCH_IDLE_INTERRUPTABLE;

	case GONARCHSTATE_MORTARSPAM:
		if ( gpGlobals->curtime > m_fSpecialInterruptTime )
		{
			bool bSpit = CalculateSpitLocation( idMortar, UTIL_GetLocalPlayer()->GetAbsOrigin(), m_vecUnknown75a4[0], m_vecUnknown75ec[0], m_vSpitVelocity[0] );
			m_fSpecialInterruptTime = gpGlobals->curtime + sk_gonarch_special_mode_spit_cooldown.GetFloat();
			m_bEnableSpecialInterrupt = true;
			return bSpit ? SCHED_GONARCH_SPIT_MORTAR_SPAM : SCHED_GONARCH_IDLE_INTERRUPTABLE;
		}
		return SCHED_GONARCH_IDLE_INTERRUPTABLE;

	case GONARCHSTATE_SHOCK_WAVE:
		return SCHED_GONARCH_SHOCK_WAVE;

	case GONARCHSTATE_PHYSX:
		if ( HasCondition( COND_GONARCH_PHYSICS_TARGET ) )
			return SCHED_GONARCH_PHYSICS_ATTACK;
		return SCHED_IDLE_STAND;

	case GONARCHSTATE_PHYSX2:
		{
			PhysicsObjectCriteria_t	criteria;
			criteria.bPreferObjectsAlongTargetVector = false;
			criteria.flNearRadius = (40*12);
			criteria.flRadius = (250*12);
			criteria.flTargetCone = -1.0f;
			criteria.pTarget = GetEnemy();
			criteria.vecCenter = GetAbsOrigin();

			CBaseEntity *pTarget = FindPhysicsObjectTarget( criteria );
			if ( pTarget == NULL )
			{
				if ( !GetEnemy() )
					return SCHED_IDLE_STAND;

				// Use the same criteria, but search near the target instead of us
				criteria.vecCenter = GetEnemy()->GetAbsOrigin();
				pTarget = FindPhysicsObjectTarget( criteria );
				if ( pTarget == NULL )
					return SCHED_IDLE_STAND;
			}

			// If we found one, we'll want to attack it
			m_hPhysicsTarget = pTarget;
			SetCondition( COND_GONARCH_PHYSICS_TARGET );
			m_vecPhysicsTargetStartPos = m_hPhysicsTarget->WorldSpaceCenter();

			// Tell any squadmates I'm going for this item so they don't as well
			if ( GetSquad() != NULL )
			{
				GetSquad()->BroadcastInteraction( g_interactionGonarchFoundPhysicsObject, (void *)((CBaseEntity *)m_hPhysicsTarget), this );
			}

			return SCHED_GONARCH_PHYSICS_ATTACK;
		}

	case GONARCHSTATE_INTRO:
		if ( !m_bUnknown7678 )
		{
			if ( EnemyDistance( UTIL_GetLocalPlayer() ) < 1600.0f )
			{
				m_bUnknown7678 = true;
				return SelectScheduleIntro();
			}
			return SCHED_IDLE_STAND;
		}
		return SelectScheduleIntro();

	case GONARCHSTATE_PHASE2_CHASEMAP:
		return SelectScheduleChase();

	case GONARCHSTATE_CUSTOM_AI:
		return SelectScheduleDefault2();

	case GONARCHSTATE_FINAL_ARENA:
		return SelectScheduleFinalArena();

	case GONARCHSTATE_NOT_USED:
		return SelectScheduleFinalArena2();

	case GONARCHSTATE_FINAL_ARENA_3:
		return SelectScheduleFinalArena3();

	case GONARCHSTATE_MAPB_CLIFF:
		return SelectScheduleMapBCliff();

	case GONARCHSTATE_CRYSTALCAVE_MAPC:
		return SelectScheduleMapCCrystalCaves();

	case GONARCHSTATE_CHASE_MAPC:
		return SelectScheduleMapCChase();

	case GONARCHSTATE_GONA_RUN_TO_CAVE:
		return SelectScheduleMapACaveRun();

	case GONARCHSTATE_PHASE1_MAPA:
	default:
		return SelectScheduleDefault();
	}
}

int CNPC_Gonarch::SelectFailSchedule( int a0, int a1, int a2 )
{
	const char *pszSchedule = GetSchedule( a0 ) ? GetSchedule( a0 )->GetName() : "";

	if ( m_iDeathTaunt == 1 )
	{
		m_iDeathTaunt = 0;
		return SCHED_GONARCH_TAUNT_ON_DEATH;
	}

	if ( m_iDeathTaunt == 2 )
	{
		m_iDeathTaunt = 0;
		return SCHED_GONARCH_TEABAG_ON_DEATH;
	}

	if ( a0 == SCHED_GONARCH_TEABAG_ON_DEATH || a0 == SCHED_GONARCH_TAUNT_ON_DEATH )
	{
		if ( m_tGSState == GONARCHSTATE_PHASE1_MAPA || m_tGSState == GONARCHSTATE_FINAL_ARENA || m_tGSState == GONARCHSTATE_CUSTOM_AI )
			return SCHED_GONARCH_TAUNT_DANCE;

		return SCHED_GONARCH_ROAR;
	}

	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

int CNPC_Gonarch::TranslateSchedule( int a0 )
{
	switch( a0 )
	{
	case SCHED_CHASE_ENEMY:
		return SCHED_GONARCH_CHASE_ENEMY;
		break;

	case SCHED_RANGE_ATTACK1:
		return SCHED_GONARCH_SPIT_MORTAR;
		break;
	}

	return BaseClass::TranslateSchedule( a0 );
}

void ApplyChargeDamage( CBaseEntity *pGonarch, CBaseEntity *pTarget, float flDamage );

void CNPC_Gonarch::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TAsk_GONARCH_ENTER_GOD_MODE:
		m_bGodMode = true;
		TaskComplete();
		break;

	case TAsk_GONARCH_LEAVE_GOD_MODE:
		m_bGodMode = false;
		TaskComplete();
		break;

	case TAsk_GONARCH_GESTURE_ADD:
		AddGesture( (Activity)(int)pTask->flTaskData, true );
		TaskComplete();
		break;

	case TAsk_GONARCH_GESTURE_ADD_WAIT:
		{
			int iLayer = AddGesture( (Activity)(int)pTask->flTaskData, true );
			if ( iLayer > 0 )
			{
				SetWait( GetLayerDuration( iLayer ) );
			}
			else
			{
				TaskFail( "npc_gonarch->Unable to allocate gesture \n" );
			}
			TaskComplete();
		}
		break;

	case TAsk_GONARCH_SIDESTEP_BALLSPIT:
		{
			bool bRight = random->RandomInt( 1, 100 ) > 50;
			for ( int i = 0; i < 2; i++ )
			{
				VMatrix matrix;
				MatrixFromAngles( GetAbsAngles(), matrix );
				Vector vecSide = matrix.GetLeft() * 1500.0f * ( bRight ? 1.0f : -1.0f );
				Vector vecTarget = GetAbsOrigin() + vecSide;
				CanMoveToPoint( Vector( 1, 0, 0 ), 1500, vecTarget );

				if ( GetNavigator()->SetGoal( AI_NavGoal_t( GOALTYPE_LOCATION, vecTarget, ACT_RUN, AIN_HULL_TOLERANCE ) ) )
				{
					GetNavigator()->SetMovementActivity( ACT_RUN );
					TaskComplete();
					break;
				}

				bRight = !bRight;
				TaskFail( FAIL_NO_ROUTE );
			}
		}
		break;

	case TAsk_GONARCH_SET_FLINCH_ACTIVITY:
		SetIdealActivity( (Activity) m_nFlinchActivity );
		break;

	case TAsk_GONARCH_SET_FLINCH_ACTIVITY_QUICK:
		SetIdealActivity( (Activity) m_nFlinchActivityQuick );
		break;

	case TAsk_GONARCH_SUMMON:
		SummonCrabs( false );
		m_OnSummon.FireOutput( this, this, 0 );
		TaskComplete();
		break;

	case TAsk_GONARCH_SHOVE_PHYSOBJECT:
		{
			if ( ( m_hPhysicsTarget == NULL ) || ( GetEnemy() == NULL ) )
			{
				TaskFail( "Tried to shove a NULL physics target!\n" );
				break;
			}
			
			//Get the direction and distance to our thrown object
			Vector	dirToTarget = ( m_hPhysicsTarget->WorldSpaceCenter() - WorldSpaceCenter() );
			float	distToTarget = VectorNormalize( dirToTarget );
			dirToTarget.z = 0;

			//Validate it's still close enough to shove
			//FIXME: Real numbers
			if ( distToTarget > 256.0f )
			{
				RememberFailedPhysicsTarget( m_hPhysicsTarget );
				m_hPhysicsTarget = NULL;

				TaskFail( "Shove target moved\n" );
				break;
			}

			//Validate its offset from our facing
			float targetYaw = UTIL_VecToYaw( dirToTarget );
			float offset = AngleDiff( targetYaw, UTIL_AngleMod( GetLocalAngles().y ) );

			if ( fabs( offset ) > 55 )
			{
				RememberFailedPhysicsTarget( m_hPhysicsTarget );
				m_hPhysicsTarget = NULL;

				TaskFail( "Shove target off-center\n" );
				break;
			}

			//Blend properly
			SetPoseParameter( m_poseThrow, offset );

			//Start playing the animation
			SetActivity( (Activity) ACT_GONARCH_SHOVE_PHYSOBJECT );
		}
		break;

	case TAsk_GONARCH_FIND_PHYSOBJECT:
		{
			// Force the gonarch to find a physobject
			m_flPhysicsCheckTime = 0;
			UpdatePhysicsTarget( false, (100*12), true, true, GONARCH_OBJECTFINDING_FOV, 420, true );
			if ( m_hPhysicsTarget )
			{
				TaskComplete();
			}
			else
			{
				TaskFail( "Failed to find a physobject.\n" );
			}
		}
		break;

	case TAsk_GONARCH_GET_PATH_TO_PHYSOBJECT:
		{
			if ( ( m_hPhysicsTarget == NULL ) || ( GetEnemy() == NULL ) )
			{
				TaskFail( "Tried to find a path to NULL physics target!\n" );
				break;
			}
			
			Vector vecGoalPos = m_vecPhysicsHitPosition; 
			AI_NavGoal_t goal( GOALTYPE_LOCATION, vecGoalPos, ACT_RUN );

			if ( GetNavigator()->SetGoal( goal ) )
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hPhysicsTarget->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( m_hPhysicsTarget->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
				}

				// Face the enemy
				GetNavigator()->SetArrivalDirection( GetEnemy() );
				TaskComplete();
			}
			else
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hPhysicsTarget->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( m_hPhysicsTarget->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
				}

				RememberFailedPhysicsTarget( m_hPhysicsTarget );
				m_hPhysicsTarget = NULL;
				TaskFail( "Unable to navigate to physics attack target!\n" );
				break;
			}

			m_flWaitFinished = gpGlobals->curtime + 10.0f;
		}
		break;

	case TAsk_GONARCH_FIND_COVER_HINT_NODE:
		{
			if ( m_CoverPositionsHI.Count() <= 0 )
			{
				BaseClass::StartTask( pTask );
				break;
			}

			Vector vecGoalPos;
			vecGoalPos = m_CoverPositionsHI[0];
			AI_NavGoal_t goal( GOALTYPE_LOCATION, vecGoalPos, ACT_RUN );
			if ( GetNavigator()->SetGoal( goal ) )
			{
				GetNavigator()->SetArrivalDirection( GetEnemy() );
				TaskComplete();
			}
			else
			{
				TaskFail( "Unable to navigate to COVER Target target!\n" );
			}
		}
		break;

	case TAsk_GONARCH_GET_PATH_TO_TAUNTNODE:
		{
			Vector vecOrigin = GetAbsOrigin();
			CBaseEntity *pEntity = NULL;
			CBaseEntity *pNearest = NULL;
			float flNearestDist = FLT_MAX;
			while ( ( pEntity = GetNextTauntNode( pEntity ) ) != NULL )
			{
				float flDist = vecOrigin.DistToSqr( pEntity->GetAbsOrigin() );
				if ( flDist < flNearestDist )
				{
					flNearestDist = flDist;
					pNearest = pEntity;
				}
			}

			if ( pNearest == NULL )
			{
				TaskFail( "TAsk_GONARCH_GET_PATH_TO_TAUNTNODE - Tried to find a path to NULL Taunt Node target!\n" );
				break;
			}

			Vector vecGoalPos = pNearest->GetAbsOrigin();
			AI_NavGoal_t goal( GOALTYPE_LOCATION, vecGoalPos, ACT_RUN );

			if ( GetNavigator()->SetGoal( goal ) )
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hPhysicsTarget->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( m_hPhysicsTarget->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
				}

				GetNavigator()->SetArrivalDirection( GetEnemy() );
				TaskComplete();
			}
			else
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hPhysicsTarget->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( m_hPhysicsTarget->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
				}

				TaskFail( "TAsk_GONARCH_GET_PATH_TO_TAUNTNODE - Unable to navigate to Taunt Node target!\n" );
				break;
			}
		}
		break;

	case TAsk_GONARCH_GET_PATH_TO_TEABAG_POS:
		{
			CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
			Vector vecGoalPos = pPlayer->GetAbsOrigin();
			AI_NavGoal_t goal( GOALTYPE_LOCATION, vecGoalPos, ACT_RUN );

			if ( GetNavigator()->SetGoal( goal ) )
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hPhysicsTarget->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( m_hPhysicsTarget->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
				}

				GetNavigator()->SetArrivalDirection( GetEnemy() );
				TaskComplete();
			}
			else
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hPhysicsTarget->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( m_hPhysicsTarget->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
				}

				TaskFail( "TAsk_GONARCH_GET_PATH_TO_TEABAG_POS - Unable to navigate to Taunt Node target!\n" );
				break;
			}
		}
		break;

	case TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_ENABLE:
		myParams.m_bHeavyDmgInterruptDisable = false;
		TaskComplete();
		break;

	case TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE:
		if ( myParams.m_bUnknown35 )
		{
			if ( !myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable && !IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR ) )
			{
				myParams.m_bHeavyDmgInterruptDisable = true;
				if ( pTask->flTaskData >= 0 )
				{
					myParams.m_fHeavyDmgInterruptTime = gpGlobals->curtime + pTask->flTaskData;
				}
				else
				{
					myParams.m_fHeavyDmgInterruptTime = gpGlobals->curtime + 99999.0f;
				}
			}
		}
		else
		{
			myParams.m_bHeavyDmgInterruptDisable = false;
		}
		TaskComplete();
		break;

	case TAsk_GONARCH_GET_PATH_TO_Chase_TARGET:
		{
			if ( m_hChaseTarget == NULL )
			{
				TaskFail( "Tried to find a path to NULL CHASE target!\n" );
				break;
			}

			Vector vecGoalPos = m_hChaseTarget->GetAbsOrigin();
			AI_NavGoal_t goal( GOALTYPE_LOCATION, vecGoalPos, ACT_RUN );
			if ( IsCurSchedule( SCHED_GONARCH_CHASE_TARGET_LOWER_ARENA ) )
			{
				goal.tolerance = 50;
			}

			if ( GetNavigator()->SetGoal( goal ) )
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hChaseTarget->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( m_hChaseTarget->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
				}

				GetNavigator()->SetArrivalDirection( GetEnemy() );
				TaskComplete();
			}
			else
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hChaseTarget->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( m_hChaseTarget->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
				}

				TaskFail( "Unable to navigate to CHASE target!\n" );
				break;
			}
		}
		break;

	case TAsk_GONARCH_CLEAR_Chase_TARGET:
		if ( m_bChseTargetClear )
		{
			m_hChaseTarget = NULL;
		}
		m_bChseTargetClear = false;
		if ( m_bGodMode && IsCurSchedule( SCHED_GONARCH_CHASE_TARGET_LOWER_ARENA ) )
		{
			m_bGodMode = false;
		}
		TaskComplete();
		break;

	case TAsk_GONARCH_CALCULATE_MORTAR_FRACTAL_TARGETS:
		CalculateMortarFractalTargets();
		TaskComplete();
		break;

	case TAsk_GONARCH_START_TIMED_COVER:
		m_fHidingTime = dev_gn_healing_forced_cove_time.GetFloat() + gpGlobals->curtime;
		TaskComplete();
		break;

	case TAsk_GONARCH_GET_PATH_TO_ATTACK_NODES:
		{
			if ( m_AttackPositionsHI.Count() <= 0 )
			{
				BaseClass::StartTask( pTask );
				break;
			}

			Vector vecGoalPos;
			vecGoalPos = m_AttackPositionsHI[ RandomInt( 0, m_AttackPositionsHI.Count() - 1 ) ];
			AI_NavGoal_t goal( GOALTYPE_LOCATION, vecGoalPos, ACT_RUN );
			if ( GetNavigator()->SetGoal( goal ) )
			{
				GetNavigator()->SetArrivalDirection( GetEnemy() );
				TaskComplete();
			}
			else
			{
				TaskFail( "Unable to navigate to Attack Point Target target!\n" );
			}
		}
		break;

	case TAsk_GONARCH_RESET_DEATH_TAUNTS:
		m_iDeathTaunt = 0;
		TaskComplete();
		break;

	case TAsk_GONARCH_GET_PATH_TO_MAPA_CAVES:
		{
			if ( m_hChaseTargetGonACave == NULL )
			{
				TaskFail( "Tried to find a path to NULL ChaseTargetGonACave target!\n" );
				break;
			}

			Vector vecGoalPos = m_hChaseTargetGonACave->GetAbsOrigin();
			AI_NavGoal_t goal( GOALTYPE_LOCATION, vecGoalPos, ACT_RUN );

			if ( GetNavigator()->SetGoal( goal ) )
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hChaseTargetGonACave->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
					NDebugOverlay::Line( m_hChaseTargetGonACave->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
				}

				GetNavigator()->SetArrivalDirection( GetEnemy() );
				m_fTimeSinceChaseStarted = gpGlobals->curtime + dev_gn_mapA_min_chase_time.GetFloat();
				TaskComplete();
			}
			else
			{
				if ( g_debug_gonarch.GetInt() == 1 )
				{
					NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( vecGoalPos, m_hChaseTargetGonACave->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
					NDebugOverlay::Line( m_hChaseTargetGonACave->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 255, 0, 0, true, 2.0f );
				}

				TaskFail( "Unable to navigate to ChaseTargetGonACave target!\n" );
				break;
			}
		}
		break;

	case TAsk_GONARCH_CHARGE:
		{
			// HACK: Because the guard stops running his normal blended movement 
			//		 here, he also needs to remove his blended movement layers!
			GetMotor()->MoveStop();

			SetActivity( (Activity) ACT_GONARCH_CHARGE_START );
			m_bDecidedNotToStop = false;
		}
		break;

	case TAsk_GONARCH_CHARGE_QUICK:
		{
			GetMotor()->MoveStop();

			SetActivity( (Activity) ACT_GONARCH_CHARGE_START_QUICK );
			m_bDecidedNotToStop = false;
		}
		break;

	case TAsk_GONARCH_GET_PATH_TO_CHARGE_POSITION:
		{
			if ( !m_hChargeTargetPosition )
			{
				TaskFail( "Tried to find a charge position without one specified.\n" );
				break;
			}

			// Move to the charge position
			AI_NavGoal_t goal( GOALTYPE_LOCATION, m_hChargeTargetPosition->GetAbsOrigin(), ACT_RUN );
			if ( GetNavigator()->SetGoal( goal ) )
			{
				// We want to face towards the charge target
				Vector vecDir = m_hChargeTarget->GetAbsOrigin() - m_hChargeTargetPosition->GetAbsOrigin();
				VectorNormalize( vecDir );
				vecDir.z = 0;
				GetNavigator()->SetArrivalDirection( vecDir );
				TaskComplete();
			}
			else
			{
				m_hChargeTarget = NULL;
				m_hChargeTargetPosition = NULL;
				TaskFail( FAIL_NO_ROUTE );
			}
		}
		break;

	case TAsk_GONARCH_GET_CHASE_PATH_ENEMY_TOLERANCE:
		{
			// Chase the enemy, but allow local navigation to succeed if it gets within the goal tolerance
			GetNavigator()->SetLocalSucceedOnWithinTolerance( true );

			if ( GetNavigator()->SetGoal( GOALTYPE_ENEMY ) )
			{
				TaskComplete();
			}
			else
			{
				RememberUnreachable(GetEnemy());
				TaskFail(FAIL_NO_ROUTE);
			}

			GetNavigator()->SetLocalSucceedOnWithinTolerance( false );
		}
		break;

	case TAsk_GONARCH_OPPORTUNITY_THROW:
		TaskFail( "TAsk_GONARCH_OPPORTUNITY_THROW FAILED \n" );
		break;

	case TAsk_GONARCH_GET_PATH_TO_NEAREST_NODE:
		{
			if ( !GetEnemy() )
			{
				TaskFail( FAIL_NO_ENEMY );
				break;
			}

			// Find the nearest node to the enemy
			int node = GetNavigator()->GetNetwork()->NearestNodeToPoint( this, GetEnemy()->GetAbsOrigin(), false );
			CAI_Node *pNode = GetNavigator()->GetNetwork()->GetNode( node );
			if( pNode == NULL )
			{
				TaskFail( FAIL_NO_ROUTE );
				break;
			}

			Vector vecNodePos = pNode->GetPosition( GetHullType() );
			AI_NavGoal_t goal( GOALTYPE_LOCATION, vecNodePos, ACT_RUN );
			if ( GetNavigator()->SetGoal( goal ) )
			{
				GetNavigator()->SetArrivalDirection( GetEnemy() );
				TaskComplete();
				break;
			}


			TaskFail( FAIL_NO_ROUTE );
			break;
		}
		break;
	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

void CNPC_Gonarch::RunTask( const Task_t *pTask )
{
	switch (pTask->iTask)
	{
	case TAsk_GONARCH_SET_FLINCH_ACTIVITY:
	case TAsk_GONARCH_SET_FLINCH_ACTIVITY_QUICK:
		
		AutoMovement( );
		
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;

	case TAsk_GONARCH_SHOVE_PHYSOBJECT:
	case TAsk_GONARCH_OPPORTUNITY_THROW:
	
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}

		break;

	case TAsk_GONARCH_WAIT_TIMED_COVER:
		if ( gpGlobals->curtime > m_fHidingTime )
		{
			TaskComplete();
		}
		break;

	case TASK_WAIT_FOR_MOVEMENT:
	{
		if ( m_tGSState == GONARCHSTATE_PHASE2_CHASEMAP )
		{
			// See if we're going to run into anything soon
			ChargeLookAhead();

			if ( HasCondition(COND_CAN_MELEE_ATTACK1) )
			{
				CBaseEntity *pEntity = GetEnemy();

				if (pEntity && pEntity->IsPlayer())
				{
					EmitSound( "NPC_Gonarch.Shove" );

					if ( !IsPlayingGesture( (Activity) ACT_GONARCH_CHARGE_HIT ) )
					{
						RestartGesture( (Activity) ACT_GONARCH_CHARGE_HIT );
					}
					
					ChargeDamage( pEntity );
					
					pEntity->ApplyAbsVelocityImpulse( ( BodyDirection2D() * 400 ) + Vector( 0, 0, 200 ) );

					if ( !pEntity->IsAlive() && GetEnemy() == pEntity )
					{
						SetEnemy( NULL );
					}

					SetNextAttack( gpGlobals->curtime + 2.0f );
					SetActivity( (Activity) ACT_GONARCH_CHARGE_STOP );

					// We've hit something, so clear our miss count
					m_iChargeMisses = 0;
					AutoMovement();
					TaskComplete();
					return;
				}
			}
		}

		BaseClass::RunTask( pTask );

	}
	break;

	case TAsk_GONARCH_CHARGE:
	case TAsk_GONARCH_CHARGE_QUICK:
		{
			Activity eActivity = GetActivity();

			// See if we're trying to stop after hitting/missing our target
			if ( eActivity == ACT_GONARCH_CHARGE_STOP || eActivity == ACT_GONARCH_CHARGE_CRASH || eActivity == ACT_GONARCH_CHARGE_CRASH_QUICK ) 
			{
				m_hChargeTarget = NULL;

				if ( IsActivityFinished() )
				{
					myParams.m_AttackTimers[GON_ATK_CHARGE].DoAttack( 0 );
					TaskComplete();
					return;
				}

				// Still in the process of slowing down. Run movement until it's done.
				AutoMovement();
				return;
			}

			// Check for manual transition
			if ( ( eActivity == ACT_GONARCH_CHARGE_START || eActivity == ACT_GONARCH_CHARGE_START_QUICK ) && ( IsActivityFinished() ) )
			{
				SetActivity( (Activity) ACT_GONARCH_CHARGE_RUN );
				myParams.m_bHeavyDmgInterruptDisable = true;
			}

			// See if we're still running
			if ( eActivity == ACT_GONARCH_CHARGE_RUN || eActivity == ACT_GONARCH_CHARGE_START || eActivity == ACT_GONARCH_CHARGE_START_QUICK ) 
			{
				if ( HasCondition( COND_NEW_ENEMY ) || HasCondition( COND_LOST_ENEMY ) || HasCondition( COND_ENEMY_DEAD ) )
				{
					SetActivity( (Activity) ACT_GONARCH_CHARGE_STOP );
					return;
				}
				else 
				{
					if ( GetEnemy() != NULL )
					{
						Vector	goalDir = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() );
						VectorNormalize( goalDir );

						if ( DotProduct( BodyDirection2D(), goalDir ) < 0.2f )
						{
							m_iChargeMisses++;
							m_bDecidedNotToStop = false;
							SetActivity( (Activity) ACT_GONARCH_CHARGE_STOP );
						}
						else
						{
							m_bDecidedNotToStop = false;
						}
					}
				}
			}

			// Steer towards our target
			float idealYaw;
			if ( GetEnemy() == NULL )
			{
				idealYaw = GetMotor()->GetIdealYaw();
			}
			else
			{
				idealYaw = CalcIdealYaw( GetEnemy()->GetAbsOrigin() );
			}

			// Add in our steering offset
			idealYaw += ChargeSteer();
			
			// Turn to face
			GetMotor()->SetIdealYawAndUpdate( idealYaw );

			// See if we're going to run into anything soon
			ChargeLookAhead();

			// Let our animations simply move us forward. Keep the result
			// of the movement so we know whether we've hit our target.
			AIMoveTrace_t moveTrace;
			if ( AutoMovement( GetEnemy(), &moveTrace ) == false )
			{
				// Only stop if we hit the world
				if ( HandleChargeImpact( moveTrace.vEndPosition, moveTrace.pObstruction ) )
				{
					// If we're starting up, this is an error
					if ( eActivity == ACT_GONARCH_CHARGE_START || eActivity == ACT_GONARCH_CHARGE_START_QUICK )
					{
						myParams.m_AttackTimers[GON_ATK_CHARGE].DoAttack( 0 );
						TaskFail( "Unable to make initial movement of charge\n" );
						return;
					}

					// Crash unless we're trying to stop already
					if ( eActivity != ACT_GONARCH_CHARGE_STOP )
					{
						if ( ( moveTrace.fStatus != AIMR_BLOCKED_WORLD || moveTrace.vHitNormal != vec3_origin ) && RandomInt( 0, 100 ) >= 10 )
						{
							if ( ( m_tGSState == GONARCHSTATE_PHASE1_MAPA || m_tGSState == GONARCHSTATE_CUSTOM_AI ) && RandomInt( 0, 100 ) < 50 )
							{
								SetActivity( (Activity) ACT_GONARCH_CHARGE_CRASH );
								return;
							}

							SetActivity( (Activity) ACT_GONARCH_CHARGE_CRASH_QUICK );
							return;
						}

						SetActivity( (Activity) ACT_GONARCH_CHARGE_STOP );
					}
				}
				else if ( moveTrace.pObstruction )
				{
					// If we hit a baby headcrab, don't stop, but kill it
					if ( moveTrace.pObstruction->Classify() == CLASS_BABYCRAB )
					{
						ApplyChargeDamage( this, moveTrace.pObstruction, moveTrace.pObstruction->GetHealth() );
					}
				}
			}
		}
		break;

	default:
		BaseClass::RunTask(pTask);
		break;
	}
}

void CNPC_Gonarch::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();

	if ( m_tGSState != GONARCHSTATE_PHASE1_MAPA && m_tGSState != GONARCHSTATE_FINAL_ARENA && m_tGSState != GONARCHSTATE_CUSTOM_AI )
	{
		// Interrupt if we can shove something
		if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) )
		{
			SetCustomInterruptCondition( COND_GONARCH_PHYSICS_TARGET );
		}

		// Once we commit to doing this, just do it!
		if ( IsCurSchedule( SCHED_MELEE_ATTACK1 ) )
		{
			ClearCustomInterruptCondition( COND_ENEMY_OCCLUDED );
		}
	}
#line 3307

	// Interrupt if we've been given a charge target
	if ( IsCurSchedule( SCHED_GONARCH_CHARGE ) == false )
	{
		SetCustomInterruptCondition( COND_GONARCH_HAS_CHARGE_TARGET );
	}

	// Always take heavy damage
	SetCustomInterruptCondition( COND_HEAVY_DAMAGE );
}

void CNPC_Gonarch::UpdateEfficiency( bool a0 )
{
	SetEfficiency( ( GetSleepState() != AISS_AWAKE ) ? AIE_DORMANT : AIE_NORMAL );
	SetMoveEfficiency( AIME_NORMAL );
}

bool CNPC_Gonarch::QueryHearSound( CSound* a0 )
{
	// Don't bother with danger sounds from antlions or other guards
	if ( a0->SoundType() == SOUND_DANGER && a0->m_hOwner->Classify() == CLASS_BABYCRAB )
		return false;

	return BaseClass::QueryHearSound( a0 );
}

int CNPC_Gonarch::GetSoundInterests()
{
	return (SOUND_WORLD|SOUND_COMBAT|SOUND_PLAYER|SOUND_DANGER);
}

void CNPC_Gonarch::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "NPC_Gonarch.Die" );
}

float CNPC_Gonarch::MaxYawSpeed()
{
	Activity eActivity = GetActivity();

	// Stay still
	if (( eActivity == ACT_GONARCH_SEARCH ) || 
		( eActivity == ACT_GONARCH_PEEK_ENTER ) || 
		( eActivity == ACT_GONARCH_PEEK_EXIT ) || 
		( eActivity == ACT_GONARCH_PEEK1 ) || 
		( eActivity == ACT_GONARCH_PEEK_SIGHTED ) )
		return 0.0f;

	CBaseEntity *pEnemy = GetEnemy();

	if ( pEnemy != NULL && pEnemy->IsPlayer() == false )
		return 16.0f;

	// Turn slowly when you're charging
	if ( eActivity == ACT_GONARCH_CHARGE_START || eActivity == ACT_GONARCH_CHARGE_START_QUICK )
		return 4.0f;

	// Allow a better turning rate when moving quickly but not charging the player
	if ( ( eActivity == ACT_GONARCH_CHARGE_RUN ) && IsCurSchedule( SCHED_GONARCH_CHARGE ) == false )
		return 16.0f;

	// Turn more slowly as we close in on our target
	if ( eActivity == ACT_GONARCH_CHARGE_RUN )
	{
		if ( pEnemy == NULL )
			return 2.0f;

		float dist = UTIL_DistApprox2D( GetEnemy()->WorldSpaceCenter(), WorldSpaceCenter() );

		if ( dist > 512 )
			return 8.0f;

		//FIXME: Alter by skill level
		float yawSpeed = RemapVal( dist, 0, 512, 1.0f, 2.0f );
		yawSpeed = clamp( yawSpeed, 1.0f, 2.0f );

		return yawSpeed;
	}

	if ( eActivity == ACT_GONARCH_CHARGE_STOP )
		return 8.0f;

	switch( eActivity )
	{
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		return 40.0f;
		break;
	
	case ACT_RUN:
	default:
		return 20.0f;
		break;
	}
}

float CNPC_Gonarch::StepHeight() const
{
	return 50.0f;
}

bool CNPC_Gonarch::OverrideMove( float a0 )
{
	// If the guard's charging, we're handling the movement
	if ( IsCurSchedule( SCHED_GONARCH_CHARGE ) )
		return true;

	return BaseClass::OverrideMove( a0 );
}



int CNPC_Gonarch::RangeAttack1Conditions( float a0, float a1 )
{
	if ( HasCondition( COND_GONARCH_SPIT ) )
		return COND_CAN_RANGE_ATTACK1;

	return COND_NONE;
}


bool CNPC_Gonarch::IsLightDamage( CTakeDamageInfo const& a0 )
{
	return a0.GetDamage() > 2.0f;
}

bool CNPC_Gonarch::IsHeavyDamage( CTakeDamageInfo const& a0 )
{
	// Struck by blast
	if ( a0.GetDamageType() & DMG_BLAST )
	{
		if ( a0.GetDamage() > MIN_BLAST_DAMAGE )
			return true;
	}

	// Struck by large object
	if ( a0.GetDamageType() & DMG_CRUSH )
	{
		IPhysicsObject *pPhysObject = a0.GetInflictor()->VPhysicsGetObject();

		if ( ( pPhysObject != NULL ) && ( pPhysObject->GetGameFlags() & FVPHYSICS_WAS_THROWN ) )
		{
			// If we're under half health, stop being interrupted by heavy damage
			if ( GetHealth() < (GetMaxHealth() * 0.25) )
				return false;

			// Ignore physics damages that don't do much damage
			if ( a0.GetDamage() < MIN_CRUSH_DAMAGE )
				return false;

			return true;
		}

		return false;
	}

	if ( a0.GetDamageType() & DMG_ENERGYBEAM )
	{
		if ( a0.GetDamage() > MIN_BLAST_DAMAGE )
			return true;
	}

	return false;
}

bool CNPC_Gonarch::ShouldProbeCollideAgainstEntity( CBaseEntity* a0 )
{
	if ( a0->Classify() == CLASS_BABYCRAB )
		return false;

	if ( m_iszPhysicsPropClass != a0->m_iClassname )
		return BaseClass::ShouldProbeCollideAgainstEntity( a0 );

	if ( m_hPhysicsTarget == a0 )
		return false;

	if ( a0->GetMoveType() == MOVETYPE_VPHYSICS )
	{
		IPhysicsObject *pPhysObj = a0->VPhysicsGetObject();

		if( pPhysObj && pPhysObj->GetMass() <= sk_gonarch_throw_mass_max.GetFloat() )
		{
			return false;
		}
	}

	return BaseClass::ShouldProbeCollideAgainstEntity( a0 );
}

int CNPC_Gonarch::SelectScheduleIntro()
{
	m_bGodMode = true;

	if ( !m_bUnknown79bc )
	{
		m_bUnknown79bc = true;
		return SCHED_GONARCH_SUMMON;
	}

	if ( !m_bUnknown79be )
	{
		m_bUnknown79be = true;
		return SCHED_GONARCH_ROAR;
	}

	if ( !m_bUnknown79bd )
	{
		m_bUnknown79bd = true;
		return SCHED_GONARCH_SPIT_BALLSACK;
	}

	myParams.Reset();
	m_bGodMode = false;
	m_tGSState = GONARCHSTATE_PHASE1_MAPA;
	SetupStateData( GONARCHSTATE_PHASE1_MAPA );
	return SCHED_GONARCH_ROAR;
}

int CNPC_Gonarch::SelectScheduleDefault()
{
	bool bInFlinch = IsCurSchedule( SCHED_GONARCH_FLINCH ) || IsCurSchedule( SCHED_GONARCH_FLINCH_QUICK ) ||
					 IsCurSchedule( SCHED_GONARCH_ROAR ) || IsCurSchedule( SCHED_GONARCH_ROAR_QUICK ) ||
					 IsCurSchedule( SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY ) || IsCurSchedule( SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK );

	if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR ) )
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = true;
	else
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = false;

	if ( m_iDeathTaunt != 1 && ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() ) )
	{
		m_iDeathTaunt = 2;
		return SCHED_GONARCH_TEABAG_ON_DEATH;
	}

	if ( m_bFirstPlayerSpotted && HasCondition( COND_SEE_PLAYER ) )
	{
		m_bFirstPlayerSpotted = false;
		return SCHED_GONARCH_SUMMON;
	}

	if ( m_bFirstPlayerSpotted && !HasCondition( COND_SEE_PLAYER ) )
		return SCHED_IDLE_STAND;

	if ( ( IsCurSchedule( SCHED_GONARCH_CHARGE_TARGET ) || IsCurSchedule( SCHED_GONARCH_FIND_CHARGE_POSITION ) ) && m_bGodMode )
	{
		m_bGodMode = false;
	}

	// Charge after a target if it's set
	if ( m_hChargeTarget && m_hChargeTargetPosition )
	{
		ClearCondition( COND_GONARCH_HAS_CHARGE_TARGET );
		ClearHintGroup();

		if ( m_hChargeTarget->IsAlive() == false )
		{
			m_hChargeTarget	= NULL;
			m_hChargeTargetPosition = NULL;
			SetEnemy( m_hOldTarget );

			if ( m_hOldTarget == NULL )
			{
				m_NPCState = NPC_STATE_ALERT;
			}
		}
		else
		{
			m_hOldTarget = GetEnemy();
			SetEnemy( m_hChargeTarget );
			UpdateEnemyMemory( m_hChargeTarget, m_hChargeTarget->GetAbsOrigin() );

			//If we can't see the target, run to somewhere we can
			if ( ShouldCharge( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), false ) == false )
				return SCHED_GONARCH_FIND_CHARGE_POSITION;

			return SCHED_GONARCH_CHARGE_TARGET;
		}
	}

	if ( HasCondition( COND_GONARCH_CONTINUE_CHARGE_QUICK ) )
		return SCHED_GONARCH_CHARGE_QUICK;

	if ( HasCondition( COND_GONARCH_CHASE_AFTER_QUICK_ROAR ) )
		return SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR;

	if ( HasCondition( COND_GONARCH_ROAR_LONG ) && !bInFlinch )
		return SCHED_GONARCH_ROAR;

	if ( HasCondition( COND_GONARCH_ROAR_QUICK ) && !bInFlinch )
		return SCHED_GONARCH_ROAR_QUICK;

	if ( HasCondition( COND_GONARCH_FLINCH ) && !bInFlinch )
	{
		if ( !g_pGameRules->IsSkillLevel( SKILL_HARD ) && gpGlobals->curtime > m_flNextHeavyFlinchTime )
		{
			m_flNextHeavyFlinchTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY;
		}

		if ( g_pGameRules->IsSkillLevel( SKILL_EASY ) || myParams.m_iZone < 3 || RandomInt( 1, 100 ) < 70 )
		{
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_quick_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK;
		}
	}

	if ( HasCondition( COND_GONARCH_TAUNT ) )
	{
		ClearCondition( COND_GONARCH_TAUNT );
		return SCHED_GONARCH_TAUNT;
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_GONARCH_MELEE_ATTACK1;

	if ( HasCondition( COND_GONARCH_PHYSICS_TARGET_CHASE ) )
		return SCHED_GONARCH_PHYSICS_ATTACK;

	int iWeights[GON_ATK_COUNT];
	int nTotal = 0;
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		iWeights[i] = 0;
	}

	if ( m_NPCState != NPC_STATE_COMBAT || !GetEnemy() )
		return SCHED_GONARCH_PATROL_RUN;

	CBaseEntity *pTarget = NULL;
	{
		{
			// First, look for objects near ourselves
			PhysicsObjectCriteria_t	criteria;
			criteria.bPreferObjectsAlongTargetVector = false;
			criteria.flNearRadius = (40*12);
			criteria.flRadius = (250*12);
			criteria.flTargetCone = -1.0f;
			criteria.pTarget = GetEnemy();
			criteria.vecCenter = GetAbsOrigin();

			pTarget = FindPhysicsObjectTarget( criteria );
			if ( pTarget == NULL && GetEnemy() )
			{
				// Use the same criteria, but search near the target instead of us
				criteria.vecCenter = GetEnemy()->GetAbsOrigin();
				pTarget = FindPhysicsObjectTarget( criteria );
			}
		}

		ClearHintGroup();

		GON_ATK_STATE_t &summon = myParams.m_AttackTimers[GON_ATK_SUMMON];
		auto isReady = []( const GON_ATK_STATE_t &atk ) -> bool
		{
			if ( atk.m_flNextAttackTime > gpGlobals->curtime )
				return false;
			if ( atk.m_nMaxInWindow > 0 && atk.m_AttackTimes.Count() >= atk.m_nMaxInWindow )
				return false;
			return true;
		};
		if ( myParams.m_iZone > 3 && HasCondition( COND_GONARCH_CAN_SUMMON ) && m_iNumLiveCrabs < 3 && isReady( summon ) )
		{
			m_iNumLiveCrabs = 0;
			return SCHED_GONARCH_SUMMON;
		}

		bool bFailedChase = false;
		if ( GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY || GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ||
			 GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR )
			bFailedChase = true;

		if ( HasCondition( COND_GONARCH_SHOCK_WAVE ) )
		{
			if ( m_tGSState == GONARCHSTATE_CUSTOM_AI )
			{
				iWeights[GON_ATK_SHOCKWAVE] += dev_gnwt_fa_ShockWave.GetInt();
			}
		}

		bool bEnemyOccluded = false;

		if ( HasCondition( COND_ENEMY_UNREACHABLE ) )
		{
			bool bHasAttack = false;

			if ( HasCondition( COND_GONARCH_CAN_SUMMON ) )
			{
				iWeights[GON_ATK_SUMMON] += dev_gnwt_SummonUn.GetInt();
				bHasAttack = true;
			}

			if ( myParams.m_iZone > 2 && !bFailedChase )
			{
				iWeights[GON_ATK_3] += dev_gnwt_ChaseTol.GetInt();
				bHasAttack = true;
			}

			if ( pTarget )
			{
				iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_PhysAttackUn.GetInt();
				bHasAttack = true;
			}

			if ( myParams.m_AttackTimers[GON_ATK_6].CanAttack() )
			{
				iWeights[GON_ATK_6] += dev_gnwt_Roar.GetInt();
				bHasAttack = true;
			}

			if ( HasCondition( COND_HEAVY_DAMAGE ) )
			{
				Vector dir;
				VectorSubtract( GetEnemy()->GetAbsOrigin(), GetAbsOrigin(), dir );
#ifdef _MSC_VER
				auto norm = []( const Vector &v ) -> Vector {
					float sqrlen = v.LengthSqr() + 1.0e-10f, invlen;
					_SSE_RSqrtInline( sqrlen, &invlen );
					return Vector( invlen * v.x, invlen * v.y, invlen * v.z );
				};
				GetMotor()->SetIdealYaw( -norm( dir ) );
#else
				VectorNormalize( dir );
				GetMotor()->SetIdealYaw( -dir );
#endif

				iWeights[GON_ATK_8] += dev_gnwt_Cover.GetInt();
				bHasAttack = true;
			}

			if ( HasCondition( COND_SEE_ENEMY ) )
			{
				if ( !IsCurSchedule( SCHED_GONARCH_SPIT_MORTAR_QUICK ) && HasCondition( COND_GONARCH_SPIT ) )
				{
					iWeights[GON_ATK_SPIT] += dev_gnwt_SpitUn.GetInt();
					bHasAttack = true;
				}

				if ( HasCondition( COND_GONARCH_BALLSPIT ) )
				{
					int nWeight = 0;
					if ( myParams.m_iZone == 0 )
						nWeight = 0;
					else if ( myParams.m_flEnemyDist < 700 )
						nWeight = dev_gnwt_BallspitUn.GetInt() * 0.5f;
					else
					{
						nWeight = dev_gnwt_BallspitUn.GetInt() * 1.0f;
						if ( myParams.m_iZone > 2 )
							nWeight += dev_gnwt_BallspitUn.GetInt();
					}

					if ( IsCurSchedule( COND_GONARCH_BALLSPIT ) )
						nWeight *= 0.5f;

					iWeights[GON_ATK_BALLSPIT] += nWeight;
					bHasAttack = true;
				}

				if ( HasCondition( COND_HEAVY_DAMAGE ) )
				{
					Vector dir = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
					VectorNormalize(dir);

					GetMotor()->SetIdealYaw( -dir );

					iWeights[GON_ATK_8] += dev_gnwt_Cover.GetInt();
					bHasAttack = true;
				}
			}
			else
			{
				iWeights[GON_ATK_7] += dev_gnwt_PatrolUn.GetInt();
				bHasAttack = true;
			}

			CBaseEntity *pOccluder;
			if ( HasCondition( COND_ENEMY_OCCLUDED ) && ( pOccluder = GetEnemyOccluder() ) != NULL && FClassnameIs( pOccluder, "prop_physics" ) )
			{
				pTarget = pOccluder;
				m_hPhysicsTarget = pOccluder;

				iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_PhysAttackOcc.GetInt();
				if ( myParams.m_iZone < 2 )
					iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_PhysAttackOcc.GetInt();
				if ( myParams.m_iZone < 1 )
					iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_PhysAttackOcc.GetInt() * 2;

				bHasAttack = true;
			}
			if ( !bHasAttack )
			{
				// Fire that we're unable to reach our target!
				if ( GetEnemy() && GetEnemy()->IsPlayer() )
				{
					m_OnLostPlayer.FireOutput( this, this );
				}

				m_OnLostEnemy.FireOutput( this, this );
				GetEnemies()->MarkAsEluded( GetEnemy() );

				// Move randomly for the moment
				return SCHED_GONARCH_CANT_ATTACK;
			}
		}
		else
		{
			bEnemyOccluded = HasCondition( COND_ENEMY_OCCLUDED );
			if ( bEnemyOccluded )
			{
				int nWeight = dev_gnwt_Patrol.GetInt();
				nWeight *= ( myParams.m_flHPLost < 1.0f ? 2.0f : 1.0f );
				iWeights[GON_ATK_7] += nWeight;
			}

			if ( HasCondition( COND_GONARCH_CAN_SUMMON ) )
			{
				int nWeight;
				if ( myParams.m_iZone == 0 && m_iNumLiveCrabs < 7 )
					nWeight = dev_gnwt_Summon.GetInt() * 0.5f;
				else if ( myParams.m_iZone <= 2 && m_iNumLiveCrabs > 7 )
					nWeight = dev_gnwt_Summon.GetInt();
				else
					nWeight = dev_gnwt_Summon.GetInt() * 1.5f;

				if ( m_iNumLiveCrabs > 14 && myParams.m_iZone <= 3 )
					nWeight = std::min( nWeight, dev_gnwt_Summon.GetInt() );

				iWeights[GON_ATK_SUMMON] += nWeight;
			}

			if ( !IsCurSchedule( COND_GONARCH_BALLSPIT ) && HasCondition( COND_GONARCH_BALLSPIT ) )
			{
				int nWeight = 0;
				if ( myParams.m_iZone == 0 )
					nWeight = 0;
				else if ( myParams.m_iZone < 2 )
					nWeight = dev_gnwt_Ballspit.GetInt() * 0.5f;
				else
				{
					nWeight = dev_gnwt_Ballspit.GetInt() * 1.0f;
					if ( myParams.m_iZone > 2 )
						nWeight += dev_gnwt_Ballspit.GetInt();
				}
				iWeights[GON_ATK_BALLSPIT] += nWeight;
			}

			if ( !IsCurSchedule( SCHED_GONARCH_SPIT_MORTAR_QUICK ) && HasCondition( COND_GONARCH_SPIT ) )
			{
				int nWeight = 0;
				if ( myParams.m_iZone == 0 )
					nWeight = 0;
				else if ( myParams.m_iZone == 1 )
					nWeight = dev_gnwt_Spit.GetInt() * 0.6f;
				else
					nWeight = dev_gnwt_Spit.GetInt();
				iWeights[GON_ATK_SPIT] += nWeight;
			}

			if ( !IsCurSchedule( COND_GONARCH_BALLSPIT_WAVE ) && HasCondition( COND_GONARCH_BALLSPIT_WAVE ) )
			{
				int nWeight = dev_gnwt_BallspitWave.GetInt();
				nWeight *= ( bEnemyOccluded ? 0.2f : 1.0f );
				iWeights[GON_ATK_BALLSPITWAVE] += nWeight;
			}

			GON_ATK_STATE_t &charge = myParams.m_AttackTimers[GON_ATK_CHARGE];
			bool bFar = false;
			if ( myParams.m_flEnemyDist > 2000 )
				bFar = true;
			bool bCharge = false;
			if ( HasCondition( COND_GONARCH_CAN_CHARGE ) )
				bCharge = true;
			else if ( bFar )
			{
				if ( charge.m_flNextAttackTime > gpGlobals->curtime )
				{
				}
				else if ( charge.m_nMaxInWindow <= 0 || charge.m_AttackTimes.Count() < charge.m_nMaxInWindow )
				{
					bCharge = true;
				}
			}

			if ( bCharge )
			{
				int nWeight = 0;
				if ( myParams.m_iZone == 0 )
					nWeight = 0;
				else if ( myParams.m_iZone == 1 )
					nWeight = dev_gnwt_Charge.GetInt() / 4;
				else if ( myParams.m_iZone >= 3 )
				{
					nWeight = dev_gnwt_Charge.GetInt() * ( myParams.m_iZone + 1.5 - 3.0 );
					if ( myParams.m_flEnemyDist > 2200 )
						nWeight *= 2.0f;
				}
				else
					nWeight = dev_gnwt_Charge.GetInt();
				nWeight *= ( bEnemyOccluded ? 0.65f : 1.0f );
				iWeights[GON_ATK_CHARGE] += nWeight;
			}

			if ( pTarget )
			{
				iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_PhysAttack.GetInt();
			}

			if ( !bFailedChase )
			{
				int nWeight = dev_gnwt_Chase.GetInt();
				nWeight *= ( ( myParams.m_flHPLost < 2.0f && myParams.m_iZone > 2 ) ? 2.0f : 1.0f );
				if ( bFar )
					nWeight *= 2.0f;
				iWeights[GON_ATK_CHASE] += nWeight;
			}
		}
	}

	int iCumulative[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		nTotal += iWeights[i];
		iCumulative[i] = nTotal;
	}

	int nRandom = RandomInt( 0, nTotal );
	int nAttack = -1;
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		if ( nRandom < iCumulative[i] )
		{
			nAttack = i;
			break;
		}
	}

	myParams.m_iUnknown08 = nAttack;

	switch ( nAttack )
	{
	case GON_ATK_SUMMON:
		return SCHED_GONARCH_SUMMON;

	case GON_ATK_SPIT:
		{
			static int staticTEmp = 0;
			staticTEmp++;
		}
		return SCHED_GONARCH_SPIT_MORTAR_QUICK;

	case GON_ATK_CHARGE:
		OccupyStrategySlot( SQUAD_SLOT_GONARCH_CHARGE );
		return SCHED_GONARCH_CHARGE;

	case GON_ATK_3:
		return SCHED_GONARCH_CHASE_ENEMY_TOLERANCE;

	case GON_ATK_CHASE:
		return SCHED_GONARCH_CHASE_ENEMY;

	case GON_ATK_4:
		return SCHED_GONARCH_MELEE_ATTACK1;

	case GON_ATK_PHYSATTACK:
		m_hPhysicsTarget = pTarget;
		m_vecPhysicsTargetStartPos = m_hPhysicsTarget->WorldSpaceCenter();

		// Tell any squadmates I'm going for this item so they don't as well
		if ( GetSquad() != NULL )
		{
			GetSquad()->BroadcastInteraction( g_interactionGonarchFoundPhysicsObject, (void *)((CBaseEntity *)m_hPhysicsTarget), this );
		}
		return SCHED_GONARCH_PHYSICS_ATTACK;

	case GON_ATK_6:
		myParams.m_AttackTimers[GON_ATK_6].DoAttack( RandomInt( 10, 40 ) );
		return SCHED_GONARCH_ROAR;

	case GON_ATK_7:
		return SCHED_GONARCH_PATROL_RUN;

	case GON_ATK_8:
		return SCHED_GONARCH_TAKE_COVER_FROM_ENEMY;

	case GON_ATK_BALLSPIT:
		return SCHED_GONARCH_SPIT_BALLSACK;

	case GON_ATK_BALLSPITWAVE:
		return SCHED_GONARCH_SPIT_BALLSACK_WAVE;

	case GON_ATK_SHOCKWAVE:
		return SCHED_GONARCH_SHOCK_WAVE;
	}

	return BaseClass::SelectSchedule();
}

int CNPC_Gonarch::SelectScheduleChase()
{
	if ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() )
		return SCHED_GONARCH_TAUNT;

	if ( !HasCondition( COND_SEE_PLAYER ) )
		return SCHED_IDLE_STAND;

	if ( HasCondition( COND_GONARCH_FLINCH ) && gpGlobals->curtime > m_flNextHeavyFlinchTime )
	{
		m_flNextHeavyFlinchTime = gpGlobals->curtime + sk_gonarch_flinch_quick_cooldown.GetFloat();
		return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK;
	}

	// Charge after a target if it's set
	if ( m_hChargeTarget && m_hChargeTargetPosition )
	{
		ClearCondition( COND_GONARCH_HAS_CHARGE_TARGET );
		ClearHintGroup();

		if ( m_hChargeTarget->IsAlive() == false )
		{
			m_hChargeTarget	= NULL;
			m_hChargeTargetPosition = NULL;
			SetEnemy( m_hOldTarget );

			if ( m_hOldTarget == NULL )
			{
				m_NPCState = NPC_STATE_ALERT;
			}
		}
		else
		{
			m_hOldTarget = GetEnemy();
			SetEnemy( m_hChargeTarget );
			UpdateEnemyMemory( m_hChargeTarget, m_hChargeTarget->GetAbsOrigin() );

			//If we can't see the target, run to somewhere we can
			if ( ShouldCharge( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), false ) == false )
				return SCHED_GONARCH_FIND_CHARGE_POSITION;

			return SCHED_GONARCH_CHARGE_TARGET;
		}
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_GONARCH_MELEE_ATTACK1;

	int nTotal = 0;
	int iWeights[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		iWeights[i] = 0;
	}

	if ( m_NPCState != NPC_STATE_COMBAT || !GetEnemy() )
	{
		SetEnemy( UTIL_GetLocalPlayer() );
	}
	else
	{
		ClearHintGroup();

		if ( HasCondition( COND_GONARCH_SHOCK_WAVE ) )
		{
			iWeights[GON_ATK_SHOCKWAVE] += dev_gnwt_ShockWave.GetInt();
		}

		if ( HasCondition( COND_ENEMY_UNREACHABLE ) )
		{
			bool bHasAttack = false;

			if ( myParams.m_iZone > 2 )
			{
				iWeights[GON_ATK_3] += dev_gnwt_ChaseTol.GetInt();
				bHasAttack = true;
			}

			bool bSeeEnemy = HasCondition( COND_SEE_ENEMY );

			if ( !bHasAttack )
			{
				// Fire that we're unable to reach our target!
				if ( GetEnemy() && GetEnemy()->IsPlayer() )
				{
					m_OnLostPlayer.FireOutput( this, this );
				}

				m_OnLostEnemy.FireOutput( this, this );
				GetEnemies()->MarkAsEluded( GetEnemy() );
			}
		}
		else
		{
			GON_ATK_STATE_t &charge = myParams.m_AttackTimers[GON_ATK_CHARGE];
			bool bFar = false;
			if ( myParams.m_flEnemyDist > 2000 )
				bFar = true;
			bool bCharge = false;
			if ( HasCondition( COND_GONARCH_CAN_CHARGE ) )
				bCharge = true;
			else if ( bFar )
			{
				if ( charge.m_flNextAttackTime > gpGlobals->curtime )
				{
				}
				else if ( charge.m_nMaxInWindow <= 0 || charge.m_AttackTimes.Count() < charge.m_nMaxInWindow )
				{
					bCharge = true;
				}
			}
			if ( bCharge )
			{
				iWeights[GON_ATK_CHARGE] += dev_gnwt_Charge.GetInt();
			}

			iWeights[GON_ATK_CHASE] += dev_gnwt_Chase.GetInt();
		}
	}

	int iCumulative[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		nTotal += iWeights[i];
		iCumulative[i] = nTotal;
	}

	int nRandom = RandomInt( 0, nTotal );
	int nAttack = -1;
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		if ( nRandom < iCumulative[i] )
		{
			nAttack = i;
			break;
		}
	}

	switch ( nAttack )
	{
	case GON_ATK_3:
	case GON_ATK_CHASE:
		return SCHED_GONARCH_CHASE_ENEMY_TOLERANCE;

	case GON_ATK_CHARGE:
		OccupyStrategySlot( SQUAD_SLOT_GONARCH_CHARGE );
		return SCHED_GONARCH_CHARGE_QUICK;

	case GON_ATK_SHOCKWAVE:
		return SCHED_GONARCH_SHOCK_WAVE;
	}

	return BaseClass::SelectSchedule();
}

int CNPC_Gonarch::SelectScheduleDefault2()
{
	return SelectScheduleDefault();
}

int CNPC_Gonarch::SelectScheduleFinalArena()
{
	static int tempNCurrAtk_Ranged = 0;

	bool bInFlinch = IsCurSchedule( SCHED_GONARCH_FLINCH ) || IsCurSchedule( SCHED_GONARCH_FLINCH_QUICK ) ||
					 IsCurSchedule( SCHED_GONARCH_ROAR ) || IsCurSchedule( SCHED_GONARCH_ROAR_QUICK ) ||
					 IsCurSchedule( SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY ) || IsCurSchedule( SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK );

	if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR ) )
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = true;
	else
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = false;

	if ( m_iDeathTaunt != 1 && ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() ) )
	{
		m_iDeathTaunt = 2;
		return SCHED_GONARCH_TEABAG_ON_DEATH;
	}

	if ( ( IsCurSchedule( SCHED_GONARCH_CHARGE_TARGET ) || IsCurSchedule( SCHED_GONARCH_FIND_CHARGE_POSITION ) ) && m_bGodMode )
	{
		m_bGodMode = false;
	}

	if ( HasCondition( COND_GONARCH_CONTINUE_CHARGE_QUICK ) )
		return SCHED_GONARCH_CHARGE_QUICK;

	if ( HasCondition( COND_GONARCH_CHASE_AFTER_QUICK_ROAR ) )
		return SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR;

	if ( HasCondition( COND_GONARCH_ROAR_LONG ) && !bInFlinch )
		return SCHED_GONARCH_ROAR;

	if ( HasCondition( COND_GONARCH_ROAR_QUICK ) && !bInFlinch )
		return SCHED_GONARCH_ROAR_QUICK;

	if ( HasCondition( COND_GONARCH_FLINCH ) && !bInFlinch )
	{
		if ( g_pGameRules->IsSkillLevel( SKILL_EASY ) && gpGlobals->curtime > m_flNextHeavyFlinchTime )
		{
			m_flNextHeavyFlinchTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY;
		}

		if ( gpGlobals->curtime > m_flNextRoarTime || myParams.m_iZone < 3 || g_pGameRules->IsSkillLevel( SKILL_EASY ) )
		{
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_quick_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK;
		}
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_GONARCH_MELEE_ATTACK1;

	if ( HasCondition( COND_GONARCH_TAUNT ) )
	{
		ClearCondition( COND_GONARCH_TAUNT );
		if ( RandomInt( 0, 100 ) > 60 )
			return SCHED_GONARCH_ROAR;
		return SCHED_GONARCH_TAUNT;
	}

	if ( HasCondition( COND_GONARCH_PHYSICS_TARGET_CHASE ) )
		return SCHED_GONARCH_PHYSICS_ATTACK;

	int iWeights[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		iWeights[i] = 0;
	}

	CBaseEntity *pTarget = NULL;

	if ( m_NPCState != NPC_STATE_COMBAT || !GetEnemy() )
	{
		iWeights[GON_ATK_7] += dev_gnwt_fa_Patrol_Chase.GetInt();
	}
	else
	{
		ClearHintGroup();

		if ( HasCondition( COND_ENEMY_OCCLUDED ) )
		{
			tempNCurrAtk_Ranged = 0;
			return SCHED_ESTABLISH_LINE_OF_FIRE;
		}

		Vector vecDelta = GetAbsOrigin() - GetEnemy()->GetAbsOrigin();

		bool bFailedChase = GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY || GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ||
							GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR;

		if ( HasCondition( COND_GONARCH_SHOCK_WAVE ) )
		{
			iWeights[GON_ATK_SHOCKWAVE] += dev_gnwt_fa_ShockWave.GetInt();
		}

		// First, look for objects near ourselves
		PhysicsObjectCriteria_t	criteria;
		criteria.bPreferObjectsAlongTargetVector = false;
		criteria.flNearRadius = (40*12);
		criteria.flRadius = (250*12);
		criteria.flTargetCone = -1.0f;
		criteria.pTarget = GetEnemy();
		criteria.vecCenter = GetAbsOrigin();

		pTarget = FindPhysicsObjectTarget( criteria );
		if ( pTarget == NULL && GetEnemy() )
		{
			// Use the same criteria, but search near the target instead of us
			criteria.vecCenter = GetEnemy()->GetAbsOrigin();
			pTarget = FindPhysicsObjectTarget( criteria );
		}

		if ( HasCondition( COND_ENEMY_UNREACHABLE ) )
		{
			bool bHasAttack = false;

			if ( HasCondition( COND_GONARCH_CAN_SUMMON ) )
			{
				iWeights[GON_ATK_SUMMON] += dev_gnwt_fa_SummonUn.GetInt();
				bHasAttack = true;
			}

			if ( HasCondition( COND_GONARCH_SPIT ) )
			{
				iWeights[GON_ATK_SPIT] += dev_gnwt_fa_SpitUn.GetInt();
				bHasAttack = true;
			}

			if ( myParams.m_iZone > 1 && myParams.m_AttackTimers[GON_ATK_CHASE].CanAttack() )
			{
				iWeights[GON_ATK_3] += dev_gnwt_fa_ChaseTol.GetInt();
				bHasAttack = true;
			}

			if ( pTarget )
			{
				iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_fa_PhysAttackUn.GetInt();
				bHasAttack = true;
			}

			if ( HasCondition( COND_SEE_ENEMY ) )
			{
				if ( myParams.m_AttackTimers[GON_ATK_6].CanAttack() )
				{
					iWeights[GON_ATK_6] += dev_gnwt_fa_Roar.GetInt();
					bHasAttack = true;
				}

				if ( HasCondition( COND_GONARCH_SPIT ) )
				{
					iWeights[GON_ATK_SPIT] += dev_gnwt_fa_SpitUn.GetInt();
					bHasAttack = true;
				}

				if ( HasCondition( COND_GONARCH_BALLSPIT ) )
				{
					iWeights[GON_ATK_BALLSPIT] += dev_gnwt_fa_BallspitUn.GetInt();
				}
			}
			else
			{
				iWeights[GON_ATK_7] += dev_gnwt_fa_PatrolUn.GetInt();
			}

			CBaseEntity *pOccluder;
			if ( HasCondition( COND_ENEMY_OCCLUDED ) && ( pOccluder = GetEnemyOccluder() ) != NULL && FClassnameIs( pOccluder, "prop_physics" ) )
			{
				m_hPhysicsTarget = pOccluder;

				iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_fa_PhysAttackOcc.GetInt();
				if ( myParams.m_iZone < 2 )
					iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_fa_PhysAttackOcc.GetInt();
				if ( myParams.m_iZone < 1 )
					iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_fa_PhysAttackOcc.GetInt() * 2;

				pTarget = pOccluder;
				bHasAttack = true;
			}
			if ( !bHasAttack )
			{
				// Fire that we're unable to reach our target!
				if ( GetEnemy() && GetEnemy()->IsPlayer() )
				{
					m_OnLostPlayer.FireOutput( this, this );
				}

				m_OnLostEnemy.FireOutput( this, this );
				GetEnemies()->MarkAsEluded( GetEnemy() );

				tempNCurrAtk_Ranged = 0;
				return SCHED_GONARCH_CANT_ATTACK;
			}
		}
		else
		{
			if ( HasCondition( COND_GONARCH_CAN_SUMMON ) )
			{
				int nWeight = 0;
				if ( myParams.m_iZone == 0 )
					nWeight = 0;
				else if ( myParams.m_iZone == 1 )
					nWeight = dev_gnwt_fa_Summon.GetInt() * 0.5f;
				else
				{
					nWeight = dev_gnwt_fa_Summon.GetInt() * 1.0f;
					if ( myParams.m_iZone > 1 && m_iNumLiveCrabs < 2 )
						nWeight += dev_gnwt_fa_Summon.GetInt() * ( myParams.m_iZone - 1 );
				}
				iWeights[GON_ATK_SUMMON] += nWeight;
			}

			if ( HasCondition( COND_GONARCH_BALLSPIT ) && tempNCurrAtk_Ranged < 1 )
			{
				int nWeight = 0;
				if ( myParams.m_iZone == 0 )
					nWeight = 0;
				else if ( myParams.m_iZone < 2 )
					nWeight = dev_gnwt_fa_Ballspit.GetInt() * 0.75f;
				else
				{
					nWeight = dev_gnwt_fa_Ballspit.GetInt();
					if ( myParams.m_iZone > 2 )
						nWeight += dev_gnwt_fa_Ballspit.GetInt();
				}
				iWeights[GON_ATK_BALLSPIT] += nWeight;
			}

			if ( HasCondition( COND_GONARCH_SPIT ) && tempNCurrAtk_Ranged < 1 )
			{
				int nWeight = 0;
				if ( myParams.m_iZone == 0 )
					nWeight = 0;
				else if ( myParams.m_iZone == 1 )
					nWeight = dev_gnwt_fa_Spit.GetInt() * 0.75f;
				else
					nWeight = dev_gnwt_fa_Spit.GetInt();
				iWeights[GON_ATK_SPIT] += nWeight;
			}

			if ( HasCondition( COND_GONARCH_BALLSPIT_WAVE ) && tempNCurrAtk_Ranged < 1 )
			{
				int nWeight = 0;
				if ( myParams.m_iZone > 2 )
					nWeight = dev_gnwt_fa_BallspitWave.GetInt() + dev_gnwt_fa_BallspitWave.GetInt() * ( myParams.m_iZone - 3 );
				iWeights[GON_ATK_BALLSPITWAVE] += nWeight;
			}

			if ( HasCondition( COND_GONARCH_SHOCK_WAVE ) )
			{
				iWeights[GON_ATK_SHOCKWAVE] += dev_gnwt_fa_ShockWave.GetInt();
			}

			if ( HasCondition( COND_GONARCH_CAN_CHARGE ) && !IsCurSchedule( SCHED_GONARCH_CHARGE_CANCEL ) )
			{
				int nWeight = 0;
				if ( myParams.m_iZone == 0 )
					nWeight = 0;
				else if ( myParams.m_iZone == 1 )
					nWeight = dev_gnwt_fa_Charge.GetInt() * 0.5f;
				else if ( myParams.m_iZone > 2 )
				{
					nWeight = dev_gnwt_fa_Charge.GetInt();
					if ( myParams.m_flEnemyDist > 2200 )
						nWeight *= 2.0f;
				}
				else
					nWeight = dev_gnwt_fa_Charge.GetInt();
				iWeights[GON_ATK_CHARGE] += nWeight;
			}

			if ( HasCondition( COND_GONARCH_PHYSICS_TARGET ) )
			{
				iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_fa_PhysAttack.GetInt();
			}

			if ( myParams.m_AttackTimers[GON_ATK_CHASE].CanAttack() && !IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) && !IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) )
			{
				bool bSecondHalf = m_iHealth < GetMaxHealth() * 0.6f || g_pGameRules->IsSkillLevel( SKILL_HARD );

				if ( IsCurSchedule( SCHED_GONARCH_SUMMON ) && myParams.m_iZone > 2 && RandomInt( 0, 100 ) < 30 )
				{
					tempNCurrAtk_Ranged = 0;
					myParams.m_AttackTimers[GON_ATK_CHASE].DoAttack( 0 );
					return SCHED_GONARCH_CHASE_ENEMY_TOLERANCE;
				}

				if ( bSecondHalf )
					iWeights[GON_ATK_CHASE] += dev_gnwt_fa_Chase_2ndhalf.GetInt();
				else
					iWeights[GON_ATK_CHASE] += dev_gnwt_fa_Chase.GetInt();
			}
		}
	}

	int iCumulative[GON_ATK_COUNT];
	int nTotal = 0;
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		nTotal += iWeights[i];
		iCumulative[i] = nTotal;
	}

	int nRandom = RandomInt( 0, nTotal );
	int nAttack = -1;
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		if ( nRandom < iCumulative[i] )
		{
			nAttack = i;
			break;
		}
	}

	switch ( nAttack )
	{
	case GON_ATK_SUMMON:
		tempNCurrAtk_Ranged = 0;
		return SCHED_GONARCH_SUMMON;

	case GON_ATK_SPIT:
		tempNCurrAtk_Ranged++;
		return SCHED_GONARCH_SPIT_MORTAR_SPAM;

	case GON_ATK_CHARGE:
		tempNCurrAtk_Ranged = 0;
		OccupyStrategySlot( SQUAD_SLOT_GONARCH_CHARGE );
		return SCHED_GONARCH_CHARGE;

	case GON_ATK_PHYSATTACK:
		if ( pTarget )
		{
			m_hPhysicsTarget = pTarget;
			m_vecPhysicsTargetStartPos = m_hPhysicsTarget->WorldSpaceCenter();

			// Tell any squadmates I'm going for this item so they don't as well
			if ( GetSquad() != NULL )
			{
				GetSquad()->BroadcastInteraction( g_interactionGonarchFoundPhysicsObject, (void *)((CBaseEntity *)m_hPhysicsTarget), this );
			}
		}
		tempNCurrAtk_Ranged = 0;
		return SCHED_GONARCH_PHYSICS_ATTACK;

	case GON_ATK_6:
		myParams.m_AttackTimers[GON_ATK_6].DoAttack( RandomInt( 15, 40 ) );
		return SCHED_GONARCH_ROAR;

	case GON_ATK_7:
		tempNCurrAtk_Ranged = 0;
		return SCHED_GONARCH_PATROL_RUN;

	case GON_ATK_CHASE:
		myParams.m_AttackTimers[GON_ATK_CHASE].DoAttack( 0 );
		tempNCurrAtk_Ranged = 0;
		return SCHED_GONARCH_CHASE_ENEMY;

	case GON_ATK_SHOCKWAVE:
		tempNCurrAtk_Ranged = 0;
		return SCHED_GONARCH_SHOCK_WAVE;

	case GON_ATK_BALLSPIT:
		tempNCurrAtk_Ranged++;
		return SCHED_GONARCH_SPIT_BALLSACK;

	case GON_ATK_BALLSPITWAVE:
		tempNCurrAtk_Ranged++;
		return SCHED_GONARCH_SPIT_BALLSACK_WAVE;

	case GON_ATK_3:
	case GON_ATK_4:
	case GON_ATK_8:
		break;
	}

	myParams.m_AttackTimers[GON_ATK_CHASE].DoAttack( 0 );
	tempNCurrAtk_Ranged = 0;
	return SCHED_GONARCH_CHASE_ENEMY_TOLERANCE;
}

int CNPC_Gonarch::SelectScheduleFinalArena2()
{
	return SCHED_IDLE_STAND;
}

int CNPC_Gonarch::SelectScheduleFinalArena3()
{
	bool bInFlinch = IsCurSchedule( SCHED_GONARCH_FLINCH ) || IsCurSchedule( SCHED_GONARCH_FLINCH_QUICK ) ||
					 IsCurSchedule( SCHED_GONARCH_ROAR ) || IsCurSchedule( SCHED_GONARCH_ROAR_QUICK );

	if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR ) )
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = true;
	else
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = false;

	if ( m_iDeathTaunt != 1 && ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() ) )
	{
		return SCHED_GONARCH_ROAR;
	}

	if ( ( IsCurSchedule( SCHED_GONARCH_CHARGE_TARGET ) || IsCurSchedule( SCHED_GONARCH_FIND_CHARGE_POSITION ) ) && m_bGodMode )
	{
		m_bGodMode = false;
	}

	if ( HasCondition( COND_GONARCH_CONTINUE_CHARGE_QUICK ) && !m_bStayStaionaryFinalArena3 )
		return SCHED_GONARCH_CHARGE_QUICK;

	if ( HasCondition( COND_GONARCH_CHASE_AFTER_QUICK_ROAR ) && !m_bStayStaionaryFinalArena3 )
		return SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR;

	if ( HasCondition( COND_GONARCH_ROAR_LONG ) && !bInFlinch )
		return SCHED_GONARCH_ROAR;

	if ( HasCondition( COND_GONARCH_ROAR_QUICK ) && !bInFlinch )
		return SCHED_GONARCH_ROAR_QUICK;

	if ( HasCondition( COND_GONARCH_FLINCH ) && !bInFlinch )
	{
		if ( gpGlobals->curtime > m_flNextHeavyFlinchTime )
		{
			m_flNextHeavyFlinchTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY;
		}

		if ( gpGlobals->curtime > m_flNextRoarTime || myParams.m_iZone < 3 )
		{
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_quick_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK;
		}
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_GONARCH_MELEE_ATTACK1;

	if ( HasCondition( COND_GONARCH_TAUNT ) )
	{
		ClearCondition( COND_GONARCH_TAUNT );
		if ( RandomInt( 0, 100 ) < 50 )
			return SCHED_GONARCH_ROAR;
		return SCHED_GONARCH_TAUNT;
	}

	int nTotal = 0;
	int iWeights[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		iWeights[i] = 0;
	}

	if ( m_NPCState == NPC_STATE_COMBAT && GetEnemy() )
	{
		ClearHintGroup();

		Vector vecDelta = GetAbsOrigin() - GetEnemy()->GetAbsOrigin();

		if ( myParams.m_iZone > 2 && m_iNumLiveCrabs < 5 && HasCondition( COND_GONARCH_CAN_SUMMON ) )
		{
			m_iNumLiveCrabs = 0;
			return SCHED_GONARCH_SUMMON;
		}
#line 4600

		bool bFailedChase = GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY || GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ||
							GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR;

		if ( HasCondition( COND_ENEMY_UNREACHABLE ) )
		{
			if ( HasCondition( COND_SEE_ENEMY ) && myParams.m_AttackTimers[GON_ATK_6].CanAttack() )
			{
				iWeights[GON_ATK_6] += dev_gnwt_fa_Roar.GetInt();
			}
			else
			{
				if ( m_bStayStaionaryFinalArena3 )
					return SCHED_GONARCH_ROAR_QUICK;
				return SCHED_ESTABLISH_LINE_OF_FIRE;
			}
		}
		else
		{
			if ( HasCondition( COND_ENEMY_OCCLUDED ) && !m_bStayStaionaryFinalArena3 )
			{
				iWeights[GON_ATK_7] += dev_gnwt_fa3_Patrol.GetInt();
			}

			if ( myParams.m_iUnknown08 != GON_ATK_SUMMON && HasCondition( COND_GONARCH_CAN_SUMMON ) )
			{
				iWeights[GON_ATK_SUMMON] += dev_gnwt_fa3_Summon.GetInt();
			}

			if ( HasCondition( COND_GONARCH_SPIT ) )
			{
				int nWeight = dev_gnwt_fa3_Spit.GetInt();
				iWeights[GON_ATK_SPIT] += nWeight;
				if ( m_bStayStaionaryFinalArena3 )
					iWeights[GON_ATK_SPIT] += nWeight;
			}

			if ( !m_bStayStaionaryFinalArena3 )
			{
				iWeights[GON_ATK_CHASE] += dev_gnwt_fa3_Chase.GetInt();
			}
		}
	}

	int iCumulative[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		nTotal += iWeights[i];
		iCumulative[i] = nTotal;
	}

	int nRandom = RandomInt( 0, nTotal );
	int nAttack = -1;
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		if ( nRandom < iCumulative[i] )
		{
			nAttack = i;
			break;
		}
	}

	myParams.m_iUnknown08 = nAttack;
	switch ( nAttack )
	{
	case GON_ATK_SUMMON:
		return SCHED_GONARCH_SUMMON;

	case GON_ATK_3:
		return SCHED_GONARCH_CHASE_ENEMY_TOLERANCE;

	case GON_ATK_CHASE:
		return SCHED_GONARCH_CHASE_ENEMY_TOLERANCE_TIMER;

	case GON_ATK_6:
#ifdef _MSC_VER
		myParams.m_AttackTimers[GON_ATK_6].DoAttack();
#else
		myParams.m_AttackTimers[GON_ATK_6].DoAttack( 0 );
#endif
		return SCHED_GONARCH_ROAR;

	case GON_ATK_SPIT:
		if ( m_bStayStaionaryFinalArena3 )
			return SCHED_GONARCH_SPIT_MORTAR_ACID_STATIONARY;
		return SCHED_GONARCH_SPIT_MORTAR_ACID;

	case GON_ATK_8:
		return SCHED_GONARCH_TAKE_COVER_FROM_ENEMY;

	case GON_ATK_7:
		return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	if ( m_bStayStaionaryFinalArena3 )
	{
		myParams.m_AttackTimers[GON_ATK_SPIT].Reset();
		return SCHED_GONARCH_SPIT_MORTAR_ACID;
	}

	if ( RandomInt( 0, 100 ) < 50 )
		return BaseClass::SelectSchedule();
	return SCHED_ESTABLISH_LINE_OF_FIRE;
}

int CNPC_Gonarch::SelectScheduleMapBCliff()
{
	myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = true;

	if ( m_iDeathTaunt != 1 && ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() ) )
	{
		if ( IsCurSchedule( SCHED_GONARCH_ROAR ) )
			return SCHED_GONARCH_TAUNT;
		return SCHED_GONARCH_ROAR;
	}

	if ( !HasCondition( COND_SEE_PLAYER ) )
		return SCHED_GONARCH_IDLE_NOLOOP;

	if ( HasCondition( COND_GONARCH_ROAR_QUICK ) )
		return SCHED_GONARCH_ROAR_QUICK;

	if ( HasCondition( COND_GONARCH_FLINCH ) )
	{
		if ( gpGlobals->curtime > m_flNextHeavyFlinchTime || RandomInt( 1, 100 ) < 50 )
		{
			m_flNextHeavyFlinchTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY;
		}

		if ( gpGlobals->curtime > m_flNextRoarTime || RandomInt( 1, 100 ) < 40 )
		{
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_quick_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK;
		}
	}

	if ( HasCondition( COND_GONARCH_TAUNT ) )
	{
		ClearCondition( COND_GONARCH_TAUNT );
		return SCHED_GONARCH_TAUNT;
	}

	if ( HasCondition( COND_GONARCH_SPIT ) )
		return SCHED_GONARCH_SPIT_MORTAR_QUICK;

	return SCHED_ESTABLISH_LINE_OF_FIRE;
}

int CNPC_Gonarch::SelectScheduleHealingIsland( bool bForceCover )
{
	myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = true;

	if ( m_iDeathTaunt != 1 && ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() ) )
	{
		if ( IsCurSchedule( SCHED_GONARCH_ROAR ) )
			return SCHED_GONARCH_TAUNT;
		return SCHED_GONARCH_ROAR;
	}

	if ( HasCondition( COND_GONARCH_ROAR_QUICK ) )
		return SCHED_GONARCH_ROAR_QUICK;

	if ( HasCondition( COND_GONARCH_FLINCH ) )
	{
		if ( gpGlobals->curtime > m_flNextHeavyFlinchTime )
		{
			m_flNextHeavyFlinchTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY;
		}
		if ( gpGlobals->curtime > m_flNextRoarTime )
		{
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_quick_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK;
		}
	}

	if ( HasCondition( COND_GONARCH_TAUNT ) )
	{
		ClearCondition( COND_GONARCH_TAUNT );
		return SCHED_GONARCH_TAUNT;
	}

	if ( bForceCover )
		return SCHED_GONARCH_RUN_TO_COVER_NODE_FORCED;

	if ( IsCurSchedule( SCHED_GONARCH_RUN_TO_COVER_NODE_FORCED ) || IsCurSchedule( SCHED_GONARCH_RUN_TO_COVER_NODE ) || IsCurSchedule( SCHED_GONARCH_TAKE_COVER_FROM_ENEMY ) )
	{
		m_nPlayerInHealingPool_DmgCounter = 0;
		m_fPlayerInHealingPool_Time = gpGlobals->curtime + dev_gonarch_healing_island_run_away_time.GetFloat();
		return SCHED_GONARCH_ESTABLISH_LINE_OF_FIRE_FALLBACK;
	}

	if ( HasCondition( COND_ENEMY_OCCLUDED ) )
		return SCHED_GONARCH_ESTABLISH_LINE_OF_FIRE_FALLBACK;

	int iWeights[GON_ATK_COUNT];
	int nTotal = 0;
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		iWeights[i] = 0;
	}

	if ( myParams.m_AttackTimers[GON_ATK_6].CanAttack() )
	{
		iWeights[GON_ATK_6] += dev_gnwt_Roar.GetInt();
	}

	if ( GetEnemy() )
	{
		Vector dir = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
		VectorNormalize(dir);

		GetMotor()->SetIdealYaw( -dir );
	}

	iWeights[GON_ATK_7] += dev_gnwt_PatrolUn.GetInt() / 20;

	if ( HasCondition( COND_GONARCH_SPIT ) )
	{
		iWeights[GON_ATK_SPIT] += dev_gnwt_SpitUn.GetInt();
	}

	if ( HasCondition( COND_GONARCH_BALLSPIT ) )
	{
		iWeights[GON_ATK_BALLSPIT] += dev_gnwt_BallspitUn.GetInt();
	}

	if ( HasCondition( COND_GONARCH_BALLSPIT_WAVE ) )
	{
		iWeights[GON_ATK_BALLSPITWAVE] += dev_gnwt_BallspitWave.GetInt();
	}

	// First, look for objects near ourselves
	PhysicsObjectCriteria_t	criteria;
	criteria.bPreferObjectsAlongTargetVector = false;
	criteria.flNearRadius = (40*12);
	criteria.flRadius = (250*12);
	criteria.flTargetCone = -1.0f;
	criteria.pTarget = GetEnemy();
	criteria.vecCenter = GetAbsOrigin();

	CBaseEntity *pTarget = FindPhysicsObjectTarget( criteria );
	if ( pTarget == NULL && GetEnemy() )
	{
		// Use the same criteria, but search near the target instead of us
		criteria.vecCenter = GetEnemy()->GetAbsOrigin();
		pTarget = FindPhysicsObjectTarget( criteria );
	}

	if ( pTarget )
	{
		iWeights[GON_ATK_PHYSATTACK] += dev_gnwt_PhysAttack.GetInt();
	}

	int iCumulative[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		nTotal += iWeights[i];
		iCumulative[i] = nTotal;
	}

	if ( nTotal >= 1 )
	{
		int nRandom = RandomInt( 0, nTotal );
		int nAttack = -1;
		for ( int i = 0; i < GON_ATK_COUNT; i++ )
		{
			if ( nRandom < iCumulative[i] )
			{
				nAttack = i;
				break;
			}
		}

		switch ( nAttack )
		{
		case GON_ATK_SPIT:
			{
				static int staticTEmp = 0;
				staticTEmp++;
			}
			return SCHED_GONARCH_SPIT_MORTAR_QUICK;

		case GON_ATK_PHYSATTACK:
#ifdef _MSC_VER
			{
				auto setH = []( EHANDLE &h, CBaseEntity *p ) {
					if ( p )
						h = p->GetRefEHandle();
					else
						h.Term();
				};
				auto getH = []( const EHANDLE &h ) -> CBaseEntity * {
					if ( h.IsValid() )
					{
						const CEntInfo *pInfo = g_pEntityList->GetEntInfoPtrByIndex( h.GetEntryIndex() );
						if ( pInfo->m_SerialNumber == h.GetSerialNumber() )
							return static_cast<CBaseEntity *>( pInfo->m_pEntity );
					}
					return NULL;
				};
				setH( m_hPhysicsTarget, pTarget );
				m_vecPhysicsTargetStartPos = getH( m_hPhysicsTarget )->WorldSpaceCenter();
			}
#else
			m_hPhysicsTarget = pTarget;
			m_vecPhysicsTargetStartPos = m_hPhysicsTarget->WorldSpaceCenter();
#endif

			// Tell any squadmates I'm going for this item so they don't as well
			if ( GetSquad() != NULL )
			{
				GetSquad()->BroadcastInteraction( g_interactionGonarchFoundPhysicsObject, (void *)((CBaseEntity *)m_hPhysicsTarget), this );
			}
			return SCHED_GONARCH_PHYSICS_ATTACK;

		case GON_ATK_6:
			myParams.m_AttackTimers[GON_ATK_6].DoAttack( RandomFloat( 10, 40 ) );
			return SCHED_GONARCH_ROAR;

		case GON_ATK_7:
			return SCHED_GONARCH_PATROL_RUN;

		case GON_ATK_BALLSPIT:
			return SCHED_GONARCH_SPIT_BALLSACK;

		case GON_ATK_BALLSPITWAVE:
			return SCHED_GONARCH_SPIT_BALLSACK_WAVE;
		}
	}

	return SCHED_GONARCH_PATROL_RUN;
}

int CNPC_Gonarch::SelectScheduleMapCCrystalCaves()
{
	int nTotal = 0;
	bool bInFlinch = IsCurSchedule( SCHED_GONARCH_FLINCH ) || IsCurSchedule( SCHED_GONARCH_FLINCH_QUICK ) ||
					 IsCurSchedule( SCHED_GONARCH_ROAR ) || IsCurSchedule( SCHED_GONARCH_ROAR_QUICK );

	if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR ) )
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = true;
	else
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = false;

	if ( m_iDeathTaunt != 1 && ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() ) )
	{
		if ( IsCurSchedule( SCHED_GONARCH_ROAR ) )
			return SCHED_GONARCH_TAUNT;
		return SCHED_GONARCH_ROAR;
	}

	if ( ( IsCurSchedule( SCHED_GONARCH_CHARGE_TARGET ) || IsCurSchedule( SCHED_GONARCH_FIND_CHARGE_POSITION ) ) && m_bGodMode )
	{
		m_bGodMode = false;
	}

	// Charge after a target if it's set
	if ( m_hChargeTarget && m_hChargeTargetPosition )
	{
		ClearCondition( COND_GONARCH_HAS_CHARGE_TARGET );
		ClearHintGroup();

		if ( m_hChargeTarget->IsAlive() == false )
		{
			m_hChargeTarget	= NULL;
			m_hChargeTargetPosition = NULL;
			SetEnemy( m_hOldTarget );

			if ( m_hOldTarget == NULL )
			{
				m_NPCState = NPC_STATE_ALERT;
			}
		}
		else
		{
			m_hOldTarget = GetEnemy();
			SetEnemy( m_hChargeTarget );
			UpdateEnemyMemory( m_hChargeTarget, m_hChargeTarget->GetAbsOrigin() );

			//If we can't see the target, run to somewhere we can
			if ( ShouldCharge( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), false ) == false )
				return SCHED_GONARCH_FIND_CHARGE_POSITION;

			return SCHED_GONARCH_CHARGE_TARGET;
		}
	}

	if ( HasCondition( COND_GONARCH_CONTINUE_CHARGE_QUICK ) )
		return SCHED_GONARCH_CHARGE_QUICK;

	if ( HasCondition( COND_GONARCH_CHASE_AFTER_QUICK_ROAR ) )
		return SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR;

	if ( HasCondition( COND_GONARCH_ROAR_LONG ) && !bInFlinch )
		return SCHED_GONARCH_ROAR;

	if ( HasCondition( COND_GONARCH_ROAR_QUICK ) && !bInFlinch )
		return SCHED_GONARCH_ROAR_QUICK;

	if ( HasCondition( COND_GONARCH_FLINCH ) && !bInFlinch )
	{
		if ( gpGlobals->curtime > m_flNextHeavyFlinchTime )
		{
			m_flNextHeavyFlinchTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY;
		}

		if ( myParams.m_iZone < 3 || RandomInt( 1, 100 ) < 70 )
		{
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_quick_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK;
		}
	}

	if ( HasCondition( COND_GONARCH_TAUNT ) )
	{
		ClearCondition( COND_GONARCH_TAUNT );
		return SCHED_GONARCH_TAUNT;
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_GONARCH_MELEE_ATTACK1;

	if ( HasCondition( COND_GONARCH_PHYSICS_TARGET_CHASE ) )
		return SCHED_GONARCH_PHYSICS_ATTACK;

	int iWeights[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		iWeights[i] = 0;
	}

	if ( m_NPCState != NPC_STATE_COMBAT || !GetEnemy() )
		return SCHED_GONARCH_PATROL_RUN;

	ClearHintGroup();

	bool bFailedChase = GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY || GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ||
						GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR;

	if ( HasCondition( COND_GONARCH_SHOCK_WAVE ) )
	{
		iWeights[GON_ATK_SHOCKWAVE] += dev_gnwt_fa_ShockWave.GetInt();
	}

	if ( HasCondition( COND_ENEMY_UNREACHABLE ) )
	{
		bool bHasAttack = false;

		if ( HasCondition( COND_GONARCH_CAN_SUMMON ) )
		{
			iWeights[GON_ATK_SUMMON] += dev_gnwt_SummonUn.GetInt();
			bHasAttack = true;
		}

		if ( myParams.m_iZone > 2 )
		{
			iWeights[GON_ATK_3] += dev_gnwt_ChaseTol.GetInt();
			bHasAttack = true;
		}

		if ( myParams.m_AttackTimers[GON_ATK_6].CanAttack() )
		{
			iWeights[GON_ATK_6] += dev_gnwt_Roar.GetInt();
			bHasAttack = true;
		}

		if ( HasCondition( COND_HEAVY_DAMAGE ) )
		{
			Vector dir = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
			VectorNormalize(dir);

			GetMotor()->SetIdealYaw( -dir );

			iWeights[GON_ATK_8] += dev_gnwt_Cover.GetInt();
			bHasAttack = true;
		}

		if ( HasCondition( COND_SEE_ENEMY ) )
		{
			if ( HasCondition( COND_GONARCH_SPIT ) )
			{
				iWeights[GON_ATK_SPIT] += dev_gnwt_SpitUn.GetInt();
				bHasAttack = true;
			}

			if ( HasCondition( COND_HEAVY_DAMAGE ) )
			{
				Vector dir = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
				VectorNormalize( dir );

				GetMotor()->SetIdealYaw( -dir );

				iWeights[GON_ATK_8] += dev_gnwt_Cover.GetInt();
				bHasAttack = true;
			}
		}
		else
		{
			iWeights[GON_ATK_7] += dev_gnwt_PatrolUn.GetInt();
			bHasAttack = true;
		}

		if ( !bHasAttack )
		{
			// Fire that we're unable to reach our target!
			if ( GetEnemy() && GetEnemy()->IsPlayer() )
			{
				m_OnLostPlayer.FireOutput( this, this );
			}

			m_OnLostEnemy.FireOutput( this, this );
			GetEnemies()->MarkAsEluded( GetEnemy() );

			// Move randomly for the moment
			return SCHED_GONARCH_CANT_ATTACK;
		}
	}
	else
	{
		bool bEnemyOccluded = HasCondition( COND_ENEMY_OCCLUDED );
		if ( bEnemyOccluded )
		{
#ifdef _MSC_VER
			int nWeight = dev_gnwt_Patrol.GetInt();
			iWeights[GON_ATK_7] += (int)( nWeight * ( myParams.m_flHPLost < 1.0f ? 2.0f : 1.0f ) );
#else
			iWeights[GON_ATK_7] += (int)( dev_gnwt_Patrol.GetInt() * ( myParams.m_flHPLost < 1.0f ? 2.0f : 1.0f ) );
#endif
		}

		if ( HasCondition( COND_GONARCH_CAN_SUMMON ) )
		{
			int nWeight;
			if ( myParams.m_iZone == 0 )
				nWeight = dev_gnwt_Summon.GetInt() * 0.5f;
			else if ( myParams.m_iZone == 1 )
				nWeight = dev_gnwt_Summon.GetInt();
			else
				nWeight = dev_gnwt_Summon.GetInt() * 2.0f;

			iWeights[GON_ATK_SUMMON] += nWeight;
		}

		if ( HasCondition( COND_GONARCH_SPIT ) )
		{
			iWeights[GON_ATK_SPIT] += dev_gnwt_Spit.GetInt();
		}

		if ( HasCondition( COND_GONARCH_CAN_CHARGE ) )
		{
			int nWeight = 0;
			if ( myParams.m_iZone == 0 )
			{
				nWeight = 0;
			}
			else if ( myParams.m_iZone == 1 )
			{
				nWeight = dev_gnwt_Charge.GetInt() / 2;
			}
			else if ( myParams.m_iZone > 3 )
			{
				nWeight = dev_gnwt_Charge.GetInt() * 2.0;
				if ( myParams.m_flEnemyDist > 2200 )
					nWeight *= 2.0f;
			}
			else
			{
				nWeight = dev_gnwt_Charge.GetInt();
			}
			nWeight *= ( bEnemyOccluded ? 0.65f : 1.0f );
			iWeights[GON_ATK_CHARGE] += nWeight;
		}

#ifdef _MSC_VER
		int nChaseWeight = dev_gnwt_Chase.GetInt();
		iWeights[GON_ATK_CHASE] += (int)( nChaseWeight * ( ( bEnemyOccluded && myParams.m_flHPLost < 2.0f && myParams.m_iZone > 2 ) ? 2.0f : 1.0f ) );
#else
		iWeights[GON_ATK_CHASE] += (int)( dev_gnwt_Chase.GetInt() * ( ( !bEnemyOccluded || myParams.m_flHPLost >= 2.0f || myParams.m_iZone < 3 ) ? 1.0f : 2.0f ) );
#endif
	}

	int iCumulative[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		nTotal += iWeights[i];
		iCumulative[i] = nTotal;
	}

	int nRandom = RandomInt( 0, nTotal );
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		if ( nRandom < iCumulative[i] )
		{
			switch ( i )
			{
			case GON_ATK_SUMMON:
				return SCHED_GONARCH_SUMMON;

			case GON_ATK_SPIT:
				{
					static int staticTEmp = 0;
					staticTEmp++;
				}
				return SCHED_GONARCH_SPIT_MORTAR_QUICK;

			case GON_ATK_CHARGE:
				OccupyStrategySlot( SQUAD_SLOT_GONARCH_CHARGE );
				return SCHED_GONARCH_CHARGE;

			case GON_ATK_3:
				return SCHED_GONARCH_CHASE_ENEMY_TOLERANCE;

			case GON_ATK_CHASE:
				return SCHED_GONARCH_CHASE_ENEMY;

			case GON_ATK_PHYSATTACK:
				return SCHED_GONARCH_PHYSICS_ATTACK;

			case GON_ATK_6:
				myParams.m_AttackTimers[GON_ATK_6].DoAttack( 0 );
				return SCHED_GONARCH_ROAR;

			case GON_ATK_7:
				return SCHED_GONARCH_PATROL_RUN;

			case GON_ATK_8:
				return SCHED_GONARCH_TAKE_COVER_FROM_ENEMY;

			case GON_ATK_SHOCKWAVE:
				return SCHED_GONARCH_SHOCK_WAVE;
			}
			break;
		}
	}

	return BaseClass::SelectSchedule();
}

int CNPC_Gonarch::SelectScheduleMapCChase()
{
	bool bInFlinch = IsCurSchedule( SCHED_GONARCH_FLINCH ) || IsCurSchedule( SCHED_GONARCH_FLINCH_QUICK ) ||
					 IsCurSchedule( SCHED_GONARCH_ROAR ) || IsCurSchedule( SCHED_GONARCH_ROAR_QUICK ) ||
					 IsCurSchedule( SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY ) || IsCurSchedule( SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK );

	if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR ) )
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = true;
	else
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = false;

	if ( m_iDeathTaunt != 1 && ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() ) )
	{
		if ( IsCurSchedule( SCHED_GONARCH_ROAR ) )
			return SCHED_GONARCH_TAUNT;
		return SCHED_GONARCH_ROAR;
	}

	if ( ( IsCurSchedule( SCHED_GONARCH_CHARGE_TARGET ) || IsCurSchedule( SCHED_GONARCH_FIND_CHARGE_POSITION ) ) && m_bGodMode )
	{
		m_bGodMode = false;
	}

	// Charge after a target if it's set
	if ( m_hChargeTarget && m_hChargeTargetPosition )
	{
		ClearCondition( COND_GONARCH_HAS_CHARGE_TARGET );
		ClearHintGroup();

		if ( m_hChargeTarget->IsAlive() == false )
		{
			m_hChargeTarget	= NULL;
			m_hChargeTargetPosition = NULL;
			SetEnemy( m_hOldTarget );

			if ( m_hOldTarget == NULL )
			{
				m_NPCState = NPC_STATE_ALERT;
			}
		}
		else
		{
			m_hOldTarget = GetEnemy();
			SetEnemy( m_hChargeTarget );
			UpdateEnemyMemory( m_hChargeTarget, m_hChargeTarget->GetAbsOrigin() );

			//If we can't see the target, run to somewhere we can
			if ( ShouldCharge( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), false ) == false )
				return SCHED_GONARCH_FIND_CHARGE_POSITION;

			return SCHED_GONARCH_CHARGE_TARGET;
		}
	}

	if ( !g_pGameRules->IsSkillLevel( SKILL_HARD ) && HasCondition( COND_GONARCH_ROAR_LONG ) && !bInFlinch )
		return SCHED_GONARCH_ROAR;

	if ( !g_pGameRules->IsSkillLevel( SKILL_HARD ) && HasCondition( COND_GONARCH_ROAR_QUICK ) && !bInFlinch )
		return SCHED_GONARCH_ROAR_QUICK;

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_GONARCH_MELEE_ATTACK1;

	if ( HasCondition( COND_GONARCH_PHYSICS_TARGET_CHASE ) )
		return SCHED_GONARCH_PHYSICS_ATTACK;

	if ( HasCondition( COND_GONARCH_FLINCH ) && !bInFlinch )
	{
		if ( g_pGameRules->IsSkillLevel( SKILL_EASY ) )
		{
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown_chase.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY;
		}

		if ( g_pGameRules->IsSkillLevel( SKILL_MEDIUM ) )
		{
			bool bQuick = gpGlobals->curtime > m_flNextRoarTime;
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown_chase.GetFloat();
			return bQuick ? SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK : SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY;
		}

		if ( g_pGameRules->IsSkillLevel( SKILL_HARD ) )
		{
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown_chase.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK;
		}
	}

	if ( HasCondition( COND_GONARCH_TAUNT ) )
	{
		ClearCondition( COND_GONARCH_TAUNT );
		return SCHED_GONARCH_ROAR;
	}

	if ( m_NPCState != NPC_STATE_COMBAT || !GetEnemy() )
		return BaseClass::SelectSchedule();

	ClearHintGroup();

	bool bFailedChase = GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY || GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ||
						GetFailSchedule()->GetId() == SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR;

	bool bUnreachable = HasCondition( COND_ENEMY_UNREACHABLE );

	return SCHED_GONARCH_CHASE_ENEMY_TOLERANCE;
}

int CNPC_Gonarch::SelectScheduleMapACaveRun()
{
	ClearCondition( COND_GONARCH_SHOULD_ATTACK_MAPA_CAVES );

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_GONARCH_MELEE_ATTACK1;

	if ( m_hChaseTargetGonACave && !IsCurSchedule( SCHED_GONARCH_CHASE_MAPA_CAVES ) )
		return SCHED_GONARCH_CHASE_MAPA_CAVES;

	if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR ) )
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = true;
	else
		myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = false;

	if ( m_iDeathTaunt != 1 && ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() ) )
	{
		m_iDeathTaunt = 2;
		return SCHED_GONARCH_TAUNT;
	}

	int iWeights[GON_ATK_COUNT];
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		iWeights[i] = 0;
	}

	if ( m_NPCState == NPC_STATE_COMBAT && GetEnemy() )
	{
		if ( HasCondition( COND_GONARCH_CAN_SUMMON ) && myParams.m_iUnknown08 != GON_ATK_SUMMON )
		{
			iWeights[GON_ATK_SUMMON] += 100;
		}

		iWeights[GON_ATK_BALLSPIT] += 350;
		iWeights[GON_ATK_SPIT] += 200;
	}

	int iCumulative[GON_ATK_COUNT];
	int nTotal = 0;
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		nTotal += iWeights[i];
		iCumulative[i] = nTotal;
	}

	int nRandom = RandomInt( 0, nTotal );
	int nAttack = -1;
	for ( int i = 0; i < GON_ATK_COUNT; i++ )
	{
		if ( nRandom < iCumulative[i] )
		{
			nAttack = i;
			break;
		}
	}

	myParams.m_iUnknown08 = nAttack;

	switch ( nAttack )
	{
	case GON_ATK_SUMMON:
		return SCHED_GONARCH_SUMMON;

	case GON_ATK_4:
		return SCHED_GONARCH_MELEE_ATTACK1;

	case GON_ATK_SPIT:
		{
			static int staticTEmp = 0;
			staticTEmp++;
		}
		return SCHED_GONARCH_SPIT_MORTAR_QUICK;

	case GON_ATK_BALLSPIT:
		return SCHED_GONARCH_SPIT_BALLSACK;

	case GON_ATK_SHOCKWAVE:
		return SCHED_GONARCH_SHOCK_WAVE;

	default:
		return SCHED_GONARCH_CHASE_MAPA_CAVES;
	}
}

bool CNPC_Gonarch::CNavigator::GetStoppingPath( CAI_WaypointList *pClippedWaypoints )
{
	return BaseClass::GetStoppingPath( pClippedWaypoints );
}

void CNPC_Gonarch::DestroyGlows( void )
{
	if ( m_hCaveGlow[0] )
	{
		UTIL_Remove( m_hCaveGlow[0] );

		// reset it to NULL in case there is a double death cleanup for some reason.
		m_hCaveGlow[0] = NULL;
	}

	if ( m_hCaveGlow[1] )
	{
		UTIL_Remove( m_hCaveGlow[1] );

		// reset it to NULL in case there is a double death cleanup for some reason.
		m_hCaveGlow[1] = NULL;
	}
}

void CNPC_Gonarch::CreateGlow( CSprite **pSprite, const char *pAttachName )
{
	if ( pSprite == NULL )
		return;

	// Create the glow sprite
	*pSprite = CSprite::SpriteCreate( "sprites/grubflare1.vmt", GetLocalOrigin(), false );
	Assert( *pSprite );
	if ( *pSprite == NULL )
		return;

	(*pSprite)->TurnOn();
	(*pSprite)->SetTransparency( kRenderWorldGlow, 156, 169, 121, 164, kRenderFxNoDissipation );
	(*pSprite)->SetScale( 1.0f );
	(*pSprite)->SetGlowProxySize( 16.0f );
	int nAttachment = LookupAttachment( pAttachName );
	(*pSprite)->SetParent( this, nAttachment );
	(*pSprite)->SetLocalOrigin( vec3_origin );

	// Don't uselessly animate, we're a static sprite!
	(*pSprite)->SetThink( NULL );
	(*pSprite)->SetNextThink( TICK_NEVER_THINK );
}


bool CNPC_Gonarch::CalculateSpitLocation( int iAttachment, Vector vecTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity )
{
	Vector vecStart = GetAbsOrigin();
	vecStart.z += 180.0f;
	Vector vecAttachment;
	QAngle angAttachment;
	if ( GetAttachment( iAttachment, vecAttachment, angAttachment ) )
	{
		vecStart = vecAttachment;
	}

	vecSpitStart = vecStart;
	vecSpitTarget = vecTarget;
	vecSpitVelocity = VecCheckSplatToss2( this, vecStart, vecSpitTarget, sk_gonarch_spit_height.GetFloat(), 2.0f );

	if ( vecSpitVelocity == vec3_origin )
		return false;

	return true;
}

bool CNPC_Gonarch::CalculateSpitLocation_insta_quicker( int iAttachment, Vector vecTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity )
{
	Vector vecStart = GetAbsOrigin();
	vecStart.z += 180.0f;
	Vector vecAttachment;
	QAngle angAttachment;
	if ( GetAttachment( iAttachment, vecAttachment, angAttachment ) )
	{
		vecStart = vecAttachment;
	}

	vecSpitStart = vecStart;
	vecSpitTarget = vecTarget;
	vecSpitVelocity = VecCheckSplatToss2( this, vecStart, vecSpitTarget, sk_gonarch_spit_height_insta_quickers.GetFloat(), 1.5f );

	if ( vecSpitVelocity == vec3_origin )
		return false;

	return true;
}

bool CNPC_Gonarch::CalculateSpitLocationOffset( int iAttachment, Vector vecTarget, Vector vecOffset, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity )
{
	Vector vecStart = GetAbsOrigin();
	vecStart.z += 180.0f;
	Vector vecAttachment;
	QAngle angAttachment;
	if ( GetAttachment( iAttachment, vecAttachment, angAttachment ) )
	{
		vecStart = vecAttachment;
	}

	vecSpitStart = vecStart;
	vecSpitTarget = vecTarget + vecOffset;
	vecSpitVelocity = VecCheckSplatToss2( this, vecStart, vecSpitTarget, sk_gonarch_spit_height.GetFloat(), 2.0f );

	if ( vecSpitVelocity == vec3_origin )
		return false;

	return true;
}

void CNPC_Gonarch::ShockWaveAttack( void )
{
	myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].DoAttack( 0 );

	float flRange = sk_gonarch_shockwave_range_fa.GetFloat();
	if ( m_tGSState == GONARCHSTATE_PHASE1_MAPA )
	{
		flRange = sk_gonarch_shockwave_range.GetFloat();
	}

	RadiusDamage( CTakeDamageInfo( this, this, 50, DMG_CLUB ), GetAbsOrigin(), flRange, CLASS_ALIEN_MONSTER, NULL );
}

bool CNPC_Gonarch::CalculateBallSpitLocation( int iAttachment, CBaseEntity *pTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity )
{
	Vector vecStart = GetAbsOrigin();
	vecStart.z += 180.0f;
	Vector vecAttachment;
	QAngle angAttachment;
	if ( GetAttachment( iAttachment, vecAttachment, angAttachment ) )
	{
		vecStart = vecAttachment;
	}

	static Vector mins( -1, -1, -1 );
	static Vector maxs( 1, 1, 1 );

	float flSpeed = sk_gonarch_ballspit_speed.GetFloat();

	float flDist = myParams.m_flEnemyDist;
	float flHeight;
	if ( flDist < 3000 )
	{
		float flExtra = clamp( flDist - 1000.0f, 0.0f, 2500.0f ) * 0.15f;
		flHeight = ( myParams.m_flEnemyDist < sk_gonarch_ballspit_cone_change_dist.GetFloat() ? 50.0f : 35.0f ) + flExtra;
	}
	else
	{
		flHeight = clamp( flDist - 2200.0f, 0.0f, 2600.0f ) * 0.25f + 300.0f;
	}

	Vector vecTarget = pTarget->GetAbsOrigin();
	if ( sk_gonarch_ballspit_prediction.GetBool() && RandomInt( 0, 100 ) < sk_gonarch_ballspit_prediction_chance.GetInt() )
	{
		float flPredictionTime = sk_gonarch_ballspit_prediction_time.GetFloat();
		float flTime = sk_gonarch_ballspit_prediction_time.GetFloat();
		vecTarget += pTarget->GetAbsVelocity() * Vector( 1.0f, 1.0f, 0.0f ) * flTime;
	}

#ifdef _MSC_VER
	vecTarget.z += flHeight;
	vecSpitStart = vecStart;
	vecSpitTarget = vecTarget;
#else
	vecSpitStart = vecStart;
	vecSpitTarget = vecTarget;
	vecSpitTarget.z += flHeight;
#endif
	vecSpitVelocity = VecCheckThrow( this, vecSpitStart, vecSpitTarget, flSpeed, UTIL_ScaleForGravity( 10 ), &mins, &maxs );

	if ( vecSpitVelocity == vec3_origin )
		return false;

	return true;
}

bool CNPC_Gonarch::CalculateBallSpitLocation2( int iAttachment, CBaseEntity *pTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity )
{
	Vector vecStart = GetAbsOrigin();
	Vector vecAttachment;
	QAngle angAttachment;
	if ( !GetAttachment( iAttachment, vecAttachment, angAttachment ) )
	{
		vecStart.z += 180.0f;
	}
	else
	{
		vecStart = vecAttachment;
	}

	static Vector mins( -1, -1, -1 );
	static Vector maxs( 1, 1, 1 );

	Vector vecTarget = pTarget->GetAbsOrigin();
	vecSpitStart = vecStart;
	vecSpitTarget = vecTarget;
	vecSpitVelocity = VecCheckThrow( this, vecSpitStart + Vector( 0, 0, 10 ), vecSpitTarget, 1000.0f, UTIL_ScaleForGravity( 800 ), &mins, &maxs );

	if ( vecSpitVelocity == vec3_origin )
		return false;

	return true;
}

bool CNPC_Gonarch::CalculateBallWaveLocation( int iAttachment, CBaseEntity *pTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity )
{
	Vector vecStart = GetAbsOrigin();
	vecStart.z += 180.0f;
	Vector vecAttachment;
	QAngle angAttachment;
	if ( GetAttachment( iAttachment, vecAttachment, angAttachment ) )
	{
		vecStart = vecAttachment;
	}

	static Vector mins( -1, -1, -1 );
	static Vector maxs( 1, 1, 1 );

	float flSpeed = sk_gonarch_ballspitwave_speed.GetFloat();

	float flDist = myParams.m_flEnemyDist;
	float flHeight;
	if ( flDist < 3000 )
	{
		float flExtra = clamp( flDist - 1000.0f, 0.0f, 2100.0f ) * 0.15f;
		flHeight = ( myParams.m_flEnemyDist < sk_gonarch_ballspit_cone_change_dist.GetFloat() ? 50.0f : 35.0f ) + flExtra;
	}
	else
	{
		flHeight = clamp( flDist - 2200.0f, 0.0f, 2200.0f ) * 0.2f + 300.0f;
	}

	Vector vecTarget = pTarget->GetAbsOrigin();
	if ( sk_gonarch_ballspit_prediction.GetBool() && RandomInt( 0, 100 ) < sk_gonarch_ballspit_prediction_chance.GetInt() )
	{
		float flPredictionTime = sk_gonarch_ballspit_prediction_time.GetFloat();
		float flTime = sk_gonarch_ballspit_prediction_time.GetFloat();
		vecTarget += pTarget->GetAbsVelocity() * Vector( 1.0f, 1.0f, 0.0f ) * flTime;
	}

	vecSpitStart = vecStart;
	vecSpitTarget = vecTarget + Vector( 0, 0, flHeight );
	vecSpitVelocity = VecCheckThrow( this, vecSpitStart, vecTarget + Vector( 0, 0, flHeight ), flSpeed, UTIL_ScaleForGravity( 10 ), &mins, &maxs );

	if ( vecSpitVelocity == vec3_origin )
		return false;

	return true;
}

bool CNPC_Gonarch::CalculateBallWaveLocation2( int iAttachment, CBaseEntity *pTarget, Vector &vecSpitStart, Vector &vecSpitTarget, Vector &vecSpitVelocity )
{
	Vector vecStart = GetAbsOrigin();
	vecStart.z += 180.0f;
	Vector vecAttachment;
	QAngle angAttachment;
	if ( GetAttachment( iAttachment, vecAttachment, angAttachment ) )
	{
		vecStart = vecAttachment;
	}

	static Vector mins( -1, -1, -1 );
	static Vector maxs( 1, 1, 1 );

	Vector vecTarget = pTarget->GetAbsOrigin();
	if ( sk_gonarch_ballspit_prediction.GetBool() && RandomInt( 0, 100 ) < sk_gonarch_ballspit_prediction_chance.GetInt() )
	{
		float flPredictionTime = sk_gonarch_ballspit_prediction_time.GetFloat();
		float flTime = sk_gonarch_ballspit_prediction_time.GetFloat();
		const Vector &vecVelocity = pTarget->GetAbsVelocity();
		vecTarget = Vector( vecVelocity.x, vecVelocity.y, vecVelocity.z * 0.0f ) * flTime + vecTarget;
	}

	vecSpitStart = vecStart;
	vecSpitTarget = vecTarget;
	vecSpitVelocity = VecCheckThrow( this, vecSpitStart + Vector( 0, 0, 10 ), vecSpitTarget, 1000.0f, UTIL_ScaleForGravity( 400 ), &mins, &maxs );

	if ( vecSpitVelocity == vec3_origin )
		return false;

	return true;
}

void CNPC_Gonarch::LaunchMortar( void )
{
	static int idMortar = -1;
	if ( idMortar < 0 )
		idMortar = LookupAttachment( "top_spit" );

	if ( m_hMortarSpitTarget )
	{
		CBaseEntity *pTarget = m_hMortarSpitTarget;
		Vector vecTargetOrigin = pTarget->GetAbsOrigin();
		myParams.m_flEnemyDist = vecTargetOrigin.DistTo( GetAbsOrigin() );

		Vector vecTarget = pTarget->GetAbsOrigin();
		bool bResult;
		if ( m_bMortarUnknown7578 )
			bResult = CalculateSpitLocation_insta_quicker( idMortar, vecTarget, m_vecUnknown75a4[0], m_vecUnknown75ec[0], m_vSpitVelocity[0] );
		else
			bResult = CalculateSpitLocation( idMortar, vecTarget, m_vecUnknown75a4[0], m_vecUnknown75ec[0], m_vSpitVelocity[0] );

		m_hMortarSpitTarget = NULL;

		if ( !bResult )
			return;
	}
	else if ( m_tGSState == GONARCHSTATE_FINAL_ARENA_3 )
	{
		GON_ATK_STATE_t &spit = myParams.m_AttackTimers[GON_ATK_SPIT];
		spit.m_flNextAttackTime = gpGlobals->curtime + RandomFloat( 0.1f, 1.0f ) * spit.m_flInterval;
	}
	else
	{
		myParams.m_AttackTimers[GON_ATK_SPIT].DoAttack( 0 );
	}

	if ( m_vSpitVelocity[0] == vec3_origin )
		return;

	CPASAttenuationFilter filter( this );

	if ( m_MortarParams.m_bPredict && !m_bMortarUnknown7578 )
	{
		EmitSound( filter, entindex(), "gonarch.LaunchMortar" );

		Vector vecTarget = GetEnemy()->GetAbsOrigin();
		if ( m_MortarParams.m_flPredictionTime > 0 && RandomInt( 0, 100 ) > 50 )
		{
			UTIL_PredictedPosition( GetEnemy(), 0.2f, &vecTarget );
		}

		Vector vecOffset = m_Positions7724[0];
		m_Positions7724.Remove( 0 );
		bool bResult = CalculateSpitLocationOffset( idMortar, vecTarget, vecOffset, m_vecUnknown75a4[0], m_vecUnknown75ec[0], m_vSpitVelocity[0] );

		vecOffset = m_Positions7724[0];
		m_Positions7724.Remove( 0 );
		if ( bResult )
			bResult = CalculateSpitLocationOffset( idMortar, vecTarget, vecOffset, m_vecUnknown75a4[1], m_vecUnknown75ec[1], m_vSpitVelocity[1] );

		vecOffset = m_Positions7724[0];
		m_Positions7724.Remove( 0 );
		if ( bResult )
			CalculateSpitLocationOffset( idMortar, vecTarget, vecOffset, m_vecUnknown75a4[2], m_vecUnknown75ec[2], m_vSpitVelocity[2] );

		for ( int i = 0; i < 3; i++ )
		{
			CBMortar::Shoot( this, m_vecUnknown75a4[i], m_vSpitVelocity[i], m_MortarParams );
		}
	}
	else
	{
		CBMortar::Shoot( this, m_vecUnknown75a4[0], m_vSpitVelocity[0], m_bMortarUnknown7578 ? m_MortarParams2 : m_MortarParams );
	}

	m_bMortarUnknown7578 = false;
}

void CNPC_Gonarch::LaunchBallSpit( void )
{
	static int idBallSpit = -1;
	if ( idBallSpit < 0 )
		idBallSpit = LookupAttachment( "ball_spit" );

	if ( m_hBallSpitTarget )
	{
		CBaseEntity *pTarget = m_hBallSpitTarget;
		Vector vecTargetOrigin = pTarget->GetAbsOrigin();
		myParams.m_flEnemyDist = ( vecTargetOrigin - GetAbsOrigin() ).Length();

		bool bResult = CalculateBallSpitLocation( idBallSpit, pTarget, m_vecUnknown7610[0], m_vecUnknown7610[2], m_vecUnknown7610[1] );
		m_hBallSpitTarget = NULL;
		if ( !bResult )
			return;
	}
	else
	{
		myParams.m_AttackTimers[GON_ATK_BALLSPIT].DoAttack( 0 );
	}

	CBaseEntity *pEnemy = GetEnemy();
	Vector vecEnemyOrigin = pEnemy->GetAbsOrigin();
	myParams.m_flEnemyDist = ( vecEnemyOrigin - GetAbsOrigin() ).Length();
#line 5794

	{
		Vector vecStart, vecTarget, vecVelocity;
		bool bResult = CalculateBallSpitLocation( idBallSpit, pEnemy, vecStart, vecTarget, vecVelocity );
		m_hBallSpitTarget = NULL;
		if ( bResult )
		{
			m_vecUnknown7610[0] = vecStart;
			m_vecUnknown7610[2] = vecTarget;
			m_vecUnknown7610[1] = vecVelocity;
		}
	}

	if ( m_vecUnknown7610[1].IsZero() )
		return;

	CPASAttenuationFilter filter( this );
	EmitSound( filter, entindex(), "npc_gonarch.ball.spit" );

	float flSpeed = VectorNormalize( m_vecUnknown7610[1] );
	CShotManipulator manipulator( m_vecUnknown7610[1] );

	int nCount = sk_gonarch_ballspit_count.GetInt();
	Vector vecSpread = ( myParams.m_flEnemyDist < sk_gonarch_ballspit_cone_change_dist.GetFloat() ) ? sk_gonarch_ballspit_cone_close_range.GetVector() : sk_gonarch_ballspit_cone_long_range.GetVector();

	for ( int i = 0; i < nCount; i++ )
	{
		Vector vecVelocity = manipulator.ApplySpread( vecSpread ) * flSpeed;
		QAngle angles = RandomAngle( 0, 360 );
		AngularImpulse angVelocity = RandomAngularImpulse( -720, 720 );
		CBlackMesaBaseDetonator::Create( DETENATOR_SPIT, m_vecUnknown7610[0], angles, vecVelocity, angVelocity, this );
		GetShotRegulator()->OnFiredWeapon();
	}
}

void CNPC_Gonarch::LaunchBallSpitWave( void )
{
	static int idBallSpitWave = -1;
	if ( idBallSpitWave < 0 )
		idBallSpitWave = LookupAttachment( "ball_spit_wave" );

	{
		CBaseEntity *pEnemy = GetEnemy();
		Vector vecPredicted;
		UTIL_PredictedPosition( pEnemy, 0.5f, &vecPredicted );
		Vector vecDiff = vecPredicted;
		myParams.m_flEnemyDist = ( vecDiff - GetAbsOrigin() ).Length();

		Vector vecStart, vecTarget, vecVelocity;
		bool bResult = CalculateBallWaveLocation( idBallSpitWave, pEnemy, vecStart, vecTarget, vecVelocity );
		m_hBallSpitTarget = NULL;
		if ( bResult )
		{
			m_vecUnknown7634[0] = vecStart;
			m_vecUnknown7634[2] = vecTarget;
			m_vecUnknown7634[1] = vecVelocity;
		}
	}

	myParams.m_AttackTimers[GON_ATK_BALLSPITWAVE].DoAttack( 0 );

	if ( m_vecUnknown7634[1].IsZero() )
		return;

	CPASAttenuationFilter filter( this );
	EmitSound( filter, entindex(), "npc_gonarch.ball.spit" );

	float flSpeed = VectorNormalize( m_vecUnknown7634[1] );
	CShotManipulator manipulator( m_vecUnknown7634[1] );

	int nCount = sk_gonarch_ballspitwave_count.GetInt();
	Vector vecSpread = ( myParams.m_flEnemyDist < sk_gonarch_ballwave_cone_change_dist.GetFloat() ) ? sk_gonarch_ballwave_cone_close_range.GetVector() : sk_gonarch_ballwave_cone_long_range.GetVector();

	for ( int i = 0; i < nCount; i++ )
	{
		Vector vecVelocity = manipulator.ApplySpread( vecSpread ) * flSpeed;
		QAngle angles = RandomAngle( 0, 360 );
		AngularImpulse angVelocity = RandomAngularImpulse( -720, 720 );
		CBlackMesaBaseDetonator::Create( DETENATOR_SPIT, m_vecUnknown7634[0], angles, vecVelocity, angVelocity, this );
		GetShotRegulator()->OnFiredWeapon();
	}
}

bool CNPC_Gonarch::RememberFailedPhysicsTarget( CBaseEntity *pTarget )
{
	// Already in the list?
	if ( m_FailedPhysicsTargets.Find( pTarget ) != m_FailedPhysicsTargets.InvalidIndex() )
		return true;

	// We're not holding on to any more
	if ( ( m_FailedPhysicsTargets.Count() + 1 ) > MAX_FAILED_PHYSOBJECTS )
		return false;

	m_FailedPhysicsTargets.AddToTail( pTarget );

	return true;
}

void CNPC_Gonarch::FoundEnemy( void )
{
	m_flAngerNoiseTime = gpGlobals->curtime + 2.0f;
	SetState( NPC_STATE_COMBAT );
}

void CNPC_Gonarch::LostEnemy( void )
{
	m_flSearchNoiseTime = gpGlobals->curtime + 2.0f;
	SetState( NPC_STATE_ALERT );

	m_OnLostPlayer.FireOutput( this, this );
}

bool CNPC_Gonarch::ShouldWatchEnemy( void )
{
	Activity nActivity = GetActivity();

	if ( ( nActivity == ACT_GONARCH_SEARCH ) || 
		 ( nActivity == ACT_GONARCH_PEEK_ENTER ) || 
		 ( nActivity == ACT_GONARCH_PEEK_EXIT ) || 
		 ( nActivity == ACT_GONARCH_PEEK1 ) || 
		 ( nActivity == ACT_GONARCH_PEEK_SIGHTED ) || 
		 ( nActivity == ACT_GONARCH_SHOVE_PHYSOBJECT ) || 
		 ( nActivity == ACT_GONARCH_PHYSHIT_FR ) || 
		 ( nActivity == ACT_GONARCH_PHYSHIT_FL ) || 
		 ( nActivity == ACT_GONARCH_PHYSHIT_RR ) || 
		 ( nActivity == ACT_GONARCH_PHYSHIT_RL ) || 
		 ( nActivity == ACT_GONARCH_CHARGE_CRASH ) || 
		 ( nActivity == ACT_GONARCH_CHARGE_HIT ) ||
		 ( nActivity == ACT_GONARCH_CHARGE_ANTICIPATION ) )
	{
		return false;
	}

	return true;
}

unsigned char CNPC_Gonarch::GetBleedingLevel( void ) const
{
	if ( m_iHealth > ( m_iMaxHealth >> 1 ) )
	{	// greater than 50%
		return 0;
	}
	else if ( m_iHealth > ( m_iMaxHealth >> 2 ) )
	{	// less than 50% but greater than 25%
		return 1;
	}
	else
	{
		return 2;
	}
}

void CNPC_Gonarch::SetupStateData( GONARCHSTATE_t state )
{
	SetNextAttack( -1.0f );

	m_bUnknown7677 = false;
	m_bUnknown76c0 = false;

	m_CoverPositionsHI.RemoveAll();
	if ( m_strCoverTargetsHI != NULL_STRING )
	{
		CBaseEntity *pEntity = NULL;
		do
		{
			pEntity = gEntList.FindEntityByName( pEntity, STRING( m_strCoverTargetsHI ) );
			if ( pEntity )
			{
				m_CoverPositionsHI.AddToTail( pEntity->GetAbsOrigin() );
			}
		} while ( pEntity && m_CoverPositionsHI.Count() < 16 );
	}

	m_AttackPositionsHI.RemoveAll();
	if ( m_strAttackTargetsHI != NULL_STRING )
	{
		CBaseEntity *pEntity = NULL;
		do
		{
			pEntity = gEntList.FindEntityByName( pEntity, STRING( m_strAttackTargetsHI ) );
			if ( pEntity )
			{
				m_AttackPositionsHI.AddToTail( pEntity->GetAbsOrigin() );
			}
		} while ( pEntity && m_AttackPositionsHI.Count() < 16 );
	}

	myParams.Reset();
	SetupMortarParams( state );

	switch ( state )
	{
	case GONARCHSTATE_IDLE:
		myParams.m_iMaxLiveCrabs = dev_gn_max_livecrabs.GetInt();
		myParams.m_bUnknown35 = false;
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flInterval = dev_gn_cd_Summon_minCD_mapA_caves.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_nMaxInWindow = 0;
		break;

	case GONARCHSTATE_INTRO:
	case GONARCHSTATE_PHASE1_MAPA:
		myParams.m_iMaxLiveCrabs = dev_gn_max_livecrabs.GetInt();
		myParams.m_bUnknown35 = true;
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flInterval = dev_gn_cd_Summon_minCD.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flWindow = dev_gn_cd_Summon.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_nMaxInWindow = dev_gn_cnt_Summon.GetInt();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flInterval = dev_gn_cd_Spit_minCD.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flWindow = dev_gn_cd_Spit.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_nMaxInWindow = dev_gn_cnt_Spit.GetInt();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_flInterval = dev_gn_cd_Charge_min.GetFloat();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_flWindow = dev_gn_cd_Charge.GetFloat();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_nMaxInWindow = dev_gn_cnt_Charge.GetInt();
		myParams.m_AttackTimers[GON_ATK_3].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_3].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_3].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_4].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_4].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_4].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_PHYSATTACK].m_flInterval = dev_gn_cd_PhysAttack_minCD.GetFloat();
		myParams.m_AttackTimers[GON_ATK_PHYSATTACK].m_flWindow = dev_gn_cd_PhysAttack.GetFloat();
		myParams.m_AttackTimers[GON_ATK_PHYSATTACK].m_nMaxInWindow = dev_gn_cnt_PhysAttack.GetInt();
		myParams.m_AttackTimers[GON_ATK_6].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_6].m_flWindow = 1.0f;
		myParams.m_AttackTimers[GON_ATK_6].m_nMaxInWindow = 1;
		myParams.m_AttackTimers[GON_ATK_7].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_7].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_7].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_8].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_8].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_8].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_CHASE].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_CHASE].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_CHASE].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_BALLSPIT].m_flInterval = dev_gn_cd_BallSpit_minCD.GetFloat();
		myParams.m_AttackTimers[GON_ATK_BALLSPIT].m_flWindow = dev_gn_cd_BallSpit.GetFloat();
		myParams.m_AttackTimers[GON_ATK_BALLSPIT].m_nMaxInWindow = dev_gn_cnt_BallSpit.GetInt();
		myParams.m_AttackTimers[GON_ATK_BALLSPITWAVE].m_flInterval = dev_gn_cd_BallSpitWave_minCD.GetFloat();
		myParams.m_AttackTimers[GON_ATK_BALLSPITWAVE].m_flWindow = dev_gn_cd_BallSpitWave.GetFloat();
		myParams.m_AttackTimers[GON_ATK_BALLSPITWAVE].m_nMaxInWindow = dev_gn_cnt_BallSpitWave.GetInt();
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_flWindow = dev_gn_cd_ShockWave.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_nMaxInWindow = dev_gn_cnt_ShockWave.GetInt();
		break;

	case GONARCHSTATE_PHASE2_CHASEMAP:
		myParams.m_iMaxLiveCrabs = dev_gn_max_livecrabs.GetInt();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_flWindow = dev_gn_cd_Charge.GetFloat();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_nMaxInWindow = dev_gn_cnt_Charge.GetInt();
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_flWindow = dev_gn_cd_ShockWave.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_nMaxInWindow = dev_gn_cnt_ShockWave.GetInt();
		break;

	case GONARCHSTATE_FINAL_ARENA:
	case GONARCHSTATE_NOT_USED:
	case GONARCHSTATE_CUSTOM_AI:
	default:
		myParams.m_iMaxLiveCrabs = dev_gn_max_livecrabs_fa.GetInt();
		myParams.m_bUnknown35 = true;
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flInterval = dev_gn_cd_Summon_minCD_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flWindow = dev_gn_cd_Summon_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_nMaxInWindow = dev_gn_cnt_Summon.GetInt();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flInterval = dev_gn_cd_Spit_minCD_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flWindow = dev_gn_cd_Spit_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_nMaxInWindow = dev_gn_cnt_Spit_fa.GetInt();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_flInterval = dev_gn_cd_Charge_minCD_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_flWindow = dev_gn_cd_Charge_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_nMaxInWindow = dev_gn_cnt_Charge_fa.GetInt();
		myParams.m_AttackTimers[GON_ATK_3].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_3].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_3].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_4].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_4].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_4].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_PHYSATTACK].m_flInterval = dev_gn_cd_PhysAttack_minCD_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_PHYSATTACK].m_flWindow = dev_gn_cd_PhysAttack.GetFloat();
		myParams.m_AttackTimers[GON_ATK_PHYSATTACK].m_nMaxInWindow = dev_gn_cnt_PhysAttack.GetInt();
		myParams.m_AttackTimers[GON_ATK_6].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_6].m_flWindow = 1.0f;
		myParams.m_AttackTimers[GON_ATK_6].m_nMaxInWindow = 1;
		myParams.m_AttackTimers[GON_ATK_7].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_7].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_7].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_8].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_8].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_8].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_CHASE].m_flInterval = dev_gn_cd_Chase_min_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_CHASE].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_CHASE].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_BALLSPIT].m_flInterval = dev_gn_cd_BallSpit_minCD.GetFloat();
		myParams.m_AttackTimers[GON_ATK_BALLSPIT].m_flWindow = dev_gn_cd_BallSpit.GetFloat();
		myParams.m_AttackTimers[GON_ATK_BALLSPIT].m_nMaxInWindow = dev_gn_cnt_BallSpit_fa.GetInt();
		myParams.m_AttackTimers[GON_ATK_BALLSPITWAVE].m_flInterval = dev_gn_cd_BallSpitWave_minCD_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_BALLSPITWAVE].m_flWindow = dev_gn_cd_BallSpitWave.GetFloat();
		myParams.m_AttackTimers[GON_ATK_BALLSPITWAVE].m_nMaxInWindow = dev_gn_cnt_BallSpitWave_fa.GetInt();
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_flInterval = dev_gn_cd_ShockWave_minCD_fa.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_flWindow = dev_gn_cd_ShockWave.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_nMaxInWindow = dev_gn_cnt_ShockWave.GetInt();
		break;

	case GONARCHSTATE_MAPB_CLIFF:
		myParams.m_iMaxLiveCrabs = dev_gn_max_livecrabs.GetInt();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flInterval = dev_gn_cd_Spit_mapb_cliff.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_SPIT].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_6].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_6].m_flWindow = 1.0f;
		myParams.m_AttackTimers[GON_ATK_6].m_nMaxInWindow = 1;
		break;

	case GONARCHSTATE_FINAL_ARENA_3:
		myParams.m_iMaxLiveCrabs = dev_gn_max_livecrabs_fa3.GetInt();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flInterval = dev_gn_cd_Summon_minCD_fa3.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flWindow = dev_gn_cd_Summon_fa3.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_nMaxInWindow = dev_gn_cnt_Summon.GetInt();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flInterval = dev_gn_cd_Spit_minCD_fa3.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flWindow = 0;
		myParams.m_AttackTimers[GON_ATK_SPIT].m_nMaxInWindow = 0;
		myParams.m_AttackTimers[GON_ATK_6].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_6].m_flWindow = 1.0f;
		myParams.m_AttackTimers[GON_ATK_6].m_nMaxInWindow = 1;
		break;

	case GONARCHSTATE_CRYSTALCAVE_MAPC:
		myParams.m_iMaxLiveCrabs = dev_gn_max_livecrabs.GetInt();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flInterval = dev_gn_cd_Summon_minCD.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flWindow = dev_gn_cd_Summon.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_nMaxInWindow = dev_gn_cnt_Summon.GetInt();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flInterval = dev_gn_cd_Spit_minCD_mapc_cave.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_flWindow = dev_gn_cd_Spit.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SPIT].m_nMaxInWindow = dev_gn_cnt_Spit.GetInt();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_flWindow = dev_gn_cd_Charge.GetFloat();
		myParams.m_AttackTimers[GON_ATK_CHARGE].m_nMaxInWindow = dev_gn_cnt_Charge.GetInt();
		myParams.m_AttackTimers[GON_ATK_6].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_6].m_flWindow = 1.0f;
		myParams.m_AttackTimers[GON_ATK_6].m_nMaxInWindow = 1;
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_flInterval = 0;
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_flWindow = dev_gn_cd_ShockWave.GetFloat();
		myParams.m_AttackTimers[GON_ATK_SHOCKWAVE].m_nMaxInWindow = dev_gn_cnt_ShockWave.GetInt();
		break;

	case GONARCHSTATE_CHASE_MAPC:
		myParams.m_iMaxLiveCrabs = dev_gn_max_livecrabs.GetInt();
		break;

	case GONARCHSTATE_BALL_SPIT:
	case GONARCHSTATE_BALL_WAVE:
	case GONARCHSTATE_SUMMON:
	case GONARCHSTATE_CHASE:
	case GONARCHSTATE_MORTAR:
	case GONARCHSTATE_CHARGE:
	case GONARCHSTATE_SHOCK_WAVE:
	case GONARCHSTATE_PHYSX:
	case GONARCHSTATE_PHYSX2:
	case GONARCHSTATE_GONA_RUN_TO_CAVE:
		break;
	case GONARCHSTATE_MORTARSPAM:
		break;
	case GONARCHSTATE_IDLE_FOREVER:
		break;
	case GONARCHSTATE_MORTAR_ACID:
		break;
	}
}

void CNPC_Gonarch::SetupMortarParams( GONARCHSTATE_t state )
{
	m_bMortarUnknown7578 = false;

	switch ( state )
	{
	case GONARCHSTATE_MAPB_CLIFF:
		m_MortarParams.m_nType = 1;
		m_MortarParams.m_flDamage = sk_gonarch_spit_dmg.GetFloat() * 0.5f;
		m_MortarParams.m_flRadius = sk_gonarch_spit_blast_radius.GetFloat() * 0.5f;
		m_MortarParams.m_flScale = 0.75f;
		m_MortarParams.m_flExplodeDelay = sk_gonarch_spit_bomb_explode_delay.GetFloat();
		m_MortarParams.m_flPredictionTime = 0;
		m_MortarParams.m_bPredict = false;
		break;

	case GONARCHSTATE_FINAL_ARENA:
	case GONARCHSTATE_NOT_USED:
	case GONARCHSTATE_MORTARSPAM:
		m_MortarParams.m_nType = 1;
		m_MortarParams.m_flDamage = sk_gonarch_spit_dmg.GetFloat() * 0.5f;
		m_MortarParams.m_flRadius = sk_gonarch_spit_blast_radius.GetFloat() * 0.5f;
		m_MortarParams.m_flScale = 0.75f;
		m_MortarParams.m_flExplodeDelay = sk_gonarch_spit_bomb_explode_delay.GetFloat();
		m_MortarParams.m_flPredictionTime = sk_gonarch_spit_prediction_time_fa.GetFloat();
		m_MortarParams.m_bPredict = true;
		break;

	case GONARCHSTATE_FINAL_ARENA_3:
	case GONARCHSTATE_MORTAR_ACID:
		m_MortarParams.m_nType = 2;
		m_MortarParams.m_flDamage = sk_gonarch_spit_acid_bomb_damage.GetFloat();
		m_MortarParams.m_flRadius = sk_gonarch_spit_acid_bomb_radius.GetFloat();
		m_MortarParams.m_flScale = 0.75f;
		m_MortarParams.m_flExplodeDelay = sk_gonarch_spit_acid_bomb_explode_delay.GetFloat();
		m_MortarParams.m_flPredictionTime = sk_gonarch_spit_prediction_time_fa3.GetFloat();
		m_MortarParams.m_bPredict = true;
		break;

	case GONARCHSTATE_CHASE_MAPC:
		m_MortarParams.m_nType = 0;
		m_MortarParams.m_flDamage = sk_gonarch_spit_dmg.GetFloat() * 0.5f;
		m_MortarParams.m_flRadius = sk_gonarch_spit_blast_radius.GetFloat();
		m_MortarParams.m_flScale = 1.0f;
		m_MortarParams.m_flExplodeDelay = 0;
		m_MortarParams.m_flPredictionTime = 0;
		m_MortarParams.m_bPredict = false;
		break;

	default:
		m_MortarParams.m_nType = 1;
		m_MortarParams.m_flDamage = sk_gonarch_spit_dmg.GetFloat();
		m_MortarParams.m_flRadius = sk_gonarch_spit_blast_radius.GetFloat();
		m_MortarParams.m_flScale = 1.0f;
		m_MortarParams.m_flExplodeDelay = sk_gonarch_spit_bomb_explode_delay.GetFloat();
		m_MortarParams.m_flPredictionTime = 0;
		m_MortarParams.m_bPredict = false;
		break;
	}

	m_MortarParams2.m_nType = 0;
	m_MortarParams2.m_flDamage = sk_gonarch_spit_dmg.GetFloat() * 0.5f;
	m_MortarParams2.m_flRadius = sk_gonarch_spit_blast_radius.GetFloat() * 0.5f;
	m_MortarParams2.m_flScale = 1.0f;
	m_MortarParams2.m_flExplodeDelay = 0;
	m_MortarParams2.m_flPredictionTime = 0;
	m_MortarParams2.m_bPredict = false;
}

int CNPC_Gonarch::MeleeAttack1Conditions( float flDot, float flDist )
{
	// Don't attack again too soon
	if ( GetNextAttack() > gpGlobals->curtime && !( m_tGSState == GONARCHSTATE_PHASE2_CHASEMAP || m_tGSState == GONARCHSTATE_CHASE_MAPC || m_tGSState == GONARCHSTATE_CRYSTALCAVE_MAPC ) )
		return 0;

	// While charging, we can't melee attack
	if ( IsCurSchedule( SCHED_GONARCH_CHARGE ) )
		return 0;

	if ( m_tGSState == GONARCHSTATE_PHASE2_CHASEMAP || m_tGSState == GONARCHSTATE_CHASE_MAPC || m_tGSState == GONARCHSTATE_FINAL_ARENA )
	{
		// Predict where they'll be and see if that's within range
		Vector vecExtrapolatedPos;
		UTIL_PredictedPosition( GetEnemy(), 0.25f, &vecExtrapolatedPos );
#ifdef _MSC_VER
		float flPredDist = ( GetAbsOrigin() - vecExtrapolatedPos ).Length();
#else
		const Vector vecDelta = GetAbsOrigin() - vecExtrapolatedPos;
		float flPredDist = FastSqrt( vecDelta.y * vecDelta.y + vecDelta.z * vecDelta.z + vecDelta.x * vecDelta.x );
#endif
#line 6247
		if ( flPredDist > GONARCH_MELEE1_RANGE && flDist > GONARCH_MELEE1_RANGE )
			return COND_TOO_FAR_TO_ATTACK;
	}
	else
	{
		// Must be close enough
		if ( flDist > GONARCH_MELEE1_RANGE )
			return COND_TOO_FAR_TO_ATTACK;
	}

	// Must be within a viable cone
	if ( flDot < GONARCH_MELEE1_CONE )
		return COND_NOT_FACING_ATTACK;

	// If the enemy is on top of me, I'm allowed to hit the sucker
	if ( GetEnemy()->GetGroundEntity() == this )
		return COND_CAN_MELEE_ATTACK1;

	trace_t	tr;
	TraceHull_SkipPhysics( WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), Vector(-10,-10,-10), Vector(10,10,10), MASK_SHOT_HULL, this, COLLISION_GROUP_NONE, &tr, VPhysicsGetObject()->GetMass() * 0.5 );

	// If we hit anything, go for it
	if ( tr.fraction < 1.0f )
		return COND_CAN_MELEE_ATTACK1;

	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CNPC_Gonarch::ShouldCharge( const Vector &startPos, const Vector &endPos, bool bCheckForCancel )
{
	// Don't charge in tight spaces unless forced to
	if ( m_tGSState == GONARCHSTATE_CHASE_MAPC && !(m_hChargeTarget.Get() && m_hChargeTarget->IsAlive()) )
		return false;

	// Must have a target
	if ( !GetEnemy() )
		return false;

	// No one else in the squad can be charging already
	if ( IsStrategySlotRangeOccupied( SQUAD_SLOT_GONARCH_CHARGE, SQUAD_SLOT_GONARCH_CHARGE ) )
		return false;

	// Don't check the distance once we start charging
	if ( !bCheckForCancel )
	{
		float distance = UTIL_DistApprox2D( startPos, endPos );

		// Must be within our tolerance range
		if ( ( distance < GONARCH_CHARGE_MIN ) || ( distance > GONARCH_CHARGE_MAX ) )
			return false;
	}

	//FIXME: We'd like to exclude small physics objects from this check!

	// We only need to hit the endpos with the edge of our bounding box
	Vector vecDir = endPos - startPos;
	VectorNormalize( vecDir );
	float flWidth = WorldAlignSize().x * 0.5;
	Vector vecTargetPos = endPos - (vecDir * flWidth);

	// See if we can directly move there
	AIMoveTrace_t moveTrace;
	GetMoveProbe()->MoveLimit( NAV_GROUND, startPos, vecTargetPos, MASK_NPCSOLID_BRUSHONLY, GetEnemy(), &moveTrace );
	
	// Draw the probe
	if ( g_debug_gonarch.GetInt() == 1 )
	{
		Vector	enemyDir	= (vecTargetPos - startPos);
		float	enemyDist	= VectorNormalize( enemyDir );

		NDebugOverlay::BoxDirection( startPos, GetHullMins(), GetHullMaxs() + Vector(enemyDist,0,0), enemyDir, 0, 255, 0, 18, 1.0f );
	}

	// If we're not blocked, charge
	if ( IsMoveBlocked( moveTrace ) )
	{
		// Don't allow it if it's too close to us
		if ( UTIL_DistApprox( WorldSpaceCenter(), moveTrace.vEndPosition ) < GONARCH_CHARGE_MIN )
			return false;

		// Allow some special cases to not block us
		if ( moveTrace.pObstruction != NULL )
		{
			// If we've hit the world, see if it's a cliff
			if ( moveTrace.pObstruction == GetContainingEntity( INDEXENT(0) ) )
			{	
				// Can't be too far above/below the target
				if ( fabs( moveTrace.vEndPosition.z - vecTargetPos.z ) > StepHeight() )
					return false;

				// Allow it if we got pretty close
				if ( UTIL_DistApprox( moveTrace.vEndPosition, vecTargetPos ) < 64 )
					return true;
			}

			// Hit things that will take damage
			if ( moveTrace.pObstruction->m_takedamage != DAMAGE_NO )
				return true;

			// Hit things that will move
			if ( moveTrace.pObstruction->GetMoveType() == MOVETYPE_VPHYSICS )
				return true;
		}

		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Gonarch::Shove( void )
{
	if ( GetNextAttack() > gpGlobals->curtime )
		return;

	CBaseEntity *pHurt = NULL;
	CBaseEntity *pTarget;

	pTarget = ( m_hShoveTarget == NULL ) ? GetEnemy() : m_hShoveTarget.Get();

	if ( pTarget == NULL )
	{
		m_hShoveTarget = NULL;
		return;
	}

	//Always damage bullseyes if we're scripted to hit them
	if ( pTarget->Classify() == CLASS_BULLSEYE )
	{
		pTarget->TakeDamage( CTakeDamageInfo( this, this, 1.0f, DMG_CRUSH ) );
		m_hShoveTarget = NULL;
		return;
	}

	float damage = sk_gonarch_dmg_shove.GetFloat();
	bool bPlayerDamage = ( damage != 250 && pTarget->IsPlayer() );

	if ( m_tGSState == GONARCHSTATE_CHASE_MAPC && pTarget->IsPlayer() )
		damage = sk_gonarch_dmg_shove_mapC_chase.GetFloat();

	if ( m_tGSState == GONARCHSTATE_PHASE2_CHASEMAP && pTarget->IsPlayer() )
		damage = sk_gonarch_dmg_shove_mapB_chase.GetFloat();

	if ( m_tGSState == GONARCHSTATE_GONA_RUN_TO_CAVE && pTarget->IsPlayer() )
		damage = sk_gonarch_dmg_shove_mapa_caves_chase.GetFloat();

	if ( pTarget->IsPlayer() && RandomInt( 0, 100 ) < 60 )
		SetCondition( COND_GONARCH_TAUNT );

	// If the target's still inside the shove cone, ensure we hit him	
	Vector vecForward, vecEnd;
	AngleVectors( GetAbsAngles(), &vecForward );
  	float flDistSqr = ( pTarget->WorldSpaceCenter() - WorldSpaceCenter() ).LengthSqr();
  	Vector2D v2LOS = ( pTarget->WorldSpaceCenter() - WorldSpaceCenter() ).AsVector2D();
  	Vector2DNormalize(v2LOS);
  	float flDot	= DotProduct2D (v2LOS, vecForward.AsVector2D() );
	if ( flDistSqr < (GONARCH_MELEE1_RANGE*GONARCH_MELEE1_RANGE) && flDot >= GONARCH_MELEE1_CONE )
	{
		vecEnd = pTarget->WorldSpaceCenter();
	}
	else
	{
		vecEnd = WorldSpaceCenter() + ( BodyDirection3D() * GONARCH_MELEE1_RANGE );
	}

	// Use the melee trace to ensure we hit everything there
	trace_t tr;
	CTakeDamageInfo	dmgInfo( this, this, damage, DMG_SLASH );
	CTraceFilterMelee traceFilter( this, COLLISION_GROUP_NONE, &dmgInfo, 1.0, true );
	Ray_t ray;
	ray.Init( WorldSpaceCenter(), vecEnd, Vector(-16,-16,-16), Vector(16,16,16) );
	enginetrace->TraceRay( ray, MASK_SHOT_HULL, &traceFilter, &tr );
	pHurt = tr.m_pEnt;

	// Knock things around
	ImpactShock( tr.endpos, 150.0f, 250.0f );

	if ( pHurt )
	{
		Vector	traceDir = tr.endpos - tr.startpos;
		VectorNormalize( traceDir );

		// Generate enough force to make a 75kg guy move away at 600 in/sec
		Vector vecForce = traceDir * ImpulseScale( 75, 600 );
		CTakeDamageInfo info( this, this, vecForce, tr.endpos, damage, DMG_CLUB );

		m_hShoveTarget = NULL;

		EmitSound( "NPC_Gonarch.HitHard" );

		// If the player, throw him around
		if ( pHurt->IsPlayer() )
		{
			SetNextAttack( gpGlobals->curtime + 0.1f );

			if ( m_tGSState == GONARCHSTATE_PHASE1_MAPA || m_tGSState == GONARCHSTATE_FINAL_ARENA || m_tGSState == GONARCHSTATE_CUSTOM_AI )
			{
				//Punch the view
				pHurt->ViewPunch( UTIL_QAngleFromConVar( sk_gonarch_viewpunch_shove ) );

				//Shake the screen
				UTIL_ScreenShake( pHurt->GetAbsOrigin(), 100.0, 1.5, 1.0, 2, SHAKE_START );

				Vector forward, up;
				AngleVectors( GetLocalAngles(), &forward, NULL, &up );
				pHurt->ApplyAbsVelocityImpulse( forward * 550 * 0.8f + up * 450 * 0.8f );
			}
			else
			{
				//Punch the view
				pHurt->ViewPunch( UTIL_QAngleFromConVar( sk_gonarch_viewpunch_shove_nerfed ) );

				//Shake the screen
				UTIL_ScreenShake( pHurt->GetAbsOrigin(), 75.0, 1.5, 1.0, 2, SHAKE_START );

				Vector forward, up;
				AngleVectors( GetLocalAngles(), &forward, NULL, &up );
				pHurt->ApplyAbsVelocityImpulse( forward * 550 * 0.4f + up * 450 * 0.4f );
			}

			//Red damage indicator
			color32 red = {128,0,0,128};
			UTIL_ScreenFade( pHurt, red, 1.0f, 0.1f, FFADE_IN );
		}	
		else
		{
			SetNextAttack( gpGlobals->curtime + 0.1f );

			m_hShoveTarget = NULL;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CTraceFilterCharge : public CTraceFilterEntitiesOnly
{
public:
	// It does have a base, but we'll never network anything below here..
	DECLARE_CLASS_NOBASE( CTraceFilterCharge );
	
	CTraceFilterCharge( const IHandleEntity *passentity, int collisionGroup, CNPC_Gonarch *pAttacker )
		: m_pPassEnt(passentity), m_collisionGroup(collisionGroup), m_pAttacker(pAttacker)
	{
	}
	
	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
	{
		if ( !StandardFilterRules( pHandleEntity, contentsMask ) )
			return false;

		if ( !PassServerEntityFilter( pHandleEntity, m_pPassEnt ) )
			return false;

		// Don't test if the game code tells us we should ignore this collision...
		CBaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );
		
		if ( pEntity )
		{
			if ( !pEntity->ShouldCollide( m_collisionGroup, contentsMask ) )
				return false;
			
			if ( !g_pGameRules->ShouldCollide( m_collisionGroup, pEntity->GetCollisionGroup() ) )
				return false;

			if ( pEntity->m_takedamage == DAMAGE_NO )
				return false;

			// Translate the vehicle into its driver for damage
			if ( pEntity->GetServerVehicle() != NULL )
			{
				CBaseEntity *pDriver = pEntity->GetServerVehicle()->GetPassenger();

				if ( pDriver != NULL )
				{
					pEntity = pDriver;
				}
			}
	
			Vector	attackDir = pEntity->WorldSpaceCenter() - m_pAttacker->WorldSpaceCenter();
			VectorNormalize( attackDir );

			float	flDamage = ( pEntity->IsPlayer() ) ? sk_gonarch_dmg_shove.GetFloat() : 250;;

			CTakeDamageInfo info( m_pAttacker, m_pAttacker, flDamage, DMG_CRUSH );
			CalculateMeleeDamageForce( &info, attackDir, info.GetAttacker()->WorldSpaceCenter(), 4.0f );

			CBaseCombatCharacter *pVictimBCC = pEntity->MyCombatCharacterPointer();

			// Only do these comparisons between NPCs
			if ( pVictimBCC )
			{
				// Can only damage other NPCs that we hate
				if ( m_pAttacker->IRelationType( pEntity ) == D_HT )
				{
					pEntity->TakeDamage( info );
					return true;
				}
			}
			else
			{
				// Otherwise just damage passive objects in our way
				pEntity->TakeDamage( info );
				Pickup_ForcePlayerToDropThisObject( pEntity );
			}
		}

		return false;
	}

public:
	const IHandleEntity *m_pPassEnt;
	int					m_collisionGroup;
	CNPC_Gonarch	*m_pAttacker;
};

void CNPC_Gonarch::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( nEvent == AE_GONARCH_CHARGE_EARLYOUT && !g_pGameRules->IsSkillLevel( SKILL_EASY ) &&
		 ( m_tGSState == GONARCHSTATE_FINAL_ARENA || m_tGSState == GONARCHSTATE_CUSTOM_AI ) )
	{
		// Cancel the charge if it's no longer valid
		if ( ShouldCharge( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), true ) == false )
		{
			myParams.m_AttackTimers[GON_ATK_CHARGE].m_flNextAttackTime = gpGlobals->curtime + myParams.m_AttackTimers[GON_ATK_CHARGE].m_flInterval * 0.5f;
			SetSchedule( SCHED_GONARCH_CHARGE_CANCEL );
		}

		return;
	}

	if ( nEvent == AE_GONARCH_SCREENSHAKE )
	{
		char token[256];
		const char *p = pEvent->options;
		float flAmplitude = 0.0f;
		float flFrequency = 0.0f;
		float flDuration = 0.0f;
		float flRadius = 0.0f;

		p = nexttoken( token, p, ' ' );
		if ( token[0] )
		{
			flAmplitude = atof( token );
		}

		p = nexttoken( token, p, ' ' );
		if ( token[0] )
		{
			flFrequency = atof( token );
		}

		p = nexttoken( token, p, ' ' );
		if ( token[0] )
		{
			flDuration = atof( token );
		}

		p = nexttoken( token, p, ' ' );
		if ( token[0] )
		{
			flRadius = atof( token );
		}

		UTIL_ScreenShake( GetAbsOrigin(), flAmplitude, flFrequency, flDuration, flRadius, SHAKE_START );
		return;
	}

	// Don't handle anim events after death
	if ( m_NPCState == NPC_STATE_DEAD )
	{
		BaseClass::HandleAnimEvent( pEvent );
		return;
	}

	if ( nEvent == AE_GONARCH_SHOVE_PHYSOBJECT )
	{
		myParams.m_AttackTimers[GON_ATK_PHYSATTACK].DoAttack( 0 );

		CBaseEntity *pEnemy = GetEnemy();

		if ( m_hPhysicsTarget == NULL )
		{
			// Disrupt other objects near us anyway
			ImpactShock( WorldSpaceCenter(), 150, 250.0f );
			return;
		}

		if ( pEnemy != NULL )
		{
			//Setup the throw velocity
			IPhysicsObject *physObj = m_hPhysicsTarget->VPhysicsGetObject();
			Vector vecShoveVel = ( pEnemy->GetAbsOrigin() - m_hPhysicsTarget->WorldSpaceCenter() );
			VectorNormalize( vecShoveVel );

			// Must still be close enough to our target
			Vector shoveDir = m_hPhysicsTarget->WorldSpaceCenter() - WorldSpaceCenter();
			float shoveDist = VectorNormalize( shoveDir );
			if ( shoveDist > 300.0f )
			{
				// Pick a new target next time (this one foiled us!)
				RememberFailedPhysicsTarget( m_hPhysicsTarget );
				m_hPhysicsTarget = NULL;
				return;
			}

			{
				Vector vecTargetDir = vecShoveVel;

				// Get our shove direction
				GetPhysicsShoveDir( m_hPhysicsTarget, physObj->GetMass(), &vecShoveVel );

				// If the player isn't looking at me, be more forgiving about hitting them
				if ( !m_bPlayerInHealingPool && HasCondition( COND_ENEMY_FACING_ME ) == false )
				{
					// Build an arc around the top of the target that we'll offset our aim by
					float flSin, flCos;
					float flRad = random->RandomFloat( 0, M_PI / 6.0f ); // +/- 30 deg
					if ( random->RandomInt( 0, 1 ) )
						flRad *= -1.0f;

					SinCos( flRad, &flSin, &flCos );

					// Rotate the 2-d circle to be "facing" along our shot direction
					Vector vecArc;
					QAngle vecAngles;
					VectorAngles( vecTargetDir, vecAngles );
					VectorRotate( Vector( 0.0f, flCos, flSin ), vecAngles, vecArc );

					// Find the radius by which to avoid the player
					float flOffsetRadius = ( m_hPhysicsTarget->CollisionProp()->BoundingRadius() + GetEnemy()->CollisionProp()->BoundingRadius() ) * 1.5f;

					// Add this to our velocity to offset it
					vecShoveVel += ( vecArc * flOffsetRadius );
				}

				// Factor out mass
				vecShoveVel *= physObj->GetMass() * 1.25f;

				float flDragCoef = 0.0f;
				physObj->SetDragCoefficient( &flDragCoef, &flDragCoef );
			}

			//Send it flying
			AngularImpulse angVel( random->RandomFloat(-180, 180), 100, random->RandomFloat(-360, 360) );
			physObj->ApplyForceCenter( vecShoveVel );
			physObj->AddVelocity( NULL, &angVel );
		}

		//Display dust
		Vector vecRandom = RandomVector( -1, 1 );
		VectorNormalize( vecRandom );
		g_pEffects->Dust( m_hPhysicsTarget->WorldSpaceCenter(), vecRandom, 64.0f, 32 );

		// If it's being held by the player, break that bond
		Pickup_ForcePlayerToDropThisObject( m_hPhysicsTarget );

		EmitSound( "NPC_Gonarch.HitHard" );

		//Clear the state information, we're done
		ClearCondition( COND_GONARCH_PHYSICS_TARGET );
		ClearCondition( COND_GONARCH_PHYSICS_TARGET_INVALID );

		// Disrupt other objects near it, including the m_hPhysicsTarget if we had no valid enemy
		ImpactShock( m_hPhysicsTarget->WorldSpaceCenter(), 150, 250.0f, pEnemy != NULL ? m_hPhysicsTarget : NULL );

		// Notify any squad members that we're no longer monopolizing this object
		if ( GetSquad() != NULL )
		{
			GetSquad()->BroadcastInteraction( g_interactionGonarchShovedPhysicsObject, (void *)((CBaseEntity *)m_hPhysicsTarget), this );
		}

		m_hPhysicsTarget = NULL;
		m_FailedPhysicsTargets.RemoveAll();

		return;
	}

	if ( nEvent == AE_GONARCH_CHARGE_HIT )
	{
		UTIL_ScreenShake( GetAbsOrigin(), 32.0f, 4.0f, 1.0f, 512, SHAKE_START );
		EmitSound( "NPC_Gonarch.HitHard" );

		Vector	startPos = GetAbsOrigin();
		float	checkSize = ( CollisionProp()->BoundingRadius() + 8.0f );
		Vector	endPos = startPos + ( BodyDirection3D() * checkSize );

		CTraceFilterCharge traceFilter( this, COLLISION_GROUP_NONE, this );

		Ray_t ray;
		ray.Init( startPos, endPos, GetHullMins(), GetHullMaxs() );

		trace_t tr;
		enginetrace->TraceRay( ray, MASK_SHOT, &traceFilter, &tr );

		if ( g_debug_gonarch.GetInt() == 1 )
		{
			Vector hullMaxs = GetHullMaxs();
			hullMaxs.x += checkSize;

			NDebugOverlay::BoxDirection( startPos, GetHullMins(), hullMaxs, BodyDirection2D(), 100, 255, 255, 20, 1.0f );
		}

		if ( m_hChargeTarget && m_hChargeTarget->IsAlive() == false )
		{
			m_hChargeTarget = NULL;
			m_hChargeTargetPosition = NULL;
		}

		// Cause a shock wave from this point which will distrupt nearby physics objects
		ImpactShock( tr.endpos, 256, 500 );

		m_fShoveAttackPitFallTimeLimit = gpGlobals->curtime + sk_gonarch_shove_pitfall_time_threshold.GetFloat();
		return;
	}

	if ( nEvent == AE_GONARCH_SHOVE )
	{
		EmitSound( "NPC_Gonarch.StepLight", pEvent->eventtime );
		Shove();
		return;
	}

	if ( nEvent == AE_GONARCH_FOOTSTEP_LIGHT )
	{
		if ( HasSpawnFlags( SF_GONARCH_INSIDE_FOOTSTEPS ) )
		{
			Footstep( false );
		}
		else
		{
			Footstep( false );
		}
		return;
	}

	if ( nEvent == AE_GONARCH_FOOTSTEP_HEAVY )
	{
		if ( HasSpawnFlags( SF_GONARCH_INSIDE_FOOTSTEPS ) )
		{
			Footstep( true );
		}
		else
		{
			Footstep( true );
		}
		return;
	}

	if ( nEvent == AE_GONARCH_VOICE_GROWL )
	{
		StartSounds();

		float duration = 0.0f;

		if ( random->RandomInt( 0, 10 ) < 6 )
		{
			duration = ENVELOPE_CONTROLLER.SoundPlayEnvelope( m_pGrowlHighSound, SOUNDCTRL_CHANGE_VOLUME, envGonarchFastGrowl, ARRAYSIZE(envGonarchFastGrowl) );
		}
		else
		{
			duration = 1.0f;
			EmitSound( "NPC_Gonarch.FrustratedRoar" );
			ENVELOPE_CONTROLLER.SoundFadeOut( m_pGrowlHighSound, 0.5f, false );
		}

		m_flAngerNoiseTime = gpGlobals->curtime + duration + random->RandomFloat( 2.0f, 4.0f );

		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pBreathSound, 0.0f, 0.1f );
		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pGrowlIdleSound, 0.0f, 0.1f );

		m_flBreathTime = gpGlobals->curtime + duration - 0.2f;

		EmitSound( "NPC_Gonarch.Anger" );
		return;
	}

	if ( nEvent == AE_GONARCH_VOICE_BARK )
	{
		StartSounds();

		float duration = ENVELOPE_CONTROLLER.SoundPlayEnvelope( m_pGrowlHighSound, SOUNDCTRL_CHANGE_VOLUME, envGonarchBark1, ARRAYSIZE(envGonarchBark1) );
		ENVELOPE_CONTROLLER.SoundPlayEnvelope( m_pConfusedSound, SOUNDCTRL_CHANGE_VOLUME, envGonarchBark2, ARRAYSIZE(envGonarchBark2) );

		m_flAngerNoiseTime = gpGlobals->curtime + duration + random->RandomFloat( 2.0f, 4.0f );

		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pBreathSound, 0.0f, 0.1f );
		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pGrowlIdleSound, 0.0f, 0.1f );

		m_flBreathTime = gpGlobals->curtime + duration - 0.2f;
		return;
	}

	if ( nEvent == AE_GONARCH_VOICE_PAIN )
	{
		StartSounds();

		float duration = ENVELOPE_CONTROLLER.SoundPlayEnvelope( m_pConfusedSound, SOUNDCTRL_CHANGE_VOLUME, envGonarchPain1, ARRAYSIZE(envGonarchPain1) );
		ENVELOPE_CONTROLLER.SoundPlayEnvelope( m_pGrowlHighSound, SOUNDCTRL_CHANGE_VOLUME, envGonarchBark2, ARRAYSIZE(envGonarchBark2) );

		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pBreathSound, 0.0f, 0.1f );
		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pGrowlIdleSound, 0.0f, 0.1f );

		m_flBreathTime = gpGlobals->curtime + duration - 0.2f;
		return;
	}

	if ( nEvent == AE_GONARCH_VOICE_SQUEEZE )
	{
		StartSounds();

		float duration = ENVELOPE_CONTROLLER.SoundPlayEnvelope( m_pGrowlHighSound, SOUNDCTRL_CHANGE_VOLUME, envGonarchSqueeze, ARRAYSIZE(envGonarchSqueeze) );

		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pBreathSound, 0.6f, random->RandomFloat( 2.0f, 4.0f ) );
		ENVELOPE_CONTROLLER.SoundChangePitch( m_pBreathSound, random->RandomInt( 60, 80 ), random->RandomFloat( 2.0f, 4.0f ) );

		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pGrowlIdleSound, 0.0f, 0.1f );

		m_flBreathTime = gpGlobals->curtime + ( duration * 0.5f );

		EmitSound( "NPC_Gonarch.Anger" );
		return;
	}

	if ( nEvent == AE_GONARCH_VOICE_SCRATCH )
	{
		StartSounds();

		float duration = random->RandomFloat( 2.0f, 4.0f );

		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pBreathSound, 0.6f, duration );
		ENVELOPE_CONTROLLER.SoundChangePitch( m_pBreathSound, random->RandomInt( 60, 80 ), duration );

		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pGrowlIdleSound, 0.0f, 0.1f );

		m_flBreathTime = gpGlobals->curtime + duration;

		EmitSound( "NPC_Gonarch.Anger" );
		return;
	}

	if ( nEvent == AE_GONARCH_VOICE_GRUNT )
	{
		StartSounds();

		float duration = ENVELOPE_CONTROLLER.SoundPlayEnvelope( m_pConfusedSound, SOUNDCTRL_CHANGE_VOLUME, envGonarchGrunt, ARRAYSIZE(envGonarchGrunt) );
		ENVELOPE_CONTROLLER.SoundPlayEnvelope( m_pGrowlHighSound, SOUNDCTRL_CHANGE_VOLUME, envGonarchGrunt2, ARRAYSIZE(envGonarchGrunt2) );

		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pBreathSound, 0.0f, 0.1f );
		ENVELOPE_CONTROLLER.SoundChangeVolume( m_pGrowlIdleSound, 0.0f, 0.1f );

		m_flBreathTime = gpGlobals->curtime + duration;
		return;
	}

	if ( nEvent == AE_GONARCH_SPIT_MORTAR || nEvent == AE_GONARCH_SPIT_MORTAR_2 || nEvent == AE_GONARCH_SPIT_MORTAR_3 )
	{
		LaunchMortar();
		return;
	}

	if ( nEvent == AE_GONARCH_SPIT_BALLSACK )
	{
		LaunchBallSpit();
		return;
	}

	if ( nEvent == AE_GONARCH_SPIT_BALLSACK_WAVE )
	{
		LaunchBallSpitWave();
		return;
	}

	if ( nEvent == AE_GONARCH_BEBCRAB_SPAWN_0 )
	{
		SummonCrabs( true );
		SummonCrabsInternal( m_nCrabsInSpawnQue / 3, 0 );
		return;
	}

	if ( nEvent == AE_GONARCH_BEBCRAB_SPAWN )
	{
		if ( m_tGSState == GONARCHSTATE_FINAL_ARENA || m_tGSState == GONARCHSTATE_CUSTOM_AI )
		{
			SummonCrabsInternal( m_nCrabsInSpawnQue / 3, m_nCrabsInSpawnQue / 3 );
		}
		else
		{
			SummonCrabs( false );
		}
		return;
	}

	if ( nEvent == AE_GONARCH_BEBCRAB_SPAWN_2 )
	{
		SummonCrabsInternal( m_nCrabsInSpawnQue / 3, ( m_nCrabsInSpawnQue * 2 ) / 3 );
		return;
	}

	if ( nEvent == AE_GONARCH_BEBCRAB_SPAWN_DROP )
	{
		SummonCrabsInternalDrop( 3 );
		return;
	}

	if ( nEvent == AE_GONARCH_SHOCKWAVE )
	{
		ShockWaveAttack();
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

#define	MIN_FOOTSTEP_NEAR_DIST	Square( 80*12.0f )// ft

//-----------------------------------------------------------------------------
// Purpose: Plays a footstep sound with temporary distance fades
// Input  : bHeavy - Larger back hoof is considered a "heavy" step
//-----------------------------------------------------------------------------
void CNPC_Gonarch::Footstep( bool bHeavy )
{
	CBasePlayer *pPlayer = AI_GetSinglePlayer();
	Assert( pPlayer != NULL );
	if ( pPlayer == NULL )
		return;

	float flDistanceToPlayerSqr = ( pPlayer->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr();
	float flNearVolume = RemapValClamped( flDistanceToPlayerSqr, Square(10*12.0f), MIN_FOOTSTEP_NEAR_DIST, VOL_NORM, 0.0f );

	EmitSound_t soundParams;
	CPASAttenuationFilter filter( this );

	if ( bHeavy )
	{
		if ( flNearVolume > 0.0f )
		{
			soundParams.m_pSoundName = "NPC_Gonarch.NearStepHeavy";
			soundParams.m_flVolume = flNearVolume;
			soundParams.m_nFlags = SND_CHANGE_VOL;
			EmitSound( filter, entindex(), soundParams );
		}

		EmitSound( "NPC_Gonarch.FarStepHeavy" );
	}
	else
	{
		if ( flNearVolume > 0.0f )
		{
			soundParams.m_pSoundName = "NPC_Gonarch.NearStepLight";
			soundParams.m_flVolume = flNearVolume;
			soundParams.m_nFlags = SND_CHANGE_VOL;
			EmitSound( filter, entindex(), soundParams );
		}

		EmitSound( "NPC_Gonarch.FarStepLight" );
	}
}

float GetCurrentGravity( void );

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pObject - 
//			*pOut - 
//-----------------------------------------------------------------------------
void CNPC_Gonarch::GetPhysicsShoveDir( CBaseEntity *pObject, float flMass, Vector *pOut )
{
	const Vector vecStart = pObject->WorldSpaceCenter();
	const Vector vecTarget = GetEnemy()->WorldSpaceCenter();
	
	const float flBaseSpeed = 800.0f;
	float flSpeed = RemapValClamped( flMass, 500.0f, 8000.0f, flBaseSpeed * 2.0f, flBaseSpeed );

	// Try the most direct route
	Vector vecToss = VecCheckThrow( this, vecStart, vecTarget, flSpeed, 1.0f );

	// If this failed then try a little faster (flattens the arc)
	if ( vecToss == vec3_origin )
	{
		vecToss = VecCheckThrow( this, vecStart, vecTarget, flSpeed * 1.25f, 1.0f );
		if ( vecToss == vec3_origin )
		{
			const float flGravity = GetCurrentGravity();

			vecToss = (vecTarget - vecStart);

			// throw at a constant time
			float time = vecToss.Length( ) / flSpeed;
			vecToss = vecToss * (1.0f / time);

			// adjust upward toss to compensate for gravity loss
			vecToss.z += flGravity * time * 0.5f;
		}
	}

	// Save out the result
	if ( pOut )
	{
		*pOut = vecToss;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pEvent - 
//-----------------------------------------------------------------------------
void CNPC_Gonarch::SetHeavyDamageAnim( const Vector &vecSource )
{
	Vector vFacing = BodyDirection2D();
	Vector vDamageDir = ( vecSource - WorldSpaceCenter() );

	vDamageDir.z = 0.0f;

	VectorNormalize( vDamageDir );

	Vector vDamageRight, vDamageUp;
	VectorVectors( vDamageDir, vDamageRight, vDamageUp );

	float damageDot = DotProduct( vFacing, vDamageDir );
	float damageRightDot = DotProduct( vFacing, vDamageRight );

	// See if it's in front
	if ( damageDot > 0.0f )
	{
		// See if it's right
		if ( damageRightDot > 0.0f )
		{
			m_nFlinchActivity = ACT_GONARCH_PHYSHIT_FR;
			m_nFlinchActivityQuick = ACT_GONARCH_PHYSHIT_FR_QUICK;
		}
		else
		{
			m_nFlinchActivity = ACT_GONARCH_PHYSHIT_FL;
			m_nFlinchActivityQuick = ACT_GONARCH_PHYSHIT_FL_QUICK;
		}
	}
	else
	{
		// Otherwise it's from behind
		if ( damageRightDot < 0.0f )
		{
			m_nFlinchActivity = ACT_GONARCH_PHYSHIT_RR;
			m_nFlinchActivityQuick = ACT_GONARCH_PHYSHIT_RR_QUICK;
		}
		else
		{
			m_nFlinchActivity = ACT_GONARCH_PHYSHIT_RL;
			m_nFlinchActivityQuick = ACT_GONARCH_PHYSHIT_RL_QUICK;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &info - 
//-----------------------------------------------------------------------------
void CNPC_Gonarch::TraceAttack( const CTakeDamageInfo &inputInfo, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	m_bUnknown7680 = false;

	CTakeDamageInfo info = inputInfo;

	// Bullets are weak against us, buckshot less so
	if ( info.GetDamageType() & DMG_BUCKSHOT )
	{
		info.ScaleDamage( 0.75f );
	}
	else if ( info.GetDamageType() & DMG_BULLET )
	{
		info.ScaleDamage( 0.25f );
	}

	if ( ptr->hitgroup >= 4000 )
	{
		m_bUnknown7680 = true;
		info.ScaleDamage( sk_gonarch_armoured_area_dmg_scale.GetFloat() );
	}
	// Make sure we haven't rounded down to a minimal amount
	else if ( info.GetDamage() < 1.0f )
	{
		info.SetDamage( 1.0f );
	}

	BaseClass::TraceAttack( info, vecDir, ptr, pAccumulator );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pTask - 
//-----------------------------------------------------------------------------
void ApplyChargeDamage( CBaseEntity *pGonarch, CBaseEntity *pTarget, float flDamage )
{
	Vector attackDir = ( pTarget->WorldSpaceCenter() - pGonarch->WorldSpaceCenter() );
	VectorNormalize( attackDir );
	Vector offset = RandomVector( -32, 32 ) + pTarget->WorldSpaceCenter();

	// Generate enough force to make a 75kg guy move away at 700 in/sec
	Vector vecForce = attackDir * ImpulseScale( 75, 700 );

	// Deal the damage
	CTakeDamageInfo	info( pGonarch, pGonarch, vecForce, offset, flDamage, DMG_CLUB );
	pTarget->TakeDamage( info );


}

//-----------------------------------------------------------------------------
// Purpose: A simple trace filter class to skip small moveable physics objects
//-----------------------------------------------------------------------------
class CTraceFilterSkipPhysics : public CTraceFilter
{
public:
	// It does have a base, but we'll never network anything below here..
	DECLARE_CLASS_NOBASE( CTraceFilterSkipPhysics );
	
	CTraceFilterSkipPhysics( const IHandleEntity *passentity, int collisionGroup, float minMass )
		: m_pPassEnt(passentity), m_collisionGroup(collisionGroup), m_minMass(minMass)
	{
	}
	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
	{
		if ( !StandardFilterRules( pHandleEntity, contentsMask ) )
			return false;

		if ( !PassServerEntityFilter( pHandleEntity, m_pPassEnt ) )
			return false;

		// Don't test if the game code tells us we should ignore this collision...
		CBaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );
		if ( pEntity )
		{
			if ( !pEntity->ShouldCollide( m_collisionGroup, contentsMask ) )
				return false;
			
			if ( !g_pGameRules->ShouldCollide( m_collisionGroup, pEntity->GetCollisionGroup() ) )
				return false;

			// don't test small moveable physics objects (unless it's an NPC)
			if ( !pEntity->IsNPC() && pEntity->GetMoveType() == MOVETYPE_VPHYSICS )
			{
				IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
				Assert(pPhysics);
				if ( pPhysics->IsMoveable() && pPhysics->GetMass() < m_minMass )
					return false;
			}

			// If we hit an antlion, don't stop, but kill it
			if ( pEntity->Classify() == CLASS_ICHTHYOSAUR )
			{
				CBaseEntity *pGuard = (CBaseEntity*)EntityFromEntityHandle( m_pPassEnt );
				ApplyChargeDamage( pGuard, pEntity, pEntity->GetHealth() );
				return false;
			}
		}

		return true;
	}



private:
	const IHandleEntity *m_pPassEnt;
	int m_collisionGroup;
	float m_minMass;
};

inline void TraceHull_SkipPhysics( const Vector &vecAbsStart, const Vector &vecAbsEnd, const Vector &hullMin, 
					 const Vector &hullMax,	unsigned int mask, const CBaseEntity *ignore, 
					 int collisionGroup, trace_t *ptr, float minMass )
{
	Ray_t ray;
	ray.Init( vecAbsStart, vecAbsEnd, hullMin, hullMax );
	CTraceFilterSkipPhysics traceFilter( ignore, collisionGroup, minMass );
	enginetrace->TraceRay( ray, mask, &traceFilter, ptr );
}

//-----------------------------------------------------------------------------
// Purpose: Return true if our charge target is right in front of the guard
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CNPC_Gonarch::EnemyIsRightInFrontOfMe( CBaseEntity **pEntity )
{
	if ( !GetEnemy() )
		return false;

	if ( (GetEnemy()->WorldSpaceCenter() - WorldSpaceCenter()).LengthSqr() < (156*156) )
	{
		Vector vecLOS = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() );
		vecLOS.z = 0;
		VectorNormalize( vecLOS );
		Vector vBodyDir = BodyDirection2D();
		if ( DotProduct( vecLOS, vBodyDir ) > 0.8 )
		{
			// He's in front of me, and close. Make sure he's not behind a wall.
			trace_t tr;
			UTIL_TraceLine( WorldSpaceCenter(), GetEnemy()->EyePosition(), MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
			if ( tr.m_pEnt == GetEnemy() )
			{
				*pEntity = tr.m_pEnt;
				return true;
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: While charging, look ahead and see if we're going to run into anything.
//			If we are, start the gesture so it looks like we're anticipating the hit.
//-----------------------------------------------------------------------------
void CNPC_Gonarch::ChargeLookAhead( void )
{
	trace_t	tr;
	Vector vecForward;
	GetVectors( &vecForward, NULL, NULL );
#ifdef BMS_WIN32_SERVER
	Vector vecTestPos = vecForward * m_flGroundSpeed * 0.75f;
	vecTestPos = GetAbsOrigin() + vecTestPos;
#else
	Vector vecTestPos = GetAbsOrigin() + ( vecForward * m_flGroundSpeed * 0.75 );
#endif
	Vector testHullMins = GetHullMins();
	Vector testHullMaxs = GetHullMaxs();
	testHullMins.z += StepHeight();
	TraceHull_SkipPhysics( GetAbsOrigin(), vecTestPos, testHullMins, GetHullMaxs(), MASK_SHOT_HULL, this, COLLISION_GROUP_NONE, &tr, VPhysicsGetObject()->GetMass() * 0.5 );

	//NDebugOverlay::Box( tr.startpos, testHullMins, GetHullMaxs(), 0, 255, 0, true, 0.1f );
	//NDebugOverlay::Box( vecTestPos, testHullMins, GetHullMaxs(), 255, 0, 0, true, 0.1f );

	if ( tr.fraction != 1.0 )
	{
		// Start playing the hit animation
		AddGesture( (Activity) ACT_GONARCH_CHARGE_ANTICIPATION );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handles the guard charging into something. Returns true if it hit the world.
//-----------------------------------------------------------------------------
bool CNPC_Gonarch::HandleChargeImpact( Vector vecImpact, CBaseEntity *pEntity )
{
	// Cause a shock wave from this point which will disrupt nearby physics objects
	ImpactShock( vecImpact, 128, 350 );

	// Did we hit anything interesting?
	if ( !pEntity || pEntity->IsWorld() )
	{
		// Robin: Due to some of the finicky details in the motor, the guard will hit
		//		  the world when it is blocked by our enemy when trying to step up 
		//		  during a moveprobe. To get around this, we see if the enemy's within
		//		  a volume in front of the guard when we hit the world, and if he is,
		//		  we hit him anyway.
		EnemyIsRightInFrontOfMe( &pEntity );

		// Did we manage to find him? If not, increment our charge miss count and abort.
		if ( pEntity->IsWorld() )
		{
			m_iChargeMisses++;
			return true;
		}
	}

	// Hit anything we don't like
	if ( IRelationType( pEntity ) == D_HT && ( GetNextAttack() < gpGlobals->curtime ) )
	{
		EmitSound( "NPC_Gonarch.Shove" );

		if ( !IsPlayingGesture( (Activity) ACT_GONARCH_CHARGE_HIT ) )
		{
			RestartGesture( (Activity) ACT_GONARCH_CHARGE_HIT );
		}
		
		ChargeDamage( pEntity );
		
		pEntity->ApplyAbsVelocityImpulse( ( BodyDirection2D() * 400 ) + Vector( 0, 0, 200 ) );

		if ( !pEntity->IsAlive() && GetEnemy() == pEntity )
		{
			SetEnemy( NULL );
		}

		SetNextAttack( gpGlobals->curtime + 2.0f );
		SetActivity( (Activity) ACT_GONARCH_CHARGE_STOP );

		// We've hit something, so clear our miss count
		m_iChargeMisses = 0;
		return false;
	}

	// Hit something we don't hate. If it's not moveable, crash into it.
	if ( pEntity->GetMoveType() == MOVETYPE_NONE || pEntity->GetMoveType() == MOVETYPE_PUSH )
		return true;

	// If it's a vphysics object that's too heavy, crash into it too.
	if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS )
	{
		IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
		if ( pPhysics )
		{
			// If the object is being held by the player, knock it out of his hands
			if ( pPhysics->GetGameFlags() & FVPHYSICS_PLAYER_HELD )
			{
				Pickup_ForcePlayerToDropThisObject( pEntity );
				return false;
			}

			if ( (!pPhysics->IsMoveable() || pPhysics->GetMass() > VPhysicsGetObject()->GetMass() * 0.5f ) )
				return true;
		}
	}

	return false;

	/*
	
	ROBIN: Wrote & then removed this. If we want to have large rocks that the guard
		   should smack around, then we should enable it.

	else
	{
		// If we hit a physics prop, smack the crap out of it. (large rocks)
		// Factor the object mass into it, because we want to move it no matter how heavy it is.
		if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS )
		{
			CTakeDamageInfo info( this, this, 250, DMG_BLAST );
			info.SetDamagePosition( vecImpact );
			float flForce = ImpulseScale( pEntity->VPhysicsGetObject()->GetMass(), 250 );
			flForce *= random->RandomFloat( 0.85, 1.15 );

			// Calculate the vector and stuff it into the takedamageinfo
			Vector vecForce = BodyDirection3D();
			VectorNormalize( vecForce );
			vecForce *= flForce;
			vecForce *= phys_pushscale.GetFloat();
			info.SetDamageForce( vecForce );

			pEntity->VPhysicsTakeDamage( info );
		}
	}
	*/
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : float
//-----------------------------------------------------------------------------
float CNPC_Gonarch::ChargeSteer( void )
{
	trace_t	tr;
	Vector	testPos, steer, forward, right;
	QAngle	angles;
	const float	testLength = m_flGroundSpeed * 0.15f;

	//Get our facing
	GetVectors( &forward, &right, NULL );

	steer = forward;

	const float faceYaw	= UTIL_VecToYaw( forward );

	//Offset right
	VectorAngles( forward, angles );
	angles[YAW] += 45.0f;
	AngleVectors( angles, &forward );

	//Probe out
	testPos = GetAbsOrigin() + ( forward * testLength );

	//Offset by step height
	Vector testHullMins = GetHullMins();
	testHullMins.z += (StepHeight() * 2);
	Vector testHullMaxs = GetHullMaxs();
	if ( testHullMaxs.z < testHullMins.z )
		testHullMins.z = 1.0f;

	//Probe
	TraceHull_SkipPhysics( GetAbsOrigin(), testPos, testHullMins, GetHullMaxs(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr, VPhysicsGetObject()->GetMass() * 0.5f );

	//Debug info
	if ( g_debug_gonarch.GetInt() == 1 )
	{
		if ( tr.fraction == 1.0f )
		{
  			NDebugOverlay::BoxDirection( GetAbsOrigin(), testHullMins, GetHullMaxs() + Vector(testLength,0,0), forward, 0, 255, 0, 8, 0.1f );
   		}
   		else
   		{
  			NDebugOverlay::BoxDirection( GetAbsOrigin(), testHullMins, GetHullMaxs() + Vector(testLength,0,0), forward, 255, 0, 0, 8, 0.1f );
		}
	}

	//Add in this component
	steer += ( right * 0.5f ) * ( 1.0f - tr.fraction );

	//Offset left
	angles[YAW] -= 90.0f;
	AngleVectors( angles, &forward );

	//Probe out
	testPos = GetAbsOrigin() + ( forward * testLength );

	// Probe
	TraceHull_SkipPhysics( GetAbsOrigin(), testPos, testHullMins, GetHullMaxs(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr, VPhysicsGetObject()->GetMass() * 0.5f );

	//Debug
	if ( g_debug_gonarch.GetInt() == 1 )
	{
		if ( tr.fraction == 1.0f )
		{
			NDebugOverlay::BoxDirection( GetAbsOrigin(), testHullMins, GetHullMaxs() + Vector(testLength,0,0), forward, 0, 255, 0, 8, 0.1f );
		}
		else
		{
			NDebugOverlay::BoxDirection( GetAbsOrigin(), testHullMins, GetHullMaxs() + Vector(testLength,0,0), forward, 255, 0, 0, 8, 0.1f );
		}
	}

	//Add in this component
	steer -= ( right * 0.5f ) * ( 1.0f - tr.fraction );

	//Debug
	if ( g_debug_gonarch.GetInt() == 1 )
	{
		NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + ( steer * 512.0f ), 255, 255, 0, true, 0.1f );
		NDebugOverlay::Cross3D( GetAbsOrigin() + ( steer * 512.0f ), Vector(2,2,2), -Vector(2,2,2), 255, 255, 0, true, 0.1f );

		NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + ( BodyDirection3D() * 256.0f ), 255, 0, 255, true, 0.1f );
		NDebugOverlay::Cross3D( GetAbsOrigin() + ( BodyDirection3D() * 256.0f ), Vector(2,2,2), -Vector(2,2,2), 255, 0, 255, true, 0.1f );
	}

	return UTIL_AngleDiff( UTIL_VecToYaw( steer ), faceYaw );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pTask - 
//-----------------------------------------------------------------------------
void CNPC_Gonarch::UpdateHead( void )
{
	float yaw = GetPoseParameter( m_poseHead_Yaw );
	float pitch = GetPoseParameter( m_poseHead_Pitch );

	// If we should be watching our enemy, turn our head
	if ( ShouldWatchEnemy() && ( GetEnemy() != NULL ) )
	{
		Vector	enemyDir = GetEnemy()->WorldSpaceCenter() - WorldSpaceCenter();
		VectorNormalize( enemyDir );
		
		float angle = VecToYaw( BodyDirection3D() );
		float angleDiff = VecToYaw( enemyDir );
		angleDiff = UTIL_AngleDiff( angleDiff, angle + yaw );

		SetPoseParameter( m_poseHead_Yaw, UTIL_Approach( yaw + angleDiff, yaw, 50 ) );

		angle = UTIL_VecToPitch( BodyDirection3D() );
		angleDiff = UTIL_VecToPitch( enemyDir );
		angleDiff = UTIL_AngleDiff( angleDiff, angle + pitch );

		SetPoseParameter( m_poseHead_Pitch, UTIL_Approach( pitch + angleDiff, pitch, 50 ) );
	}
	else
	{
		// Otherwise turn the head back to its normal position
		SetPoseParameter( m_poseHead_Yaw,	UTIL_Approach( 0, yaw, 10 ) );
		SetPoseParameter( m_poseHead_Pitch, UTIL_Approach( 0, pitch, 10 ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Gonarch::MaintainPhysicsTarget( void )
{
	if ( m_hPhysicsTarget == NULL || GetEnemy() == NULL )
		return;

	// Update our current target to make sure it's still valid
	float flTargetDistSqr = ( m_hPhysicsTarget->WorldSpaceCenter() - m_vecPhysicsTargetStartPos ).LengthSqr();
	bool bTargetMoved = ( flTargetDistSqr > Square(30*12.0f) );
	bool bEnemyCloser = ( ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr() <= flTargetDistSqr );

	// Make sure this hasn't moved too far or that the player is now closer
	if ( bTargetMoved || bEnemyCloser )
	{
		ClearCondition( COND_GONARCH_PHYSICS_TARGET );
		SetCondition( COND_GONARCH_PHYSICS_TARGET_INVALID );
		m_hPhysicsTarget = NULL;
		return;
	}
	else
	{
		SetCondition( COND_GONARCH_PHYSICS_TARGET );
		ClearCondition( COND_GONARCH_PHYSICS_TARGET_INVALID );
	}

	if ( g_debug_gonarch.GetInt() == 3 )
	{
		NDebugOverlay::Cross3D( m_hPhysicsTarget->WorldSpaceCenter(), -Vector(32,32,32), Vector(32,32,32), 255, 255, 255, true, 1.0f );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Gonarch::UpdatePhysicsTarget( bool bPreferObjectsAlongTargetVector, float flRadius, bool bSearchFromEnemy, bool bSearchFromSelf, float flTargetCone, float flNearRadius, bool bCheckTime )
{
	if ( GetEnemy() == NULL )
		return;

	// Already have a target, don't bother looking
	if ( m_hPhysicsTarget != NULL )
		return;

	// Too soon to check again
	if ( bCheckTime && m_flPhysicsCheckTime > gpGlobals->curtime )
	{
	}
	else
	{
		// Attempt to find a valid shove target
		PhysicsObjectCriteria_t criteria;

		if ( bSearchFromSelf )
		{
			criteria.pTarget = GetEnemy();
			criteria.vecCenter = GetAbsOrigin();
			criteria.flRadius = flRadius;
			criteria.flTargetCone = flTargetCone;
			criteria.bPreferObjectsAlongTargetVector = bPreferObjectsAlongTargetVector;
			criteria.flNearRadius = flNearRadius;

			m_hPhysicsTarget = FindPhysicsObjectTarget( criteria );
		}

		if ( m_hPhysicsTarget == NULL && bSearchFromEnemy )
		{
			criteria.pTarget = GetEnemy();
			criteria.vecCenter = GetEnemy()->GetAbsOrigin();
			criteria.flRadius = flRadius;
			criteria.flTargetCone = flTargetCone;
			criteria.bPreferObjectsAlongTargetVector = bPreferObjectsAlongTargetVector;
			criteria.flNearRadius = flNearRadius;

			m_hPhysicsTarget = FindPhysicsObjectTarget( criteria );
		}
		
		// Found one, so interrupt us if we care
		if ( m_hPhysicsTarget.Get() != NULL )
		{
			if ( IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY ) || IsCurSchedule( SCHED_GONARCH_CHASE_ENEMY_TOLERANCE ) )
			{
				int iChance;
				if ( m_tGSState == GONARCHSTATE_PHASE1_MAPA || m_tGSState == GONARCHSTATE_FINAL_ARENA || m_tGSState == GONARCHSTATE_CUSTOM_AI )
				{
					int iRand = RandomInt( 0, 100 );
					if ( m_tGSState == GONARCHSTATE_PHASE1_MAPA || m_tGSState == GONARCHSTATE_CUSTOM_AI )
					{
						bool bHard = GetHealth() < GetMaxHealth() * 0.6f && g_pGameRules->IsSkillLevel( SKILL_HARD );

						if ( myParams.m_flEnemyDist < 1000 )
							iChance = dev_gnwt_PhysAttack_InChase_1K_mapA.GetInt();
						else
							iChance = dev_gnwt_PhysAttack_InChase_mapA.GetInt();

						if ( bHard && !myParams.m_AttackTimers[GON_ATK_PHYSATTACK].CanAttack() )
							iChance *= 0.0f;
					}
					else
					{
						int iVal = (int)dev_gnwt_PhysAttack_InChase_fa.GetFloat();
						iChance = !myParams.m_AttackTimers[GON_ATK_PHYSATTACK].CanAttack() ? 0 : iVal;
					}
					if ( iRand < iChance )
						SetCondition( COND_GONARCH_PHYSICS_TARGET_CHASE );
				}
				else
				{
					int iRand = RandomInt( 0, 100 );
					if ( myParams.m_flEnemyDist < 1000 )
						iChance = dev_gnwt_PhysAttack_InChase_1k.GetInt();
					else
						iChance = dev_gnwt_PhysAttack_InChase.GetInt();
					if ( iRand < iChance )
						SetCondition( COND_GONARCH_PHYSICS_TARGET_CHASE );
				}
			}
			else
			{
				SetCondition( COND_GONARCH_PHYSICS_TARGET );
			}

			m_vecPhysicsTargetStartPos = m_hPhysicsTarget->WorldSpaceCenter();
		}

		// Don't search again for another second
		m_flPhysicsCheckTime = gpGlobals->curtime + 1.0f;
	}
}

#ifdef BMS_WIN32_SERVER
#undef CanAttack
#endif

bool CNPC_Gonarch::CanMoveToPoint( Vector vecUnused, float flDist, Vector &vecResult )
{
	if ( GetEnemy() == NULL )
	{
		vecResult = vec3_origin;
		return false;
	}

	Vector vecToEnemy = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
	vecToEnemy.NormalizeInPlace();

	Vector vecAxis( 0, 0, 1 );
	VMatrix matRotate = SetupMatrixAxisRot( vecAxis, 90 );
	Vector vecSide = matRotate.ApplyRotation( vecToEnemy );
	vecResult = GetAbsOrigin() + vecSide * flDist;
	return true;
}

// Spawn positions
struct spawnpos_t
{
	float flForward;
	float flRight;
};

spawnpos_t sCrabSpawnPositions[] =
{
	{ 0, 200 },
	{ 0, -200 },
	{ 128, 128 },
	{ 128, -128 },
	{ -128, 128 },
	{ -128, -128 },
	{ 200, 0 },
	{ -200, 0 },
};

void CNPC_Gonarch::SummonCrabsInternal( int nCount, int nType )
{
	// We want to spawn them around the gonarch
	Vector vecForward, vecRight;
	AngleVectors( QAngle(0,GetAbsAngles().y,0), &vecForward, &vecRight, NULL );

	static int iSpawnPoint = nType;

	for ( int i = 0; i < nCount; i++ )
	{
		// Determine spawn position for the crab
		Vector vecSpawn = GetAbsOrigin() + ( sCrabSpawnPositions[iSpawnPoint].flForward * vecForward ) + ( sCrabSpawnPositions[iSpawnPoint].flRight * vecRight );
		iSpawnPoint++;
		if ( iSpawnPoint >= ARRAYSIZE(sCrabSpawnPositions) )
			iSpawnPoint = 0;

		// Randomise it a little
		vecSpawn.x += RandomFloat( -64, 64 );
		vecSpawn.y += RandomFloat( -64, 64 );
		vecSpawn.z += 64;

		// Make sure it's clear
		trace_t	tr;
		UTIL_TraceHull( vecSpawn, vecSpawn - Vector(0,0,128), NAI_Hull::Mins( HULL_MEDIUM ), NAI_Hull::Maxs( HULL_MEDIUM ), MASK_NPCSOLID, NULL, COLLISION_GROUP_NONE, &tr );
		if ( tr.startsolid || tr.allsolid )
		{
			if ( g_debug_gonarch.GetInt() == 2 )
			{
				NDebugOverlay::Box( tr.endpos, NAI_Hull::Mins( HULL_MEDIUM ), NAI_Hull::Maxs( HULL_MEDIUM ), 255, 0, 0, true, 5.0f );
			}
			continue;
		}

		CAI_BaseNPC	*pent = (CAI_BaseNPC*)CreateEntityByName( "npc_headcrab_baby" );
		if ( !pent )
			break;

		if ( g_debug_gonarch.GetInt() == 2 )
		{
			NDebugOverlay::Box( tr.endpos, NAI_Hull::Mins( HULL_MEDIUM ), NAI_Hull::Maxs( HULL_MEDIUM ), 0, 255, 0, true, 5.0f );
			NDebugOverlay::Line( WorldSpaceCenter(), tr.endpos, 0, 255, 0, true, 5.0f );
		}

		vecSpawn = tr.endpos;
		pent->SetAbsOrigin( vecSpawn );

		// Start facing our enemy if we have one, otherwise just match the gonarch.
		Vector vecFacing = vecForward;
		if ( GetEnemy() )
		{
			vecFacing = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
			VectorNormalize( vecFacing );
		}
		QAngle vecAngles;
		VectorAngles( vecFacing, vecAngles );
		vecAngles.z = 0;
		vecAngles.x = 0;
		pent->SetAbsAngles( vecAngles );

		pent->AddSpawnFlags( SF_NPC_FALL_TO_GROUND );
		pent->AddSpawnFlags( SF_NPC_FADE_CORPSE );

		// Make the crab fire my input when he dies
		pent->KeyValue( "OnDeath", UTIL_VarArgs("%s,SummonedCrabDied,,0,-1", STRING(GetEntityName())) );

		DispatchSpawn( pent );
		pent->Activate();

		// Add it to our squad
		if ( GetSquad() != NULL )
		{
			GetSquad()->AddToSquad( pent );
		}

		// Set the crab's enemy to our enemy
		if ( GetEnemy() )
		{
			pent->SetEnemy( GetEnemy() );
			pent->SetState( NPC_STATE_COMBAT );
			pent->UpdateEnemyMemory( GetEnemy(), GetEnemy()->GetAbsOrigin() );
		}

		m_iNumLiveCrabs++;
		m_nFlood_NumLiveCrabs++;
	}

	if ( g_debug_gonarch.GetInt() == 2 )
	{
	}
}

void CNPC_Gonarch::SummonCrabs( bool bQueue )
{
	if ( IsCurSchedule( SCHED_GONARCH_SUMMON_SCRIPTED ) )
	{
		int nCount = 2;
		if ( m_nFlood_NumLiveCrabs <= dev_gn_fc_max.GetInt() )
		{
			nCount = RandomInt( dev_gn_fc_min.GetInt(), dev_gn_fc_max.GetInt() );
		}
		SummonCrabsInternal( nCount, 0 );
		return;
	}

	Vector vecForward, vecRight;
	AngleVectors( QAngle( 0, GetAbsAngles().y, 0 ), &vecForward, &vecRight, NULL );

	int nMaxCrabs = myParams.m_iMaxLiveCrabs;
	int nCrabs;
	if ( m_tGSState != GONARCHSTATE_PHASE2_CHASEMAP )
	{
		int nMin, nMax;
		switch ( myParams.m_iZone )
		{
		case 1:
			nMin = nMaxCrabs / 3;
			nMax = nMaxCrabs * 0.6666667f;
			break;
		case 2:
			nMin = nMaxCrabs * 0.5f;
			nMax = nMaxCrabs * 0.8f;
			break;
		case 0:
			nMin = nMaxCrabs / 4;
			nMax = nMaxCrabs / 2;
			break;
		default:
			nMin = nMaxCrabs / 2;
			nMax = nMaxCrabs;
			break;
		}

		int nAvailable = nMaxCrabs - m_iNumLiveCrabs;
		nMin = MIN( nAvailable, nMin );
		nMax = MIN( nAvailable, nMax );
		if ( m_tGSState == GONARCHSTATE_FINAL_ARENA_3 && nMin <= nMax / 2 )
			nMin = nMax / 2;

		nCrabs = random->RandomInt( nMin, nMax );
		myParams.m_AttackTimers[GON_ATK_SUMMON].DoAttack( 0 );
	}
	else
	{
		nCrabs = random->RandomInt( 2, MIN( nMaxCrabs - m_iNumLiveCrabs, 6 ) );
#ifdef _MSC_VER
		nCrabs = MIN( (unsigned)nCrabs, 8u );
#else
		if ( nCrabs >= 8u )
			nCrabs = 8;
#endif
	}

	myParams.m_AttackTimers[GON_ATK_SUMMON].DoAttack( RandomFloat( 0, 1 ) * myParams.m_AttackTimers[GON_ATK_SUMMON].m_flInterval );

	if ( bQueue )
	{
		m_nCrabsInSpawnQue = nCrabs;
	}
	else
	{
		SummonCrabsInternal( nCrabs, 0 );
	}
}

void CNPC_Gonarch::SummonCrabsInternalDrop( int nCount )
{
	// We want to drop them right under the gonarch
	Vector vecForward, vecRight;
	AngleVectors( QAngle(0,GetAbsAngles().y,0), &vecForward, &vecRight, NULL );

	static int iSpawnPoint = 0;

	for ( int i = 0; i < nCount; i++ )
	{
		Vector vecSpawn = GetAbsOrigin() + Vector( 0, 0, -dev_gon_bebcrab_drop_offset.GetFloat() );
		iSpawnPoint++;
		if ( iSpawnPoint >= ARRAYSIZE(sCrabSpawnPositions) )
			iSpawnPoint = 0;

		// Make sure it's clear
		trace_t	tr;
		UTIL_TraceHull( vecSpawn, vecSpawn - Vector(0,0,128), NAI_Hull::Mins( HULL_MEDIUM ), NAI_Hull::Maxs( HULL_MEDIUM ), MASK_NPCSOLID, NULL, COLLISION_GROUP_NONE, &tr );
		if ( tr.startsolid || tr.allsolid )
		{
			if ( g_debug_gonarch.GetInt() == 2 )
			{
				NDebugOverlay::Box( tr.endpos, NAI_Hull::Mins( HULL_MEDIUM ), NAI_Hull::Maxs( HULL_MEDIUM ), 255, 0, 0, true, 5.0f );
			}
			continue;
		}

		CAI_BaseNPC	*pent = (CAI_BaseNPC*)CreateEntityByName( "npc_headcrab_baby" );
		if ( !pent )
			return;

		if ( g_debug_gonarch.GetInt() == 2 )
		{
			NDebugOverlay::Box( tr.endpos, NAI_Hull::Mins( HULL_MEDIUM ), NAI_Hull::Maxs( HULL_MEDIUM ), 0, 255, 0, true, 5.0f );
			NDebugOverlay::Line( WorldSpaceCenter(), tr.endpos, 0, 255, 0, true, 5.0f );
		}

		vecSpawn = tr.endpos;
		pent->SetAbsOrigin( vecSpawn );

		// Start facing our enemy if we have one, otherwise just match the gonarch.
		Vector vecFacing = vecForward;
		if ( GetEnemy() )
		{
			vecFacing = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
			VectorNormalize( vecFacing );
		}
		QAngle vecAngles;
		VectorAngles( vecFacing, vecAngles );
		pent->SetAbsAngles( vecAngles );

		pent->AddSpawnFlags( SF_NPC_FALL_TO_GROUND );
		pent->AddSpawnFlags( SF_NPC_FADE_CORPSE );

		DispatchSpawn( pent );
		pent->Activate();

		// Add it to our squad
		if ( GetSquad() != NULL )
		{
			GetSquad()->AddToSquad( pent );
		}

		// Set the crab's enemy to our enemy
		if ( GetEnemy() )
		{
			pent->SetEnemy( GetEnemy() );
			pent->SetState( NPC_STATE_COMBAT );
			pent->UpdateEnemyMemory( GetEnemy(), GetEnemy()->GetAbsOrigin() );
		}

		m_iNumLiveCrabs++;
		m_nFlood_NumLiveCrabs++;
	}
}

void CNPC_Gonarch::CalculateMortarFractalTargets( void )
{
	m_Positions7724.RemoveAll();

	float flScale = sk_gonarch_spit_multi_bomb_target_scale.GetFloat();
	if ( IsCurSchedule( SCHED_GONARCH_SPIT_MORTAR_ACID ) || m_tGSState == GONARCHSTATE_FINAL_ARENA_3 )
		flScale = sk_gonarch_spit_multi_bomb_target_scale_acid.GetFloat();

	float flOuter = flScale * 1.4f + RandomFloat( 0, 1 ) * ( flScale * 0.5f );
	float flInner = flScale * 0.9f + RandomFloat( 0, 1 ) * ( flScale * 0.1f );
	Vector vecCenter = vec3_origin;

	int nStart1 = RandomInt( 0, 360 );
	for ( int i = 0; i < 3; i++ )
	{
		float flAngle1 = DEG2RAD( nStart1 + i * 120 );
		Vector vecRing1 = Vector( cosf( flAngle1 ), sinf( flAngle1 ), 0 ) * flOuter;

		int nStart2 = RandomInt( 0, 360 );
		for ( int j = 0; j < 3; j++ )
		{
			float flAngle2 = DEG2RAD( nStart2 + j * 120 );
			Vector vecRing2 = Vector( cosf( flAngle2 ), sinf( flAngle2 ), 0 ) * flInner;
			m_Positions7724.AddToTail( vecCenter + vecRing1 + vecRing2 );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Let the probe know I can run through small debris
//-----------------------------------------------------------------------------
bool CNPC_Gonarch::IsUnreachable(CBaseEntity *pEntity)
{
	float UNREACHABLE_DIST_TOLERANCE_SQ = (240 * 240);

	// Note that it's ok to remove elements while I'm iterating
	// as long as I iterate backwards and remove them using FastRemove
	for (int i=m_UnreachableEnts.Size()-1;i>=0;i--)
	{
		// Remove any dead elements
		if (m_UnreachableEnts[i].hUnreachableEnt == NULL)
		{
			m_UnreachableEnts.FastRemove(i);
		}
		else if (pEntity == m_UnreachableEnts[i].hUnreachableEnt)
		{
			// Test for reachability on any elements that have timed out
			if ( gpGlobals->curtime > m_UnreachableEnts[i].fExpireTime ||
				pEntity->GetAbsOrigin().DistToSqr(m_UnreachableEnts[i].vLocationWhenUnreachable) > UNREACHABLE_DIST_TOLERANCE_SQ)
			{
				m_UnreachableEnts.FastRemove(i);
				return false;
			}
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Return the point at which the guard wants to stand on to knock the physics object at the target entity
// Input  : *pObject - Object to be shoved.
//			*pTarget - Target to be shoved at.
//			*vecTrajectory - Trajectory to our target
//			*flClearDistance - Distance behind the entity we're clear to use
// Output : Position at which to attempt to strike the object
//-----------------------------------------------------------------------------
Vector CNPC_Gonarch::GetPhysicsHitPosition( CBaseEntity *pObject, CBaseEntity *pTarget, Vector *vecTrajectory, float *flClearDistance )
{
	// Get the trajectory we want to knock the object along
	Vector vecToTarget = pTarget->WorldSpaceCenter() - pObject->WorldSpaceCenter();
	VectorNormalize( vecToTarget );
	vecToTarget.z = 0;

	// Get the distance we want to be from the object when we hit it
	IPhysicsObject *pPhys = pObject->VPhysicsGetObject();
	Vector extent = physcollision->CollideGetExtent( pPhys->GetCollide(), pObject->GetAbsOrigin(), pObject->GetAbsAngles(), -vecToTarget );
	float flDist = ( extent - pObject->WorldSpaceCenter() ).Length() + CollisionProp()->BoundingRadius() + 32.0f;
	
	if ( vecTrajectory != NULL )
	{
		*vecTrajectory = vecToTarget;
	}

	if ( flClearDistance != NULL )
	{
		*flClearDistance = flDist;
	}

	// Position at which we'd like to be
	return (pObject->WorldSpaceCenter() + ( vecToTarget * -flDist ));
}

//-----------------------------------------------------------------------------
// Purpose: See if we're able to stand on the ground at this point
// Input  : &vecPos - Position to try
//			*pOut - Result position (only valid if we return true)
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
inline bool CNPC_Gonarch::CanStandAtPoint( const Vector &vecPos, Vector *pOut )
{
	Vector vecStart = vecPos + Vector( 0, 0, (4*12) );
	Vector vecEnd = vecPos - Vector( 0, 0, (4*12) );
	trace_t	tr;
	bool bTraceCleared = false;

	// Start high and try to go lower, looking for the ground between here and there
	// We do this first because it's more likely to succeed in the typical guard arenas (with open terrain)
	UTIL_TraceHull( vecStart, vecEnd, GetHullMins(), GetHullMaxs(), MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );
	if ( tr.startsolid && !tr.allsolid )
	{
		// We started in solid but didn't end up there, see if we can stand where we ended up
		UTIL_TraceHull( tr.endpos, tr.endpos, GetHullMins(), GetHullMaxs(), MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );
		
		// Must not be in solid
		bTraceCleared = ( !tr.allsolid && !tr.startsolid );
	}
	else
	{
		// Must not be in solid and must have found a floor (otherwise we're potentially hanging over a ledge)
		bTraceCleared = ( tr.allsolid == false && tr.fraction < 1.0f );
	}

	// Either we're clear or we're still unlucky
	if ( bTraceCleared == false )
	{
		if ( g_debug_gonarch.GetInt() == 3 )
		{
			NDebugOverlay::Box( vecPos, GetHullMins(), GetHullMaxs(), 255, 0, 0, 0, 15.0f );
		}
		return false;
	}

	if ( pOut )
	{
		*pOut = tr.endpos;
	}

	if ( g_debug_gonarch.GetInt() == 3 )
	{
		NDebugOverlay::Box( (*pOut), GetHullMins(), GetHullMaxs(), 0, 255, 0, 0, 15.0f );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Determines whether or not the guard can stand in a position to strike a specified object
// Input  : *pShoveObject - Object being shoved
//			*pTarget - Target we're shoving the object at
//			*pOut - The position we decide to stand at
// Output : Returns true if the guard can stand and deliver.
//-----------------------------------------------------------------------------
bool CNPC_Gonarch::CanStandAtShoveTarget( CBaseEntity *pShoveObject, CBaseEntity *pTarget, Vector *pOut )
{
	// Get the position we want to be at to swing at the object
	float flClearDistance;
	Vector vecTrajectory;
	Vector vecHitPosition = GetPhysicsHitPosition( pShoveObject, pTarget, &vecTrajectory, &flClearDistance );
	Vector vecStandPosition;

	if ( g_debug_gonarch.GetInt() == 3 )
	{
		NDebugOverlay::HorzArrow( pShoveObject->WorldSpaceCenter(), pShoveObject->WorldSpaceCenter() + vecTrajectory * 64.0f, 16.0f, 255, 255, 0, 16, true, 15.0f );
	}

	// If we failed, try around the sides
	if ( CanStandAtPoint( vecHitPosition, &vecStandPosition ) == false )
	{
		// Get the angle (in reverse) to the target
		float flRad = atan2( -vecTrajectory.y, -vecTrajectory.x );
		float flRadOffset = DEG2RAD( 45.0f );

		// Build an offset vector, rotating around the base
		Vector vecSkewTrajectory;
		SinCos( flRad + flRadOffset, &vecSkewTrajectory.y, &vecSkewTrajectory.x );
		vecSkewTrajectory.z = 0.0f;
		
		// Try to the side
		if ( CanStandAtPoint( ( pShoveObject->WorldSpaceCenter() + ( vecSkewTrajectory * flClearDistance ) ), &vecStandPosition ) == false )
		{
			// Try the other side
			SinCos( flRad - flRadOffset, &vecSkewTrajectory.y, &vecSkewTrajectory.x );
			vecSkewTrajectory.z = 0.0f;			
			if ( CanStandAtPoint( ( pShoveObject->WorldSpaceCenter() + ( vecSkewTrajectory * flClearDistance ) ), &vecStandPosition ) == false )
				return false;
		}
	}

	// Found it, report it
	if ( pOut != NULL )
	{
		*pOut = vecStandPosition;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Iterate through a number of lists depending on our criteria
//-----------------------------------------------------------------------------
CBaseEntity *CNPC_Gonarch::GetNextShoveTarget( CBaseEntity *pLastEntity, AISightIter_t &iter )
{
	// Try to find scripted items first
	if ( m_strShoveTargets != NULL_STRING )
	{
		CBaseEntity *pFound = gEntList.FindEntityByName( pLastEntity, m_strShoveTargets );
		if ( pFound )
			return pFound;
	}

	// Failing that, use our senses
	if ( iter != (AISightIter_t)(-1) )
		return GetSenses()->GetNextSeenEntity( &iter );

    return GetSenses()->GetFirstSeenEntity( &iter, SEEN_MISC );
}

CBaseEntity *CNPC_Gonarch::GetNextTauntNode( CBaseEntity *pLastEntity )
{
	if ( m_strTauntNODETargets != NULL_STRING )
		return gEntList.FindEntityByName( pLastEntity, m_strTauntNODETargets );

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Search for a physics item to swat at the player
// Output : Returns the object we're going to swat.
//-----------------------------------------------------------------------------
CBaseEntity *CNPC_Gonarch::FindPhysicsObjectTarget( const PhysicsObjectCriteria_t &criteria )
{
	// Must have a valid target entity
 	if ( criteria.pTarget == NULL )
		return NULL;

	if ( g_debug_gonarch.GetInt() == 3 )
	{
		NDebugOverlay::Circle( GetAbsOrigin(), QAngle( -90, 0, 0 ), criteria.flRadius, 255, 0, 0, 8, true, 2.0f );
	}

	// Get the vector to our target, from ourself
	Vector vecDirToTarget = criteria.pTarget->GetAbsOrigin() - GetAbsOrigin();
	VectorNormalize( vecDirToTarget );
	vecDirToTarget.z = 0;

	// Cost is determined by distance to the object, modified by how "in line" it is with our target direction of travel
	// Use the distance to the player as the base cost for throwing an object (avoids pushing things too close to the player)
	float flLeastCost = ( criteria.bPreferObjectsAlongTargetVector ) ? ( criteria.pTarget->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr() : Square( criteria.flRadius );
	float flCost;

	AISightIter_t iter = (AISightIter_t)(-1);
	CBaseEntity *pObject = NULL;
	CBaseEntity	*pNearest = NULL;
	Vector vecBestHitPosition = vec3_origin;

	// Look through the list of sensed objects for possible targets
	while( ( pObject = GetNextShoveTarget( pObject, iter ) ) != NULL )
	{
		// If we couldn't shove this object last time, don't try again
		if ( m_FailedPhysicsTargets.Find( pObject ) != m_FailedPhysicsTargets.InvalidIndex() )
			continue;

		// Ignore things less than half a foot in diameter
		if ( pObject->CollisionProp()->BoundingRadius() < 6.0f )
			continue;

		IPhysicsObject *pPhysObj = pObject->VPhysicsGetObject();
		if ( pPhysObj == NULL )
			continue;

		// Ignore motion disabled props
		if ( pPhysObj->IsMoveable() == false )
			continue;

		// Ignore things lighter than 5kg
		if ( pPhysObj->GetMass() < 5.0f )
			continue;

		// Ignore objects moving too quickly (they'll be too hard to catch otherwise)
		Vector	velocity;
		pPhysObj->GetVelocity( &velocity, NULL );
		if ( velocity.LengthSqr() > (16*16) )
			continue;

		// Get the direction from us to the physics object
		Vector vecDirToObject = pObject->WorldSpaceCenter() - GetAbsOrigin();
		VectorNormalize( vecDirToObject );
		vecDirToObject.z = 0;
		
		Vector vecObjCenter = pObject->WorldSpaceCenter();
		float flDistSqr = 0.0f;
		float flDot = 0.0f;

		// If we want to find things along the vector to the target, do so
		if ( criteria.bPreferObjectsAlongTargetVector )
		{
			// Object must be closer than our target
			if ( ( GetAbsOrigin() - vecObjCenter ).LengthSqr() > ( GetAbsOrigin() - criteria.pTarget->GetAbsOrigin() ).LengthSqr() )
				continue;

			// Calculate a "cost" to this object
			flDistSqr = ( GetAbsOrigin() - vecObjCenter ).LengthSqr();
			flDot = DotProduct( vecDirToTarget, vecDirToObject );
			
			// Ignore things outside our allowed cone
			if ( !sk_gonarch_spherical_viewcone.GetBool() && flDot < criteria.flTargetCone )
				continue;

			// The more perpendicular we are, the higher the cost
			float flCostScale = RemapValClamped( flDot, 1.0f, criteria.flTargetCone, 1.0f, 4.0f );
			flCost = flDistSqr * flCostScale;
		}
		else
		{
			// Straight distance cost
			flCost = ( criteria.vecCenter - vecObjCenter ).LengthSqr();
		}

		// This must be a less costly object to use
		if ( flCost >= flLeastCost )
		{
			if ( g_debug_gonarch.GetInt() == 3 )
			{
				NDebugOverlay::Box( vecObjCenter, -Vector(16,16,16), Vector(16,16,16), 255, 0, 0, 0, 2.0f );
			}

			continue;
		}

		// Check for a (roughly) clear trajectory path from the object to target
		trace_t	tr;
		UTIL_TraceLine( vecObjCenter, criteria.pTarget->BodyTarget( vecObjCenter ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );
		
		// See how close to our target we got (we still look good hurling things that won't necessarily hit)
		if ( ( tr.endpos - criteria.pTarget->WorldSpaceCenter() ).LengthSqr() > Square(criteria.flNearRadius) )
			continue;

		// Must be able to stand at a position to hit the object
		Vector vecHitPosition;
		if ( CanStandAtShoveTarget( pObject, criteria.pTarget, &vecHitPosition ) == false )
		{
			if ( g_debug_gonarch.GetInt() == 3 )
			{
				NDebugOverlay::HorzArrow( GetAbsOrigin(), pObject->WorldSpaceCenter(), 32.0f, 255, 0, 0, 64, true, 2.0f );
			}
			continue;
		}

		// Take this as the best object so far
		pNearest = pObject;
		flLeastCost = flCost;
		vecBestHitPosition = vecHitPosition;
		
		if ( g_debug_gonarch.GetInt() == 3 )
		{
			NDebugOverlay::HorzArrow( GetAbsOrigin(), pObject->WorldSpaceCenter(), 16.0f, 255, 255, 0, 0, true, 2.0f );
		}
	}

	// Set extra info if we've succeeded
	if ( pNearest != NULL )
	{
		m_vecPhysicsHitPosition = vecBestHitPosition;
	
		if ( g_debug_gonarch.GetInt() == 3 )
		{
			NDebugOverlay::HorzArrow( GetAbsOrigin(), pNearest->WorldSpaceCenter(), 32.0f, 0, 255, 0, 128, true, 2.0f );
		}
	}

	return pNearest;
}

//-----------------------------------------------------------------------------
// Purpose: Allows for modification of the interrupt mask for the current schedule.
//			In the most cases the base implementation should be called first.
//-----------------------------------------------------------------------------
void CNPC_Gonarch::ImpactShock( const Vector &origin, float radius, float magnitude, CBaseEntity *pIgnored )
{
	// Also do a local physics explosion to push objects away
	float	adjustedDamage, flDist;
	Vector	vecSpot;
	float	falloff = 1.0f / 2.5f;

	CBaseEntity *pEntity = NULL;

	// Find anything within our radius
	while ( ( pEntity = gEntList.FindEntityInSphere( pEntity, origin, radius ) ) != NULL )
	{
		// Don't affect the ignored target
		if ( pEntity == pIgnored )
			continue;
		if ( pEntity == this )
			continue;

		// UNDONE: Ask the object if it should get force if it's not MOVETYPE_VPHYSICS?
		if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS || ( pEntity->VPhysicsGetObject() && pEntity->IsPlayer() == false ) )
		{
			vecSpot = pEntity->BodyTarget( GetAbsOrigin() );
			
			// decrease damage for an ent that's farther from the bomb.
			flDist = ( GetAbsOrigin() - vecSpot ).Length();

			if ( radius == 0 || flDist <= radius )
			{
				adjustedDamage = flDist * falloff;
				adjustedDamage = magnitude - adjustedDamage;
		
				if ( adjustedDamage < 1 )
				{
					adjustedDamage = 1;
				}

				CTakeDamageInfo info( this, this, adjustedDamage, DMG_BLAST );
				CalculateExplosiveDamageForce( &info, (vecSpot - GetAbsOrigin()), GetAbsOrigin() );

				UTIL_GetLocalPlayer();
				UTIL_GetLocalPlayer();
				if ( pEntity == UTIL_GetLocalPlayer() )
				{
					UTIL_GetLocalPlayer();
					UTIL_GetLocalPlayer();
				}

				pEntity->VPhysicsTakeDamage( info );

				UTIL_GetLocalPlayer();
				UTIL_GetLocalPlayer();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pTarget - 
//-----------------------------------------------------------------------------
void CNPC_Gonarch::ChargeDamage( CBaseEntity *pTarget )
{
	if ( pTarget == NULL )
		return;

	CBasePlayer *pPlayer = ToBasePlayer( pTarget );

	if ( pPlayer != NULL )
	{
		//Kick the player angles
		pPlayer->ViewPunch( UTIL_QAngleFromConVar( sk_gonarch_viewpunch_charge ) );	

		Vector	dir = pPlayer->WorldSpaceCenter() - WorldSpaceCenter();
		VectorNormalize( dir );
		dir.z = 0.0f;
		
		Vector vecNewVelocity = dir * 250.0f;
		vecNewVelocity[2] += 128.0f;
		pPlayer->SetAbsVelocity( vecNewVelocity );

		color32 red = {128,0,0,128};
		UTIL_ScreenFade( pPlayer, red, 1.0f, 0.1f, FFADE_IN );
	}
	
	// Player takes less damage
	float flDamage = ( pPlayer == NULL ) ? 250 : sk_gonarch_dmg_charge.GetFloat();
	
	// If it's being held by the player, break that bond
	Pickup_ForcePlayerToDropThisObject( pTarget );

	// Calculate the physics force
	ApplyChargeDamage( this, pTarget, flDamage );

	if ( pTarget == UTIL_GetLocalPlayer() )
	{
		if ( RandomInt( 0, 100 ) < 75 )
		{
			SetCondition( COND_GONARCH_TAUNT );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &inputdata - 
//-----------------------------------------------------------------------------
void CNPC_Gonarch::StartSounds( void )
{
	//Initialize the additive sound channels
	CPASAttenuationFilter filter( this );

	if ( m_pGrowlHighSound == NULL )
	{
		m_pGrowlHighSound = ENVELOPE_CONTROLLER.SoundCreate( filter, entindex(), CHAN_VOICE, "NPC_Gonarch.GrowlHigh",	ATTN_NORM );
		
		if ( m_pGrowlHighSound )
		{
			ENVELOPE_CONTROLLER.Play( m_pGrowlHighSound,0.0f, 100 );
		}
	}

	if ( m_pGrowlIdleSound == NULL )
	{
		m_pGrowlIdleSound = ENVELOPE_CONTROLLER.SoundCreate( filter, entindex(), CHAN_STATIC, "NPC_Gonarch.GrowlIdle",	ATTN_NORM );

		if ( m_pGrowlIdleSound )
		{
			ENVELOPE_CONTROLLER.Play( m_pGrowlIdleSound,0.0f, 100 );
		}
	}

	if ( m_pBreathSound == NULL )
	{
		m_pBreathSound	= ENVELOPE_CONTROLLER.SoundCreate( filter, entindex(), CHAN_ITEM, "NPC_Gonarch.BreathSound",		ATTN_NORM );
		
		if ( m_pBreathSound )
		{
			ENVELOPE_CONTROLLER.Play( m_pBreathSound,	0.0f, 100 );
		}
	}

	if ( m_pConfusedSound == NULL )
	{
		m_pConfusedSound = ENVELOPE_CONTROLLER.SoundCreate( filter, entindex(), CHAN_WEAPON,"NPC_Gonarch.Confused",	ATTN_NORM );

		if ( m_pConfusedSound )
		{
			ENVELOPE_CONTROLLER.Play( m_pConfusedSound,	0.0f, 100 );
		}
	}

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CNPC_Gonarch::OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval )
{
  	Vector		vecFacePosition = vec3_origin;
	CBaseEntity	*pFaceTarget = NULL;
	bool		bFaceTarget = false;

	// FIXME: this will break scripted sequences that walk when they have an enemy
	if ( m_hChargeTarget )
	{
		vecFacePosition = m_hChargeTarget->GetAbsOrigin();
		pFaceTarget = m_hChargeTarget;
		bFaceTarget = true;
	}
#ifdef HL2_EPISODIC
	else if ( GetEnemy() && IsCurSchedule( SCHED_GONARCH_CANT_ATTACK ) )
	{
		// Always face our enemy when randomly patrolling around
		vecFacePosition = GetEnemy()->EyePosition();
		pFaceTarget = GetEnemy();
		bFaceTarget = true;
	}
#endif	// HL2_EPISODIC
	else if ( GetEnemy() && GetNavigator()->GetMovementActivity() == ACT_RUN )
  	{
		Vector vecEnemyLKP = GetEnemyLKP();
		
		// Only start facing when we're close enough
		if ( UTIL_DistApprox( vecEnemyLKP, GetAbsOrigin() ) < 512 )
		{
			vecFacePosition = vecEnemyLKP;
			pFaceTarget = GetEnemy();
			bFaceTarget = true;
		}
	}

	// Face
	if ( bFaceTarget )
	{
		AddFacingTarget( pFaceTarget, vecFacePosition, 1.0, 0.2 );
	}

	return BaseClass::OverrideMoveFacing( move, flInterval );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &info - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------

void CNPC_Gonarch::SelectModel()
{
	if ( !STRING( GetModelName() )[0] )
	{
		SetModelName( AllocPooledString( "models/xenians/gonarch.mdl" ) );
	}
}

void CNPC_Gonarch::InputSetShoveTarget( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, inputdata.value.String(), NULL, inputdata.pActivator, inputdata.pCaller );
	if ( pTarget == NULL )
	{
		Warning( "**Guard %s cannot find shove target %s\n", GetClassname(), inputdata.value.String() );
		m_hShoveTarget = NULL;
		return;
	}

	m_hShoveTarget = pTarget;
}

void CNPC_Gonarch::InputSetChargeTarget( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	// Pull the target out of the string
	char parseString[255];
	Q_strncpy(parseString, inputdata.value.String(), sizeof(parseString));

	char *pszParam = strtok(parseString," ");
	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, pszParam, NULL, inputdata.pActivator, inputdata.pCaller );
	if ( !pTarget )
	{
		Warning( "ERROR: Guard %s cannot find charge target '%s'\n", STRING(GetEntityName()), pszParam );
		return;
	}

	// Make sure we don't stack charge targets
	if ( m_hChargeTarget )
	{
		if ( GetEnemy() == m_hChargeTarget )
		{
			SetEnemy( NULL );
		}
	}

	SetCondition( COND_GONARCH_HAS_CHARGE_TARGET );
	m_hChargeTarget = pTarget;
	m_hChargeTargetPosition = pTarget;
}

void CNPC_Gonarch::InputClearChargeTarget( inputdata_t &inputdata )
{
	m_hChargeTarget = NULL;
}

void CNPC_Gonarch::InputSetBallSpitTarget( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	CBaseEntity *pOldEnemy = GetEnemy();
	SetEnemy( NULL );

	// Pull the target out of the string
	char parseString[255];
	Q_strncpy(parseString, inputdata.value.String(), sizeof(parseString));

	char *pszParam = strtok(parseString," ");
	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, pszParam, NULL, inputdata.pActivator, inputdata.pCaller );
	if ( !pTarget )
	{
		Warning( "ERROR: Gonarch %s cannot find BallSpit target '%s'\n", STRING(GetEntityName()), pszParam );
		return;
	}

	SetCondition( COND_GONARCH_HAS_SPIT_TARGET );
	m_hBallSpitTarget = pTarget;
	m_vecBallSpitTargetPos = pTarget->GetAbsOrigin();
	SetEnemy( pOldEnemy );
	SetSchedule( SCHED_GONARCH_BALLSPIT_AT_TARGET );
}

void CNPC_Gonarch::InputSetMortarSpitTarget( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	// Pull the target out of the string
	char parseString[255];
	Q_strncpy(parseString, inputdata.value.String(), sizeof(parseString));

	char *pszParam = strtok(parseString," ");
	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, pszParam, NULL, inputdata.pActivator, inputdata.pCaller );
	if ( !pTarget )
	{
		Warning( "ERROR: Gonarch %s cannot find MortarSpit target '%s'\n", STRING(GetEntityName()), pszParam );
		return;
	}

	m_hMortarSpitTarget = pTarget;
	m_vecMortarSpitTargetPos = pTarget->GetAbsOrigin();
	SetSchedule( SCHED_GONARCH_SPIT_AT_TARGET );
}

void CNPC_Gonarch::InputSetMortarSpitTarget_Single( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	// Pull the target out of the string
	char parseString[255];
	Q_strncpy(parseString, inputdata.value.String(), sizeof(parseString));

	char *pszParam = strtok(parseString," ");
	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, pszParam, NULL, inputdata.pActivator, inputdata.pCaller );
	if ( !pTarget )
	{
		Warning( "ERROR: Gonarch %s cannot find MortarSpit target '%s'\n", STRING(GetEntityName()), pszParam );
		return;
	}

	m_hMortarSpitTarget = pTarget;
	m_vecMortarSpitTargetPos = pTarget->GetAbsOrigin();
	m_bMortarUnknown7578 = true;
	SetSchedule( SCHED_GONARCH_SPIT_AT_TARGET );
}

void CNPC_Gonarch::InputSetChaseTarget( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	// Pull the target out of the string
	char parseString[255];
	Q_strncpy(parseString, inputdata.value.String(), sizeof(parseString));

	char *pszParam = strtok(parseString," ");
	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, pszParam, NULL, inputdata.pActivator, inputdata.pCaller );
	if ( !pTarget )
	{
		m_hChaseTarget = NULL;
		Warning( "ERROR: Gonarch %s cannot find CHASE target '%s'\n", STRING(GetEntityName()), pszParam );
		return;
	}

	m_hChaseTarget = pTarget;
	SetSchedule( SCHED_GONARCH_CHASE_TARGET );
}

void CNPC_Gonarch::InputSetGoalTarget( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	// Pull the target out of the string
	char parseString[255];
	Q_strncpy(parseString, inputdata.value.String(), sizeof(parseString));

	char *pszParam = strtok(parseString," ");
	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, pszParam, NULL, inputdata.pActivator, inputdata.pCaller );
	if ( !pTarget )
	{
		m_hChaseTarget = NULL;
		Warning( "ERROR: Gonarch %s cannot find CHASE target '%s'\n", STRING(GetEntityName()), pszParam );
		return;
	}

	m_bChseTargetClear = true;
	m_hChaseTarget = pTarget;
	SetSchedule( SCHED_GONARCH_CHASE_TARGET );
}

void CNPC_Gonarch::InputSetGoalTargetFinalArena3( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	// Pull the target out of the string
	char parseString[255];
	Q_strncpy(parseString, inputdata.value.String(), sizeof(parseString));

	char *pszParam = strtok(parseString," ");
	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, pszParam, NULL, inputdata.pActivator, inputdata.pCaller );
	if ( !pTarget )
	{
		m_hChaseTarget = NULL;
		Warning( "ERROR: Gonarch %s cannot find CHASE target '%s'\n", STRING(GetEntityName()), pszParam );
		return;
	}

	m_bChseTargetClear = true;
	m_hChaseTarget = pTarget;
	m_bGodMode = true;
	m_bStayStaionaryFinalArena3 = true;
	myParams.m_iMaxLiveCrabs = dev_gn_max_livecrabs_fa3_death_Seq.GetInt() * 0.5f;
	SetSchedule( SCHED_GONARCH_CHASE_TARGET_LOWER_ARENA );
}

void CNPC_Gonarch::InputSetGoalTargetGonACave( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	// Pull the target out of the string
	char parseString[255];
	Q_strncpy(parseString, inputdata.value.String(), sizeof(parseString));

	char *pszParam = strtok(parseString," ");
	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, pszParam, NULL, inputdata.pActivator, inputdata.pCaller );
	if ( !pTarget )
	{
		m_hChaseTargetGonACave = NULL;
		Warning( "ERROR: Gonarch %s cannot find CHASE target '%s'\n", STRING(GetEntityName()), pszParam );
		return;
	}

	m_bChseTargetClear = true;
	m_hChaseTargetGonACave = pTarget;
	m_tGSState = GONARCHSTATE_GONA_RUN_TO_CAVE;
	SetupStateData( GONARCHSTATE_GONA_RUN_TO_CAVE );
	SetSchedule( SCHED_GONARCH_CHASE_MAPA_CAVES );
}

void CNPC_Gonarch::InputRagdoll( inputdata_t &inputdata )
{
	if ( IsAlive() )
	{
		m_iHealth = 1;
		CTakeDamageInfo info( this, this, m_iHealth, DMG_CRUSH );
		TakeDamage( info );
	}
}

void CNPC_Gonarch::InputSummonedCrabDied( inputdata_t &inputdata )
{
	m_iNumLiveCrabs--;

	if ( m_tGSState != GONARCHSTATE_PHASE1_MAPA )
	{
		myParams.m_AttackTimers[GON_ATK_SUMMON].m_flNextAttackTime *= 0.5f;
	}

	m_nFlood_NumLiveCrabs--;
	if ( m_nFlood_NumLiveCrabs < 0 )
		m_nFlood_NumLiveCrabs = 0;

	if ( g_debug_gonarch.GetInt() == 2 )
	{
	}
}

void CNPC_Gonarch::InputChangeInternalState( inputdata_t &inputdata )
{
	m_tGSState = inputdata.value.Int();

	if ( m_tGSState == GONARCHSTATE_MAPB_CLIFF )
	{
		if ( !GetEnemy() )
		{
			SetEnemy( UTIL_GetLocalPlayer() );
		}
	}

	SetupStateData( (GONARCHSTATE_t)m_tGSState );
}

void CNPC_Gonarch::InputChangeGodMode( inputdata_t &inputdata )
{
	m_bGodMode = ( inputdata.value.Int() > 0 );
}

void CNPC_Gonarch::InputChangeNPCState( inputdata_t &inputdata )
{
	m_NPCState = (NPC_STATE)inputdata.value.Int();
}

void CNPC_Gonarch::InputSetPhase2( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	m_iHealth = sk_gonarch_health2.GetFloat();
	m_tGSState = GONARCHSTATE_PHASE2_CHASEMAP;
	SetupStateData( GONARCHSTATE_PHASE2_CHASEMAP );
	m_bUnknown7677 = false;
	InputSetChargeTarget( inputdata );
}

void CNPC_Gonarch::InputSetPhase3( inputdata_t &inputdata )
{
	if ( !IsAlive() )
		return;

	m_iHealth = sk_gonarch_health3.GetFloat();
	m_tGSState = GONARCHSTATE_FINAL_ARENA;
	SetupStateData( GONARCHSTATE_FINAL_ARENA );
	m_bUnknown7677 = false;
	InputSetChargeTarget( inputdata );
}

void CNPC_Gonarch::InputSetAcidMortarVolume( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputDoAcidMortarAttack( inputdata_t &inputdata )
{
	SetSchedule( SCHED_GONARCH_SPIT_MORTAR_ACID );
}

void CNPC_Gonarch::InputTurnOnHealingPool( inputdata_t &inputdata )
{
	m_bPlayerInHealingPool = true;
	m_fPlayerInHealingPool_Time = gpGlobals->curtime + dev_gonarch_healing_island_run_away_time.GetFloat();
	m_nPlayerInHealingPool_DmgCounter = 0;

	myParams.m_AttackTimers[GON_ATK_SPIT].m_flInterval = dev_gn_cd_Spit_minCD.GetFloat();
	myParams.m_AttackTimers[GON_ATK_SPIT].m_flWindow = 0;
	myParams.m_AttackTimers[GON_ATK_SPIT].m_nMaxInWindow = 0;
	myParams.m_AttackTimers[GON_ATK_BALLSPIT].m_flInterval = dev_gn_cd_BallSpit_minCD.GetFloat();
	myParams.m_AttackTimers[GON_ATK_BALLSPIT].m_flWindow = 0;
	myParams.m_AttackTimers[GON_ATK_BALLSPIT].m_nMaxInWindow = 0;
}

void CNPC_Gonarch::InputTurnOFFHealingPool( inputdata_t &inputdata )
{
	m_bPlayerInHealingPool = false;
	m_fPlayerInHealingPool_Time = 0;
	m_nPlayerInHealingPool_DmgCounter = 0;
	SetupStateData( (GONARCHSTATE_t)m_tGSState );
}

void CNPC_Gonarch::InputStartPlayerDeathTaunt( inputdata_t &inputdata )
{
	m_iDeathTaunt = 1;
	SetSchedule( SCHED_GONARCH_TAUNT_ON_DEATH );
	AwardPitfallAchievement();
}

void CNPC_Gonarch::InputPlayerFallingDown( inputdata_t &inputdata )
{
	m_iDeathTaunt = 1;
	SetSchedule( SCHED_GONARCH_TAUNT_ON_DEATH );
	AwardPitfallAchievement();
}

void CNPC_Gonarch::InputPlayChargeCrash( inputdata_t &inputdata )
{
	SetSchedule( SCHED_GONARCH_CHARGE_CRASH );
}

void CNPC_Gonarch::InputSetHealth( inputdata_t &inputdata )
{
	if ( inputdata.value.Int() > 0 )
	{
		m_iHealth = inputdata.value.Int();
		m_iMaxHealth = inputdata.value.Int();
	}
}

void CNPC_Gonarch::InputSummonFlooding( inputdata_t &inputdata )
{
	SetSchedule( SCHED_GONARCH_SUMMON_SCRIPTED );
}

void CNPC_Gonarch::InputSummonFloodingMax( inputdata_t &inputdata )
{
	dev_gn_fc_max.SetValue( inputdata.value.Int() );
}

void CNPC_Gonarch::InputSummonFloodingMin( inputdata_t &inputdata )
{
	dev_gn_fc_min.SetValue( inputdata.value.Int() );
}

void CNPC_Gonarch::InputSummonFloodingMinInterval( inputdata_t &inputdata )
{
	dev_gn_fc_time_befor_next_attack.SetValue( inputdata.value.Float() );
}

void CNPC_Gonarch::InputSummonFloodingResetLiveCrabCount( inputdata_t &inputdata )
{
	m_nFlood_NumLiveCrabs = 0;
}

void CNPC_Gonarch::InputSummonDrop( inputdata_t &inputdata )
{
	SetSchedule( SCHED_GONARCH_SUMMON_DROP );
}

void CNPC_Gonarch::InputSetDamageThreshold( inputdata_t &inputdata )
{
	m_fDamageThreshold = inputdata.value.Float();
	m_bNeedDamageThresholdEvent = true;
}

void CNPC_Gonarch::InputSetDamageThresholdPercent( inputdata_t &inputdata )
{
	m_fDamageThreshold = m_iHealth * inputdata.value.Float();
	m_bNeedDamageThresholdEvent = true;
}

void CNPC_Gonarch::InputSetModel( inputdata_t &inputdata )
{
	const char *pszModel = inputdata.value.String();
	if ( pszModel && pszModel[0] )
	{
		PrecacheModel( pszModel );
		SetModel( pszModel );
	}
}

void CNPC_Gonarch::InputSetGonarchModel( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputEnableTouchKill( inputdata_t &inputdata )
{
	m_bTouchKillActive = true;
}

void CNPC_Gonarch::InputDisableTouchKill( inputdata_t &inputdata )
{
	m_bTouchKillActive = false;
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Gonarch )	// base CAI_BaseNPC
	DEFINE_FIELD( m_nFlinchActivity, FIELD_INTEGER ),	// +0x7580
	DEFINE_FIELD( m_bStayStaionaryFinalArena3, FIELD_BOOLEAN ),	// +0x7679
	DEFINE_FIELD( m_bPlayerInHealingPool, FIELD_BOOLEAN ),	// +0x7588
	DEFINE_FIELD( m_fPlayerInHealingPool_Time, FIELD_FLOAT ),	// +0x758c
	DEFINE_FIELD( m_nPlayerInHealingPool_DmgCounter, FIELD_FLOAT ),	// +0x7590
	DEFINE_FIELD( m_fHidingTime, FIELD_FLOAT ),	// +0x7594
	DEFINE_FIELD( m_iNumLiveCrabs, FIELD_INTEGER ),	// +0x7598
	DEFINE_FIELD( m_nFlood_NumLiveCrabs, FIELD_INTEGER ),	// +0x759c
	DEFINE_FIELD( myParams.m_bHeavyDmgInterruptDisable, FIELD_BOOLEAN ),	// +0xe65
	DEFINE_FIELD( myParams.m_fHeavyDmgInterruptTime, FIELD_FLOAT ),	// +0xe68
	DEFINE_FIELD( myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable, FIELD_BOOLEAN ),	// +0xe6c
	DEFINE_KEYFIELD( m_bTouchKillActive, FIELD_BOOLEAN, "bTouchKillActive" ),	// +0x75a1
	DEFINE_KEYFIELD( m_tGSState, FIELD_INTEGER, "m_tGSState" ),	// +0x79b8
	DEFINE_FIELD( m_nFlinchActivity, FIELD_FLOAT ),	// +0x7580
	DEFINE_FIELD( m_bStopped, FIELD_BOOLEAN ),	// +0x75a0
	DEFINE_FIELD( m_flSearchNoiseTime, FIELD_TIME ),	// +0x7658
	DEFINE_FIELD( m_flAngerNoiseTime, FIELD_TIME ),	// +0x765c
	DEFINE_FIELD( m_flBreathTime, FIELD_TIME ),	// +0x7660
	DEFINE_FIELD( m_hShoveTarget, FIELD_EHANDLE ),	// +0x76ac
	DEFINE_FIELD( m_hChargeTarget, FIELD_EHANDLE ),	// +0x76b0
	DEFINE_FIELD( m_hChargeTargetPosition, FIELD_EHANDLE ),	// +0x76b4
	DEFINE_FIELD( m_hOldTarget, FIELD_EHANDLE ),	// +0x76b8
	DEFINE_FIELD( m_bEnableSpecialInterrupt, FIELD_BOOLEAN ),	// +0x767a
	DEFINE_FIELD( m_fSpecialInterruptTime, FIELD_FLOAT ),	// +0x767c
	DEFINE_FIELD( m_vecAcidMortarLocation, FIELD_VECTOR ),	// +0x7684
	DEFINE_FIELD( m_fAcidMortarRad, FIELD_FLOAT ),	// +0x7690
	DEFINE_FIELD( m_hPhysicsTarget, FIELD_EHANDLE ),	// +0x76bc
	DEFINE_FIELD( m_vecPhysicsTargetStartPos, FIELD_POSITION_VECTOR ),	// +0x7694
	DEFINE_FIELD( m_vecPhysicsHitPosition, FIELD_POSITION_VECTOR ),	// +0x76a0
	DEFINE_FIELD( m_flPhysicsCheckTime, FIELD_TIME ),	// +0x7664
	DEFINE_FIELD( m_flNextHeavyFlinchTime, FIELD_TIME ),	// +0x7668
	DEFINE_FIELD( m_iChargeMisses, FIELD_INTEGER ),	// +0x7670
	DEFINE_FIELD( m_bDecidedNotToStop, FIELD_BOOLEAN ),	// +0x7674
	DEFINE_FIELD( m_bFirstPlayerSpotted, FIELD_BOOLEAN ),	// +0x7675
	DEFINE_AUTO_ARRAY( m_vSpitVelocity, FIELD_VECTOR ),	// +0x75c8
	DEFINE_FIELD( m_hMortarSpitTarget, FIELD_EHANDLE ),	// +0x76c8
	DEFINE_FIELD( m_vecMortarSpitTargetPos, FIELD_VECTOR ),	// +0x76cc
	DEFINE_FIELD( m_hBallSpitTarget, FIELD_EHANDLE ),	// +0x76d8
	DEFINE_FIELD( m_vecBallSpitTargetPos, FIELD_VECTOR ),	// +0x76dc
	DEFINE_FIELD( m_hChaseTarget, FIELD_EHANDLE ),	// +0x76ec
	DEFINE_FIELD( m_bChseTargetClear, FIELD_BOOLEAN ),	// +0x76e8
	DEFINE_FIELD( m_hChaseTargetGonACave, FIELD_EHANDLE ),	// +0x76f4
	DEFINE_FIELD( m_fTimeSinceChaseStarted, FIELD_FLOAT ),	// +0x76f0
	DEFINE_FIELD( m_bNeedDamageThresholdEvent, FIELD_BOOLEAN ),	// +0x79c1
	DEFINE_FIELD( m_fDamageThreshold, FIELD_FLOAT ),	// +0x79c4
	DEFINE_FIELD( m_nCrabsInSpawnQue, FIELD_FLOAT ),	// +0x76f8
	DEFINE_FIELD( m_fShoveAttackPitFallTimeLimit, FIELD_FLOAT ),	// +0x76c4
	DEFINE_FIELD( m_iBleedingLevel, FIELD_CHARACTER ),	// +0x79e0
	DEFINE_KEYFIELD( m_strShoveTargets, FIELD_STRING, "shovetargets" ),	// +0x79a0
	DEFINE_KEYFIELD( m_strTauntNODETargets, FIELD_STRING, "taunttargets" ),	// +0x79a4
	DEFINE_KEYFIELD( m_strCoverTargetsHI, FIELD_STRING, "covertargetsHI" ),	// +0x79a8
	DEFINE_KEYFIELD( m_strAttackTargetsHI, FIELD_STRING, "attacktargetsHI" ),	// +0x79ac
	DEFINE_AUTO_ARRAY( m_hCaveGlow, FIELD_CLASSPTR ),	// +0x79b0
	DEFINE_OUTPUT( m_OnSummon, "OnSummon" ),	// +0x7928
	DEFINE_OUTPUT( m_OnGonarchDeathPhase1, "OnGonarchDeathPhase1" ),	// +0x7940
	DEFINE_OUTPUT( m_OnGonarchDeathPhase2, "OnGonarchDeathPhase2" ),	// +0x7958
	DEFINE_OUTPUT( m_OnGonarchDeathPhase3, "OnGonarchDeathPhase3" ),	// +0x7970
	DEFINE_SOUNDPATCH( m_pGrowlHighSound ),	// +0x7988
	DEFINE_SOUNDPATCH( m_pGrowlLowSound ),	// +0x798c
	DEFINE_SOUNDPATCH( m_pGrowlIdleSound ),	// +0x7990
	DEFINE_SOUNDPATCH( m_pBreathSound ),	// +0x7994
	DEFINE_SOUNDPATCH( m_pConfusedSound ),	// +0x7998
	DEFINE_INPUTFUNC( FIELD_STRING, "SetShoveTarget", InputSetShoveTarget ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetChargeTarget", InputSetChargeTarget ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ClearChargeTarget", InputClearChargeTarget ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetBallSpitTarget", InputSetBallSpitTarget ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetMortarSpitTarget", InputSetMortarSpitTarget ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetMortarSpitTarget_Single", InputSetMortarSpitTarget_Single ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetChaseTarget", InputSetChaseTarget ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetGoalTarget", InputSetGoalTarget ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetGoalTargetFinalArena3", InputSetGoalTargetFinalArena3 ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetGoalTargetGonACave", InputSetGoalTargetGonACave ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Ragdoll", InputRagdoll ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SummonedCrabDied", InputSummonedCrabDied ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "ChangeInternalState", InputChangeInternalState ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "ChangeGodMode", InputChangeGodMode ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "ChangeNPCState", InputChangeNPCState ),
	DEFINE_INPUTFUNC( FIELD_STRING, "InputSetPhase2", InputSetPhase2 ),
	DEFINE_INPUTFUNC( FIELD_STRING, "InputSetPhase3", InputSetPhase3 ),
	DEFINE_INPUTFUNC( FIELD_STRING, "InputSetAcidMortarVolume", InputSetAcidMortarVolume ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputDoAcidMortarAttack", InputDoAcidMortarAttack ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputTurnOnHealingPool", InputTurnOnHealingPool ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputTurnOFFHealingPool", InputTurnOFFHealingPool ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StartPlayerDeathTaunt", InputStartPlayerDeathTaunt ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputPlayerFallingDown", InputPlayerFallingDown ),
	DEFINE_INPUTFUNC( FIELD_VOID, "PlayChargeCrash", InputPlayChargeCrash ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetHealth", InputSetHealth ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DoFloodBebCrabAttack", InputSummonFlooding ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetFloodingMax", InputSummonFloodingMax ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetFloodingMin", InputSummonFloodingMin ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetFloodingTimeBeforeNextAttack", InputSummonFloodingMinInterval ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetFloodingResetCrabCount", InputSummonFloodingResetLiveCrabCount ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputSummonDrop", InputSummonDrop ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "InputSetDamageThreshold", InputSetDamageThreshold ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "InputSetDamageThresholdPercent", InputSetDamageThresholdPercent ),
	DEFINE_INPUTFUNC( FIELD_STRING, "InputSetModel", InputSetModel ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputEnableTouchKill", InputEnableTouchKill ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputDisableTouchKill", InputDisableTouchKill ),
	DEFINE_OUTPUT( m_OnDamageThreshold, "OnDamageThreshold" ),	// +0x79c8
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_Gonarch, CNPC_Gonarch );	// sizeof 31216

IMPLEMENT_SERVERCLASS_ST( CNPC_Gonarch, DT_NPC_Gonarch )
	SendPropInt( SENDINFO( m_iBleedingLevel ), 2, SPROP_UNSIGNED ),	// +0x79e0
END_SEND_TABLE()

AI_BEGIN_CUSTOM_NPC( npc_cnpc_gonarch, CNPC_Gonarch )

	DECLARE_INTERACTION( g_interactionGonarchFoundPhysicsObject )
	DECLARE_INTERACTION( g_interactionGonarchShovedPhysicsObject )

	DECLARE_SQUADSLOT( SQUAD_SLOT_GONARCH_CHARGE )

	DECLARE_TASK( TAsk_GONARCH_CHARGE )
	DECLARE_TASK( TAsk_GONARCH_CHARGE_QUICK )
	DECLARE_TASK( TAsk_GONARCH_GET_PATH_TO_PHYSOBJECT )
	DECLARE_TASK( TAsk_GONARCH_SHOVE_PHYSOBJECT )
	DECLARE_TASK( TAsk_GONARCH_SUMMON )
	DECLARE_TASK( TAsk_GONARCH_SET_FLINCH_ACTIVITY )
	DECLARE_TASK( TAsk_GONARCH_SET_FLINCH_ACTIVITY_QUICK )
	DECLARE_TASK( TAsk_GONARCH_GET_PATH_TO_CHARGE_POSITION )
	DECLARE_TASK( TAsk_GONARCH_GET_PATH_TO_NEAREST_NODE )
	DECLARE_TASK( TAsk_GONARCH_GET_CHASE_PATH_ENEMY_TOLERANCE )
	DECLARE_TASK( TAsk_GONARCH_OPPORTUNITY_THROW )
	DECLARE_TASK( TAsk_GONARCH_FIND_PHYSOBJECT )
	DECLARE_TASK( TAsk_GONARCH_ENTER_GOD_MODE )
	DECLARE_TASK( TAsk_GONARCH_LEAVE_GOD_MODE )
	DECLARE_TASK( TAsk_GONARCH_SHOCK_WAVE )
	DECLARE_TASK( TAsk_GONARCH_SIDESTEP_BALLSPIT )
	DECLARE_TASK( TAsk_GONARCH_GESTURE_ADD )
	DECLARE_TASK( TAsk_GONARCH_GESTURE_ADD_WAIT )
	DECLARE_TASK( TAsk_GONARCH_GET_PATH_TO_TAUNTNODE )
	DECLARE_TASK( TAsk_GONARCH_GET_PATH_TO_TEABAG_POS )
	DECLARE_TASK( TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_ENABLE )
	DECLARE_TASK( TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE )
	DECLARE_TASK( TAsk_GONARCH_GET_PATH_TO_Chase_TARGET )
	DECLARE_TASK( TAsk_GONARCH_CLEAR_Chase_TARGET )
	DECLARE_TASK( TAsk_GONARCH_CALCULATE_MORTAR_FRACTAL_TARGETS )
	DECLARE_TASK( TAsk_GONARCH_FIND_COVER_HINT_NODE )
	DECLARE_TASK( TAsk_GONARCH_START_TIMED_COVER )
	DECLARE_TASK( TAsk_GONARCH_WAIT_TIMED_COVER )
	DECLARE_TASK( TAsk_GONARCH_GET_PATH_TO_ATTACK_NODES )
	DECLARE_TASK( TAsk_GONARCH_RESET_DEATH_TAUNTS )
	DECLARE_TASK( TAsk_GONARCH_GET_PATH_TO_MAPA_CAVES )

	DECLARE_ACTIVITY( ACT_GONARCH_SEARCH )
	DECLARE_ACTIVITY( ACT_GONARCH_PEEK_FLINCH )
	DECLARE_ACTIVITY( ACT_GONARCH_PEEK_ENTER )
	DECLARE_ACTIVITY( ACT_GONARCH_PEEK_EXIT )
	DECLARE_ACTIVITY( ACT_GONARCH_PEEK1 )
	DECLARE_ACTIVITY( ACT_GONARCH_PEEK_SIGHTED )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_START )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_START_QUICK )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_CANCEL )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_CANCEL_QUICK )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_RUN )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_CRASH )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_CRASH_QUICK )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_STOP )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_HIT )
	DECLARE_ACTIVITY( ACT_GONARCH_CHARGE_ANTICIPATION )
	DECLARE_ACTIVITY( ACT_GONARCH_SHOVE_PHYSOBJECT )
	DECLARE_ACTIVITY( ACT_GONARCH_FLINCH_LIGHT )
	DECLARE_ACTIVITY( ACT_GONARCH_ROAR )
	DECLARE_ACTIVITY( ACT_GONARCH_ROAR_QUICK )
	DECLARE_ACTIVITY( ACT_GONARCH_RUN_HURT )
	DECLARE_ACTIVITY( ACT_GONARCH_PHYSHIT_FR )
	DECLARE_ACTIVITY( ACT_GONARCH_PHYSHIT_FL )
	DECLARE_ACTIVITY( ACT_GONARCH_PHYSHIT_RR )
	DECLARE_ACTIVITY( ACT_GONARCH_PHYSHIT_RL )
	DECLARE_ACTIVITY( ACT_GONARCH_PHYSHIT_FR_QUICK )
	DECLARE_ACTIVITY( ACT_GONARCH_PHYSHIT_FL_QUICK )
	DECLARE_ACTIVITY( ACT_GONARCH_PHYSHIT_RR_QUICK )
	DECLARE_ACTIVITY( ACT_GONARCH_PHYSHIT_RL_QUICK )
	DECLARE_ACTIVITY( ACT_GONARCH_SPIT_MORTAR )
	DECLARE_ACTIVITY( ACT_GONARCH_SPIT_BALLSACK )
	DECLARE_ACTIVITY( ACT_GONARCH_SPIT_BALLSACK_WAVE )
	DECLARE_ACTIVITY( ACT_GONARCH_SPIT_MORTAR_RAPID )
	DECLARE_ACTIVITY( ACT_GONARCH_RANGE_ENTER )
	DECLARE_ACTIVITY( ACT_GONARCH_RANGE_SPIT )
	DECLARE_ACTIVITY( ACT_GONARCH_RANGE_EXIT )
	DECLARE_ACTIVITY( ACT_GONARCH_SPIT_BALLSACK_GESTURE )
	DECLARE_ACTIVITY( ACT_GONARCH_SPIT_BALLSACK_WAVE_GESTURE )
	DECLARE_ACTIVITY( ACT_GONARCH_BEBCRAB_SPAWN )
	DECLARE_ACTIVITY( ACT_GONARCH_BEBCRAB_SPAWN_DROP )
	DECLARE_ACTIVITY( ACT_GONARCH_TAUNT )
	DECLARE_ACTIVITY( ACT_GONARCH_TAUNT_QUICK )
	DECLARE_ACTIVITY( ACT_GONARCH_DANCE )
	DECLARE_ACTIVITY( ACT_GONARCH_TAUNT_ON_DEATH )
	DECLARE_ACTIVITY( ACT_GONARCH_TEABAG_ON_DEATH )
	DECLARE_ACTIVITY( ACT_GONARCH_RANGE_ENTER )
	DECLARE_ACTIVITY( ACT_GONARCH_RANGE_IDLE )
	DECLARE_ACTIVITY( ACT_GONARCH_RANGE_SPIT )
	DECLARE_ACTIVITY( ACT_GONARCH_RANGE_EXIT )
	DECLARE_ACTIVITY( ACT_GONARCH_SHOCKWAVE )
	DECLARE_ACTIVITY( ACT_IDLE_NOLOOP )

	DECLARE_ANIMEVENT( AE_GONARCH_CHARGE_HIT )
	DECLARE_ANIMEVENT( AE_GONARCH_SHOVE_PHYSOBJECT )
	DECLARE_ANIMEVENT( AE_GONARCH_SHOVE )
	DECLARE_ANIMEVENT( AE_GONARCH_FOOTSTEP_LIGHT )
	DECLARE_ANIMEVENT( AE_GONARCH_FOOTSTEP_HEAVY )
	DECLARE_ANIMEVENT( AE_GONARCH_CHARGE_EARLYOUT )
	DECLARE_ANIMEVENT( AE_GONARCH_VOICE_GROWL )
	DECLARE_ANIMEVENT( AE_GONARCH_VOICE_BARK )
	DECLARE_ANIMEVENT( AE_GONARCH_VOICE_PAIN )
	DECLARE_ANIMEVENT( AE_GONARCH_VOICE_SQUEEZE )
	DECLARE_ANIMEVENT( AE_GONARCH_VOICE_SCRATCH )
	DECLARE_ANIMEVENT( AE_GONARCH_VOICE_GRUNT )
	DECLARE_ANIMEVENT( AE_GONARCH_VOICE_ROAR )
	DECLARE_ANIMEVENT( AE_GONARCH_SPIT_MORTAR )
	DECLARE_ANIMEVENT( AE_GONARCH_SPIT_MORTAR_2 )
	DECLARE_ANIMEVENT( AE_GONARCH_SPIT_MORTAR_3 )
	DECLARE_ANIMEVENT( AE_GONARCH_SPIT_BALLSACK )
	DECLARE_ANIMEVENT( AE_GONARCH_SPIT_BALLSACK_WAVE )
	DECLARE_ANIMEVENT( AE_GONARCH_BEBCRAB_SPAWN )
	DECLARE_ANIMEVENT( AE_GONARCH_BEBCRAB_SPAWN_0 )
	DECLARE_ANIMEVENT( AE_GONARCH_BEBCRAB_SPAWN_2 )
	DECLARE_ANIMEVENT( AE_GONARCH_BEBCRAB_SPAWN_DROP )
	DECLARE_ANIMEVENT( AE_GONARCH_SHOCKWAVE )
	DECLARE_ANIMEVENT( AE_GONARCH_SPIT_MORTAR_PRE )
	DECLARE_ANIMEVENT( AE_GONARCH_SCREENSHAKE )
	DECLARE_ANIMEVENT( AE_GONARCH_SCREENSHAKE_DYNAMIC )

	DECLARE_CONDITION( COND_GONARCH_PHYSICS_TARGET_CHASE )
	DECLARE_CONDITION( COND_GONARCH_PHYSICS_TARGET )
	DECLARE_CONDITION( COND_GONARCH_PHYSICS_TARGET_INVALID )
	DECLARE_CONDITION( COND_GONARCH_HAS_CHARGE_TARGET )
	DECLARE_CONDITION( COND_GONARCH_CAN_SUMMON )
	DECLARE_CONDITION( COND_GONARCH_CAN_CHARGE )
	DECLARE_CONDITION( COND_GONARCH_SPIT )
	DECLARE_CONDITION( COND_GONARCH_SPIT_TOO_CLOSE )
	DECLARE_CONDITION( COND_GONARCH_SPIT_INVALID_DIRECTION )
	DECLARE_CONDITION( COND_GONARCH_BALLSPIT_TOO_CLOSE )
	DECLARE_CONDITION( COND_GONARCH_BALLSPIT_INVALID_DIRECTION )
	DECLARE_CONDITION( COND_GONARCH_BALLSPIT_WAVE_TOO_CLOSE )
	DECLARE_CONDITION( COND_GONARCH_BALLSPIT_WAVE_INVALID_DIRECTION )
	DECLARE_CONDITION( COND_GONARCH_ZONE_CHANGED )
	DECLARE_CONDITION( COND_GONARCH_TAUNT )
	DECLARE_CONDITION( COND_GONARCH_SHOCK_WAVE )
	DECLARE_CONDITION( COND_GONARCH_PLAYER_DEATH_CLIFF )
	DECLARE_CONDITION( COND_GONARCH_INTERRUPT_SPECIAL )
	DECLARE_CONDITION( COND_GONARCH_FLINCH )
	DECLARE_CONDITION( COND_GONARCH_CONTINUE_CHARGE_QUICK )
	DECLARE_CONDITION( COND_GONARCH_CHASE_AFTER_QUICK_ROAR )
	DECLARE_CONDITION( COND_GONARCH_ROAR_QUICK )
	DECLARE_CONDITION( COND_GONARCH_ROAR_LONG )
	DECLARE_CONDITION( COND_GONARCH_HAS_SPIT_TARGET )
	DECLARE_CONDITION( COND_GONARCH_CAN_ATTACK )
	DECLARE_CONDITION( COND_GONARCH_SHOULD_ATTACK_MAPA_CAVES )

	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SUMMON,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_FACE_ENEMY							0"
		"		TASK_PLAY_SEQUENCE						ACTIVITY:ACT_GONARCH_BEBCRAB_SPAWN"
		"	Interrupts"
		"		COND_LOST_ENEMY"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SUMMON_SCRIPTED,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_FACE_ENEMY							0"
		"		TASK_PLAY_SEQUENCE						ACTIVITY:ACT_GONARCH_BEBCRAB_SPAWN"
		"	Interrupts"
		"		COND_LOST_ENEMY"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SUMMON_DROP,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_FACE_ENEMY							0"
		"		TASK_PLAY_SEQUENCE						ACTIVITY:ACT_GONARCH_BEBCRAB_SPAWN_DROP"
		"	Interrupts"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHARGE,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						2.9"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TAsk_GONARCH_CHARGE			0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHARGE_QUICK,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						2.5"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TAsk_GONARCH_CHARGE_QUICK			0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHARGE_TARGET,

		"	Tasks"
		"		TAsk_GONARCH_ENTER_GOD_MODE			0"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TAsk_GONARCH_CHARGE_QUICK			0"
		"		TAsk_GONARCH_LEAVE_GOD_MODE			0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_FIND_CHARGE_POSITION,

		"	Tasks"
		"		TAsk_GONARCH_ENTER_GOD_MODE	0"
		"		TAsk_GONARCH_GET_PATH_TO_CHARGE_POSITION		0"
		"		TASK_RUN_PATH									0"
		"		TASK_WAIT_FOR_MOVEMENT							0"
		"		TAsk_GONARCH_LEAVE_GOD_MODE	0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHARGE_CRASH,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						-1"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_CHARGE_CRASH"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_ENABLE						0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHARGE_CRASH_QUICK,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						-1"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_CHARGE_CRASH_QUICK"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_ENABLE						0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHARGE_CANCEL,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_CHARGE_CANCEL"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHARGE_CANCEL_QUICK,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_CHARGE_CANCEL_QUICK"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_PHYSICS_ATTACK,

		"	Tasks"
		"		TAsk_GONARCH_GET_PATH_TO_PHYSOBJECT			0"
		"		TASK_RUN_PATH								0"
		"		TASK_WAIT_FOR_MOVEMENT						0"
		"		TASK_FACE_ENEMY								0"
		"		TAsk_GONARCH_SHOVE_PHYSOBJECT				0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
		"		COND_LOST_ENEMY"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_PHYSICS_TARGET_INVALID"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_TAUNT_ON_DEATH,

		"	Tasks"
		"		TAsk_GONARCH_GET_PATH_TO_TAUNTNODE			0"
		"		TASK_RUN_PATH								0"
		"		TASK_WAIT_FOR_MOVEMENT						0"
		"		TASK_FACE_ENEMY								0"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_GONARCH_TAUNT_ON_DEATH"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_GONARCH_TAUNT_ON_DEATH"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_GONARCH_TAUNT_ON_DEATH"
		"		TAsk_GONARCH_RESET_DEATH_TAUNTS				0"
		"		TASK_SET_SCHEDULE							SCHEDULE:SCHED_GONARCH_TAUNT_DANCE"
		"	Interrupts"
		"		COND_TASK_FAILED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_TAUNT_ON_DEATH_LOOP,

		"	Tasks"
		"		TAsk_GONARCH_GET_PATH_TO_TAUNTNODE			0"
		"		TASK_RUN_PATH								0"
		"		TASK_WAIT_FOR_MOVEMENT						0"
		"		TASK_FACE_ENEMY								0"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_GONARCH_TAUNT_ON_DEATH"
		"		TAsk_GONARCH_RESET_DEATH_TAUNTS				0"
		"	Interrupts"
		"		COND_TASK_FAILED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_TEABAG_ON_DEATH,

		"	Tasks"
		"		TASK_STOP_MOVING							0"
		"		TAsk_GONARCH_GET_PATH_TO_TEABAG_POS			50"
		"		TASK_RUN_PATH								0"
		"		TASK_WAIT_FOR_MOVEMENT						0"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_GONARCH_TEABAG_ON_DEATH"
		"		TAsk_GONARCH_RESET_DEATH_TAUNTS				0"
		"	Interrupts"
		"		COND_TASK_FAILED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_TEABAG_ON_DEATH_LOOP,

		"	Tasks"
		"		TASK_STOP_MOVING							0"
		"		TAsk_GONARCH_GET_PATH_TO_TEABAG_POS			50"
		"		TASK_RUN_PATH								0"
		"		TASK_WAIT_FOR_MOVEMENT						0"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_GONARCH_TEABAG_ON_DEATH"
		"		TAsk_GONARCH_RESET_DEATH_TAUNTS				0"
		"	Interrupts"
		"		COND_TASK_FAILED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_FORCE_PHYSICS_ATTACK,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE						SCHEDULE:SCHED_GONARCH_CANT_ATTACK"
		"		TAsk_GONARCH_FIND_PHYSOBJECT				0"
		"		TASK_SET_SCHEDULE							SCHEDULE:SCHED_GONARCH_PHYSICS_ATTACK"
		"	Interrupts"
		"		COND_GONARCH_PHYSICS_TARGET"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CANT_ATTACK,

		"	Tasks"
		"		TASK_SET_ROUTE_SEARCH_TIME		2"
		"		TASK_GET_PATH_TO_RANDOM_NODE	1024"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_WAIT_PVS					0"
		"	Interrupts"
		"		COND_GIVE_WAY"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_PHYSICS_TARGET"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
		"		COND_HEAVY_DAMAGE"
		"		COND_LIGHT_DAMAGE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_RESET_ACTIVITY						0"
		"		TAsk_GONARCH_SET_FLINCH_ACTIVITY		0"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_RESET_ACTIVITY						0"
		"		TAsk_GONARCH_SET_FLINCH_ACTIVITY_QUICK	0"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_FLINCH,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_RESET_ACTIVITY						0"
		"		TAsk_GONARCH_SET_FLINCH_ACTIVITY		0"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_FLINCH_QUICK,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_RESET_ACTIVITY						0"
		"		TAsk_GONARCH_SET_FLINCH_ACTIVITY_QUICK	0"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHASE_ENEMY_TOLERANCE,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						1"
		"		TASK_STOP_MOVING									0"
		"		TAsk_GONARCH_GET_PATH_TO_NEAREST_NODE				500"
		"		TASK_RUN_PATH										0"
		"		TASK_WAIT_FOR_MOVEMENT								0"
		"		TASK_FACE_ENEMY										0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_PHYSICS_TARGET_CHASE"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHASE_ENEMY_TOLERANCE_TIMER,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						1"
		"		TASK_STOP_MOVING									0"
		"		TAsk_GONARCH_GET_PATH_TO_NEAREST_NODE				50"
		"		TASK_RUN_PATH										0"
		"		TASK_WAIT											2"
		"		TASK_SET_SCHEDULE									SCHEDULE:SCHED_GONARCH_CHASE_ENEMY_TOLERANCE_TIMER_INTERRUPTABLE"
		"		TASK_FACE_ENEMY										0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHASE_ENEMY_TOLERANCE_TIMER_INTERRUPTABLE,

		"	Tasks"
		"		TASK_RUN_PATH										0"
		"		TASK_WAIT_FOR_MOVEMENT								0"
		"		TASK_FACE_ENEMY										0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_CAN_SUMMON"
		"		COND_HEAVY_DAMAGE"
		"		COND_GONARCH_SPIT"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHASE_ENEMY,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						1"
		"		TASK_STOP_MOVING				0"
		"		TASK_GET_CHASE_PATH_TO_ENEMY	100"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_LOST_ENEMY"
		"		COND_HEAVY_DAMAGE"
		"		COND_GONARCH_PHYSICS_TARGET_CHASE"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHASE_TARGET,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						1"
		"		TASK_STOP_MOVING												0"
		"		TAsk_GONARCH_GET_PATH_TO_Chase_TARGET							0"
		"		TASK_RUN_PATH													0"
		"		TASK_WAIT_FOR_MOVEMENT											0"
		"		TASK_FACE_ENEMY													0"
		"		TAsk_GONARCH_CLEAR_Chase_TARGET									0"
		"	Interrupts"
		"		COND_TASK_FAILED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHASE_TARGET_LOWER_ARENA,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						1"
		"		TASK_STOP_MOVING												0"
		"		TAsk_GONARCH_GET_PATH_TO_Chase_TARGET							0"
		"		TASK_RUN_PATH													0"
		"		TASK_WAIT_FOR_MOVEMENT											0"
		"		TASK_FACE_ENEMY													0"
		"		TAsk_GONARCH_CLEAR_Chase_TARGET									0"
		"	Interrupts"
		"		COND_TASK_FAILED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHASE_MAPA_CAVES,

		"	Tasks"
		"		TAsk_GONARCH_HEAVY_DAMAGE_INTERRUPT_DISABLE						1"
		"		TASK_STOP_MOVING												0"
		"		TAsk_GONARCH_GET_PATH_TO_MAPA_CAVES								0"
		"		TASK_RUN_PATH													0"
		"		TASK_WAIT_FOR_MOVEMENT											0"
		"		TASK_FACE_ENEMY													0"
		"		TAsk_GONARCH_CLEAR_Chase_TARGET									0"
		"	Interrupts"
		"		COND_GONARCH_SHOULD_ATTACK_MAPA_CAVES"
		"		COND_TASK_FAILED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_CHASE_ENEMY_AFTER_QUICK_ROAR,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_ENEMY					0"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_GONARCH_ROAR_QUICK"
		"		TASK_GET_CHASE_PATH_TO_ENEMY	50"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_LOST_ENEMY"
		"		COND_HEAVY_DAMAGE"
		"		COND_GONARCH_PHYSICS_TARGET_CHASE"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_PATROL_RUN,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE						SCHEDULE:SCHED_GONARCH_CANT_ATTACK"
		"		TASK_SET_ROUTE_SEARCH_TIME					3"
		"		TAsk_GONARCH_GET_PATH_TO_NEAREST_NODE		500"
		"		TASK_RUN_PATH								0"
		"		TASK_WAIT_FOR_MOVEMENT						0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_GIVE_WAY"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_PHYSICS_TARGET"
		"		COND_GONARCH_CAN_SUMMON"
		"		COND_GONARCH_CAN_CHARGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_LIGHT_DAMAGE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_ROAR,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_ROAR"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_ROAR_QUICK,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_ROAR_QUICK"
		"	Interrupts"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_DANCE,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_DANCE"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_DANCE"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_DANCE"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_TAUNT_DANCE,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_TAUNT"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_DANCE"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_DANCE"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_DANCE"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
		"		COND_HEAVY_DAMAGE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_TAUNT,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_TAUNT"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_TAUNT_QUICK,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_TAUNT_QUICK"
		"	Interrupts"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_TAKE_COVER_FROM_ENEMY,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_GONARCH_CANT_ATTACK"
		"		TASK_FIND_COVER_FROM_ENEMY		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_NEW_ENEMY"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_RUN_TO_COVER_NODE_FORCED,

		"	Tasks"
		"		TAsk_GONARCH_START_TIMED_COVER		0"
		"		TAsk_GONARCH_FIND_COVER_HINT_NODE	0"
		"		TASK_RUN_PATH						0"
		"		TASK_WAIT_FOR_MOVEMENT				0"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TAsk_GONARCH_WAIT_TIMED_COVER		0"
		"		TASK_SET_SCHEDULE					SCHEDULE:SCHED_ESTABLISH_LINE_OF_FIRE"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_NEW_ENEMY"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_RUN_TO_COVER_NODE,

		"	Tasks"
		"		TAsk_GONARCH_FIND_COVER_HINT_NODE	0"
		"		TASK_RUN_PATH						0"
		"		TASK_WAIT_FOR_MOVEMENT				0"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_WAIT							1"
		"		TASK_PLAY_SEQUENCE					ACTIVITY:ACT_GONARCH_ROAR"
		"		TASK_WAIT							1"
		"		TASK_SET_SCHEDULE					SCHEDULE:SCHED_ESTABLISH_LINE_OF_FIRE"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_NEW_ENEMY"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
		"		COND_GONARCH_CAN_ATTACK"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_ESTABLISH_LINE_OF_FIRE_FALLBACK,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_SET_FAIL_SCHEDULE					SCHEDULE:SCHED_PRE_FAIL_ESTABLISH_LINE_OF_FIRE"
		"		TAsk_GONARCH_GET_PATH_TO_ATTACK_NODES	250"
		"		TASK_RUN_PATH							0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"		TASK_FACE_ENEMY							0"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_HEAR_DANGER"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_MORTAR_SPAM,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TAsk_GONARCH_CALCULATE_MORTAR_FRACTAL_TARGETS				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_SPIT_MORTAR_RAPID"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_SPIT_TOO_CLOSE"
		"		COND_LOST_ENEMY"
		"		COND_GONARCH_SPIT_INVALID_DIRECTION"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_MORTAR,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_SPIT_MORTAR"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_SPIT_TOO_CLOSE"
		"		COND_LOST_ENEMY"
		"		COND_GONARCH_SPIT_INVALID_DIRECTION"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_AT_TARGET,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_RANGE_SPIT"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_MORTAR_QUICK,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_RANGE_SPIT"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_SPIT_TOO_CLOSE"
		"		COND_LOST_ENEMY"
		"		COND_GONARCH_SPIT_INVALID_DIRECTION"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_MORTAR_ACID,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TAsk_GONARCH_CALCULATE_MORTAR_FRACTAL_TARGETS				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_SPIT_MORTAR_RAPID"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_SPIT_TOO_CLOSE"
		"		COND_LOST_ENEMY"
		"		COND_GONARCH_SPIT_INVALID_DIRECTION"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_MORTAR_ACID_STATIONARY,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TAsk_GONARCH_CALCULATE_MORTAR_FRACTAL_TARGETS				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_SPIT_MORTAR"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_SPIT_TOO_CLOSE"
		"		COND_LOST_ENEMY"
		"		COND_GONARCH_SPIT_INVALID_DIRECTION"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_BALLSACK_GESTURE,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE		SCHEDULE:SCHED_GONARCH_SPIT_BALLSACK"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TAsk_GONARCH_SIDESTEP_BALLSPIT		0"
		"		TASK_WAIT					1"
		"		TAsk_GONARCH_GESTURE_ADD		ACTIVITY:ACT_GONARCH_SPIT_BALLSACK_GESTURE"
		"		TASK_RUN_PATH				0"
		"		TASK_WAIT					2"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_SPIT_TOO_CLOSE"
		"		COND_TASK_FAILED"
		"		COND_LOST_ENEMY"
		"		COND_GONARCH_SPIT_INVALID_DIRECTION"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_BALLSACK,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_SPIT_BALLSACK"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_SPIT_TOO_CLOSE"
		"		COND_TASK_FAILED"
		"		COND_LOST_ENEMY"
		"		COND_GONARCH_SPIT_INVALID_DIRECTION"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_BALLSPIT_AT_TARGET,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_SPIT_BALLSACK"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_BALLSACK_WAVE_GESTURE,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE		SCHEDULE:SCHED_GONARCH_SPIT_BALLSACK_WAVE"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TAsk_GONARCH_SIDESTEP_BALLSPIT		0"
		"		TASK_WAIT					1"
		"		TAsk_GONARCH_GESTURE_ADD		ACTIVITY:ACT_GONARCH_SPIT_BALLSACK_WAVE_GESTURE"
		"		TASK_RUN_PATH				0"
		"		TASK_WAIT					6"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_SPIT_TOO_CLOSE"
		"		COND_TASK_FAILED"
		"		COND_LOST_ENEMY"
		"		COND_GONARCH_SPIT_INVALID_DIRECTION"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SPIT_BALLSACK_WAVE,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_GONARCH_SPIT_BALLSACK_WAVE"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_SPIT_TOO_CLOSE"
		"		COND_LOST_ENEMY"
		"		COND_GONARCH_SPIT_INVALID_DIRECTION"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_MELEE_ATTACK1,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_FACE_ENEMY			0"
		"		TASK_ANNOUNCE_ATTACK	1"
		"		TASK_MELEE_ATTACK1		0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_OCCLUDED"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_SHOCK_WAVE,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_GONARCH_SHOCKWAVE"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_GONARCH_PLAYER_DEATH_CLIFF"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_IDLE_INTERRUPTABLE,

		"	Tasks"
		"		TASK_STOP_MOVING		1"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_IDLE"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_INTERRUPT_SPECIAL"
		"		COND_SEE_FEAR"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_SMELL"
		"		COND_PROVOKED"
		"		COND_GIVE_WAY"
		"		COND_HEAR_PLAYER"
		"		COND_HEAR_DANGER"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_BULLET_IMPACT"
		"		COND_IDLE_INTERRUPT"
	)


	DEFINE_SCHEDULE
	(
		SCHED_GONARCH_IDLE_NOLOOP,

		"	Tasks"
		"		TASK_STOP_MOVING		1"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_IDLE_NOLOOP"
		"		TASK_WAIT				1"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_GONARCH_INTERRUPT_SPECIAL"
		"		COND_SEE_FEAR"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_SMELL"
		"		COND_PROVOKED"
		"		COND_GIVE_WAY"
		"		COND_HEAR_PLAYER"
		"		COND_HEAR_DANGER"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_BULLET_IMPACT"
		"		COND_IDLE_INTERRUPT"
	)

AI_END_CUSTOM_NPC()


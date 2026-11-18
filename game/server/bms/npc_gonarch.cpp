//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "soundenvelope.h"
#include "ai_basenpc.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
extern const char *DetenatorIDToClassname( int iDetonatorID );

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

	DEFINE_CUSTOM_AI;

private:
	char	m_pad_lead[30080 - sizeof( CAI_BaseNPC ) - 1];
	float	m_nFlinchActivity;	// 0x7580
	char	m_pad_7584[4];
	bool	m_bPlayerInHealingPool;	// 0x7588
	char	m_pad_7589[3];
	float	m_fPlayerInHealingPool_Time;	// 0x758c
	float	m_nPlayerInHealingPool_DmgCounter;	// 0x7590
	float	m_fHidingTime;	// 0x7594
	int	m_iNumLiveCrabs;	// 0x7598
	int	m_nFlood_NumLiveCrabs;	// 0x759c
	bool	m_bStopped;	// 0x75a0
	bool	m_bTouchKillActive;	// 0x75a1
	char	m_pad_75a2[38];
	Vector	m_vSpitVelocity[3];	// 0x75c8
	char	m_pad_75ec[108];
	float	m_flSearchNoiseTime;	// 0x7658
	float	m_flAngerNoiseTime;	// 0x765c
	float	m_flBreathTime;	// 0x7660
	float	m_flPhysicsCheckTime;	// 0x7664
	float	m_flNextHeavyFlinchTime;	// 0x7668
	char	m_pad_766c[4];
	int	m_iChargeMisses;	// 0x7670
	bool	m_bDecidedNotToStop;	// 0x7674
	bool	m_bFirstPlayerSpotted;	// 0x7675
	char	m_pad_7676[3];
	bool	m_bStayStaionaryFinalArena3;	// 0x7679
	bool	m_bEnableSpecialInterrupt;	// 0x767a
	char	m_pad_767b[1];
	float	m_fSpecialInterruptTime;	// 0x767c
	char	m_pad_7680[4];
	Vector	m_vecAcidMortarLocation;	// 0x7684
	float	m_fAcidMortarRad;	// 0x7690
	Vector	m_vecPhysicsTargetStartPos;	// 0x7694
	Vector	m_vecPhysicsHitPosition;	// 0x76a0
	EHANDLE	m_hShoveTarget;	// 0x76ac
	EHANDLE	m_hChargeTarget;	// 0x76b0
	EHANDLE	m_hChargeTargetPosition;	// 0x76b4
	EHANDLE	m_hOldTarget;	// 0x76b8
	EHANDLE	m_hPhysicsTarget;	// 0x76bc
	char	m_pad_76c0[4];
	float	m_fShoveAttackPitFallTimeLimit;	// 0x76c4
	EHANDLE	m_hMortarSpitTarget;	// 0x76c8
	Vector	m_vecMortarSpitTargetPos;	// 0x76cc
	EHANDLE	m_hBallSpitTarget;	// 0x76d8
	Vector	m_vecBallSpitTargetPos;	// 0x76dc
	bool	m_bChseTargetClear;	// 0x76e8
	char	m_pad_76e9[3];
	EHANDLE	m_hChaseTarget;	// 0x76ec
	float	m_fTimeSinceChaseStarted;	// 0x76f0
	EHANDLE	m_hChaseTargetGonACave;	// 0x76f4
	float	m_nCrabsInSpawnQue;	// 0x76f8
	char	m_pad_76fc[556];
	COutputEvent	m_OnSummon;	// 0x7928
	COutputEvent	m_OnGonarchDeathPhase1;	// 0x7940
	COutputEvent	m_OnGonarchDeathPhase2;	// 0x7958
	COutputEvent	m_OnGonarchDeathPhase3;	// 0x7970
	CSoundPatch	*m_pBreathSound;	// 0x7988
	int		m_iUnknown798c;
	CSoundPatch	*m_pGrowlHighSound;	// 0x7990
	CSoundPatch	*m_pGrowlIdleSound;	// 0x7994
	CSoundPatch	*m_pConfusedSound;	// 0x7998
	int		m_iUnknown799c;
	string_t	m_strShoveTargets;	// 0x79a0
	string_t	m_strTauntNODETargets;	// 0x79a4
	string_t	m_strCoverTargetsHI;	// 0x79a8
	string_t	m_strAttackTargetsHI;	// 0x79ac
	CBaseEntity *	m_hCaveGlow[2];	// 0x79b0
	int	m_tGSState;	// 0x79b8
	char	m_pad_79bc[5];
	bool	m_bNeedDamageThresholdEvent;	// 0x79c1
	char	m_pad_79c2[2];
	float	m_fDamageThreshold;	// 0x79c4
	COutputEvent	m_OnDamageThreshold;	// 0x79c8
	CNetworkVar( char, m_iBleedingLevel );	// 0x79e0
	char	m_pad_79e1[15];
	// sizeof 31216 (0x79f0)
};

void CNPC_Gonarch::Spawn()
{
	BaseClass::Spawn();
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
}

void CNPC_Gonarch::OnRestore()
{
	BaseClass::OnRestore();
}

Class_T CNPC_Gonarch::Classify()
{
	return BaseClass::Classify();
}

float CNPC_Gonarch::GetAutoAimRadius()
{
	return BaseClass::GetAutoAimRadius();
}

void CNPC_Gonarch::TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 )
{
	BaseClass::TraceAttack( a0, a1, a2, a3 );
}

void CNPC_Gonarch::Event_Killed( CTakeDamageInfo const& a0 )
{
	BaseClass::Event_Killed( a0 );
}

void CNPC_Gonarch::Touch( CBaseEntity* a0 )
{
	BaseClass::Touch( a0 );
}

void CNPC_Gonarch::UpdateOnRemove()
{
	BaseClass::UpdateOnRemove();
}

void CNPC_Gonarch::StopLoopingSounds()
{
	CSoundEnvelopeController::GetController().SoundDestroy( m_pBreathSound );
	CSoundEnvelopeController::GetController().SoundDestroy( m_pGrowlHighSound );
	CSoundEnvelopeController::GetController().SoundDestroy( m_pGrowlIdleSound );
	CSoundEnvelopeController::GetController().SoundDestroy( m_pConfusedSound );

	m_pBreathSound = NULL;
	m_pGrowlHighSound = NULL;
	m_pGrowlIdleSound = NULL;
	m_pConfusedSound = NULL;
}

bool CNPC_Gonarch::BecomeRagdollOnClient( Vector const& a0 )
{
	return BaseClass::BecomeRagdollOnClient( a0 );
}

bool CNPC_Gonarch::CanBecomeRagdoll()
{
	return BaseClass::CanBecomeRagdoll();
}

void CNPC_Gonarch::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

void CNPC_Gonarch::PopulatePoseParameters()
{
	BaseClass::PopulatePoseParameters();
}

const impactdamagetable_t & CNPC_Gonarch::GetPhysicsImpactDamageTable()
{
	return BaseClass::GetPhysicsImpactDamageTable();
}

bool CNPC_Gonarch::HandleInteraction( int a0, void* a1, CBaseCombatCharacter* a2 )
{
	return BaseClass::HandleInteraction( a0, a1, a2 );
}

Activity CNPC_Gonarch::NPC_TranslateActivity( Activity a0 )
{
	return BaseClass::NPC_TranslateActivity( a0 );
}

int CNPC_Gonarch::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Alive( a0 );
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
	return BaseClass::ShouldGib( a0 );
}

CAI_Navigator * CNPC_Gonarch::CreateNavigator()
{
	return BaseClass::CreateNavigator();
}

void CNPC_Gonarch::GatherConditions()
{
	BaseClass::GatherConditions();
}

void CNPC_Gonarch::PrescheduleThink()
{
	BaseClass::PrescheduleThink();
}

int CNPC_Gonarch::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

int CNPC_Gonarch::SelectFailSchedule( int a0, int a1, int a2 )
{
	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

int CNPC_Gonarch::TranslateSchedule( int a0 )
{
	return BaseClass::TranslateSchedule( a0 );
}

void CNPC_Gonarch::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_Gonarch::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

void CNPC_Gonarch::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();
}

void CNPC_Gonarch::UpdateEfficiency( bool a0 )
{
	BaseClass::UpdateEfficiency( a0 );
}

bool CNPC_Gonarch::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

int CNPC_Gonarch::GetSoundInterests()
{
	return BaseClass::GetSoundInterests();
}

void CNPC_Gonarch::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "NPC_Gonarch.Die" );
}

float CNPC_Gonarch::MaxYawSpeed()
{
	return BaseClass::MaxYawSpeed();
}

float CNPC_Gonarch::StepHeight() const
{
	return BaseClass::StepHeight();
}

bool CNPC_Gonarch::OverrideMove( float a0 )
{
	return BaseClass::OverrideMove( a0 );
}

bool CNPC_Gonarch::OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 )
{
	return BaseClass::OverrideMoveFacing( a0, a1 );
}

bool CNPC_Gonarch::IsUnreachable( CBaseEntity* a0 )
{
	return BaseClass::IsUnreachable( a0 );
}

int CNPC_Gonarch::RangeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::RangeAttack1Conditions( a0, a1 );
}

int CNPC_Gonarch::MeleeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack1Conditions( a0, a1 );
}

bool CNPC_Gonarch::IsLightDamage( CTakeDamageInfo const& a0 )
{
	return a0.GetDamage() > 2.0f;
}

bool CNPC_Gonarch::IsHeavyDamage( CTakeDamageInfo const& a0 )
{
	return BaseClass::IsHeavyDamage( a0 );
}

bool CNPC_Gonarch::ShouldProbeCollideAgainstEntity( CBaseEntity* a0 )
{
	return BaseClass::ShouldProbeCollideAgainstEntity( a0 );
}

int CNPC_Gonarch::SelectScheduleIntro()
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleDefault()
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleChase()
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleDefault2()
{
	return SelectScheduleDefault();
}

int CNPC_Gonarch::SelectScheduleFinalArena()
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleFinalArena2()
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleFinalArena3()
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleMapBCliff()
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleHealingIsland( bool a0 )
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleMapCCrystalCaves()
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleMapCChase()
{
	return 0;
}

int CNPC_Gonarch::SelectScheduleMapACaveRun()
{
	return 0;
}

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
}

void CNPC_Gonarch::InputClearChargeTarget( inputdata_t &inputdata )
{
	m_hChargeTarget = NULL;
}

void CNPC_Gonarch::InputSetBallSpitTarget( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSetMortarSpitTarget( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSetMortarSpitTarget_Single( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSetChaseTarget( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSetGoalTarget( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSetGoalTargetFinalArena3( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSetGoalTargetGonACave( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputRagdoll( inputdata_t &inputdata )
{
	if ( IsAlive() )
	{
		m_iHealth = 1;
		TakeDamage( CTakeDamageInfo( this, this, 1.0f, DMG_CRUSH ) );
	}
}

void CNPC_Gonarch::InputSummonedCrabDied( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputChangeInternalState( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputChangeGodMode( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputChangeNPCState( inputdata_t &inputdata )
{
	m_NPCState = (NPC_STATE)inputdata.value.Int();
}

void CNPC_Gonarch::InputSetPhase2( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSetPhase3( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSetAcidMortarVolume( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputDoAcidMortarAttack( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputTurnOnHealingPool( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputTurnOFFHealingPool( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputStartPlayerDeathTaunt( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputPlayerFallingDown( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputPlayChargeCrash( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSetHealth( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSummonFlooding( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSummonFloodingMax( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSummonFloodingMin( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSummonFloodingMinInterval( inputdata_t &inputdata )
{
}

void CNPC_Gonarch::InputSummonFloodingResetLiveCrabCount( inputdata_t &inputdata )
{
	m_nFlood_NumLiveCrabs = 0;
}

void CNPC_Gonarch::InputSummonDrop( inputdata_t &inputdata )
{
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
//	DEFINE_FIELD( myParams.m_bHeavyDmgInterruptDisable, FIELD_BOOLEAN ),	// +0xe65
//	DEFINE_FIELD( myParams.m_fHeavyDmgInterruptTime, FIELD_FLOAT ),	// +0xe68
//	DEFINE_FIELD( myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable, FIELD_BOOLEAN ),	// +0xe6c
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
	DEFINE_ARRAY( m_vSpitVelocity, FIELD_VECTOR, 3 ),	// +0x75c8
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
	DEFINE_ARRAY( m_hCaveGlow, FIELD_CLASSPTR, 2 ),	// +0x79b0
	DEFINE_OUTPUT( m_OnSummon, "OnSummon" ),	// +0x7928
	DEFINE_OUTPUT( m_OnGonarchDeathPhase1, "OnGonarchDeathPhase1" ),	// +0x7940
	DEFINE_OUTPUT( m_OnGonarchDeathPhase2, "OnGonarchDeathPhase2" ),	// +0x7958
	DEFINE_OUTPUT( m_OnGonarchDeathPhase3, "OnGonarchDeathPhase3" ),	// +0x7970
//	DEFINE_SOUNDPATCH( m_pGrowlHighSound ),	// +0x7988
//	DEFINE_SOUNDPATCH( m_pGrowlLowSound ),	// +0x798c
//	DEFINE_SOUNDPATCH( m_pGrowlIdleSound ),	// +0x7990
//	DEFINE_SOUNDPATCH( m_pBreathSound ),	// +0x7994
//	DEFINE_SOUNDPATCH( m_pConfusedSound ),	// +0x7998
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
AI_END_CUSTOM_NPC()


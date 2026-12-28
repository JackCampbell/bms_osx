//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The Nihilanth.
//
//=============================================================================//

#include "cbase.h"
#include <algorithm>
#include "npc_nihilanth.h"
#include "npc_nihilanth_pylon.h"
#include "npc_nihi_Ballz.h"
#include "npc_nihi_animbeam.h"
#include "npc_nihi_teles.h"
#include "ai_default.h"
#include "ai_schedule.h"
#include "ai_hint.h"
#include "ai_squad.h"
#include "npc_xontroller.h"
#include "ai_senses.h"
#include "npcevent.h"
#include "props.h"
#include "particle_parse.h"
#include "saverestore_utlvector.h"
#include "physics_saverestore.h"
#include "eventlist.h"
#include "activitylist.h"
#include "IEffects.h"
#include "beam_flags.h"
#include "Sprite.h"
#include "te_effect_dispatch.h"
#include "newlights.h"
#include "hl2_shareddefs.h"
#include "bms_basedetenator.h"
#include "misc_psychokinesis_projectile.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

bool CalculateRandomPointsInSphereFractal3( float flRadius, float flVariance, CUtlVector<Vector> &list );
bool CalculateRandomPointsInSphereFractal4( float flRadius, float flVariance, CUtlVector<Vector> &list );
bool CalculateRandomPointsInSphereFractal9( float flRadius, float flInnerVariance, float flOuterVariance, float flMinDist, CUtlVector<Vector> &list );
bool CalculateRandomPointsInSphereFractal12( float flRadius, float flInnerVariance, float flOuterVariance, float flMinDist, CUtlVector<Vector> &list );
bool CalculateRandomPointsInSphereFractal16( float flRadius, float flInnerVariance, float flOuterVariance, float flMinDist, CUtlVector<Vector> &list );

extern ConVar sk_detenator_energy_max_speed;

class CInfoNihilanthSummon : public CPointEntity
{
	DECLARE_CLASS( CInfoNihilanthSummon, CPointEntity );
	DECLARE_DATADESC();
};

int ACT_NIHILANTH_ATTACK_SHOCKWAVE;
int ACT_NIHILANTH_ATTACK_SHOCKWAVE_DUMMY;
int ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE_DUMMY;
int ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE;
int ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE_2;
int ACT_NIHILANTH_ATTACK_SUMMON_ENTER;
int ACT_NIHILANTH_ATTACK_SUMMON_LOOP;
int ACT_NIHILANTH_ATTACK_SUMMON_END;
int ACT_NIHILANTH_ATTACK_VORTEX_SHIELD;
int ACT_NIHILANTH_ATTACK_TELE_PROP_ENTER;
int ACT_NIHILANTH_ATTACK_TELE_PROP_LOOP;
int ACT_NIHILANTH_ATTACK_TELE_PROP_END;
int ACT_NIHILANTH_ATTACK_DROP_MOON;
int ACT_NIHILANTH_ATTACK_TELEKENESIS;
int ACT_NIHILANTH_ATTACK_PSYCHOKINESIS;
int ACT_NIHILANTH_ATTACK_BALLZ;
int ACT_NIHILANTH_ATTACK_BALLZ_P2;
int ACT_NIHILANTH_ATTACK_BALLZ_P3;
int ACT_NIHILANTH_ATTACK_BALLZ_OUT;
int ACT_NIHILANTH_ATTACK_ZAP;
int ACT_NIHILANTH_ATTACK_ZAP_P2;
int ACT_NIHILANTH_ATTACK_FINAL_FLASH;
int ACT_NIHILANTH_ATTACK_BEAM_SWIPE;
int ACT_NIHILANTH_HEAL;
int ACT_NIHILANTH_HEAL_ENTER;
int ACT_NIHILANTH_HEAL_END;
int ACT_NIHILANTH_HEAL_INTERRUPT;
int ACT_IDLE_SWITCH;
int ACT_NIHILANTH_ANGER;
int ACT_NIHILANTH_FLINCH_BIG;
int ACT_NIHILANTH_SCARED;
int ACT_NIHILANTH_FLINCH_LIGHT;
int ACT_AGONY_START;
int ACT_AGONY;
int ACT_NIHILANTH_TAUNT;
int ACT_NIHILANTH_LAUGH;
int ACT_NIHILANTH_SCARED_FAST1;
int ACT_NIHILANTH_SCARED_FAST2;

int AE_NIHILANTH_ATTACK_SHOCKWAVE_A;
int AE_NIHILANTH_ATTACK_SHOCKWAVE_B;
int AE_NIHILANTH_ATTACK_SHOCKWAVE_C;
int AE_NIHILANTH_ATTACK_SHOCKWAVE_P3_A;
int AE_NIHILANTH_ATTACK_SHOCKWAVE_P3_B;
int AE_NIHILANTH_ATTACK_SHOCKWAVE_P3_C;
int AE_NIHILANTH_ATTACK_MORTAR_SIMPLE;
int AE_NIHILANTH_ATTACK_MORTAR_SIMPLE_2;
int AE_NIHILANTH_ATTACK_SUMMON;
int AE_NIHILANTH_ATTACK_VORTEX_SHIELD;
int AE_NIHILANTH_ATTACK_TELE_PROP;
int AE_NIHILANTH_ATTACK_DROP_MOON;
int AE_NIHILANTH_ATTACK_TELEKENESIS_BEGIN;
int AE_NIHILANTH_ATTACK_TELEKENESIS_END;
int AE_NIHILANTH_ATTACK_BALLZ;
int AE_NIHILANTH_ATTACK_BALLZ_P2_0;
int AE_NIHILANTH_ATTACK_BALLZ_P2_1;
int AE_NIHILANTH_ATTACK_BALLZ_P2_2;
int AE_NIHILANTH_ATTACK_BALLZ_P2_3;
int AE_NIHILANTH_ATTACK_BALLZ_P2_4;
int AE_NIHILANTH_ATTACK_BALLZ_P3;
int AE_NIHILANTH_ATTACK_BALLZ_P3_LAST;
int AE_NIHILANTH_ATTACK_BALLZ_OUT;
int AE_NIHILANTH_ATTACK_ZAP_START;
int AE_NIHILANTH_ATTACK_ZAP_END;
int AE_NIHILANTH_ATTACK_ZAP_P2_START;
int AE_NIHILANTH_ATTACK_ZAP_P2_END;
int AE_NIHILANTH_ATTACK_ZAP_P3_START;
int AE_NIHILANTH_ATTACK_ZAP_P3_END;
int AE_NIHILANTH_ATTACK_BEAM_SWIPE_START;
int AE_NIHILANTH_ATTACK_BEAM_SWIPE_END;
int AE_NIHILANTH_DRAW_HEALTH;
int AE_NIHILANTH_BARRIER_REQUEST;
int AE_NIHILANTH_LIGHT_ON;
int AE_NIHILANTH_LIGHT_OFF;

ConVar sk_nihi_collision_scale( "sk_nihi_collision_scale", "25.0f", FCVAR_GAMEDLL );
ConVar sk_nihi_zone1( "sk_nihi_zone1", "1100", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_nihi_zone2( "sk_nihi_zone2", "2300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar sk_nihi_zone3( "sk_nihi_zone3", "3300", FCVAR_GAMEDLL|FCVAR_CHEAT );
ConVar dev_nihi_State( "dev_nihi_State", "-1", FCVAR_GAMEDLL|FCVAR_CHEAT, " 0.Idle 1.Phase1 2.Phase2 3.Phase3 4.Phase4 5.Heal 6.Zap1 7.Zap2 8.FinalFlash 9.Ballz1 10.Ballz2 11.Ballz3 12.Shockwave 13.Mortar 14.Mortar_2 15.Mortar_3 16.Summon 17.VortexShield 18.Tele_Props 19.BallzOut 20.DropMoon 21.BeamSwipe 22.Telekenesis 23.Summon_2 24.Summon_3 25.Teleprops_2 26.Teleprops_3 27.RockBarrier1 28.RockBarrier2\t\t- More states will be added as needed " );
ConVar sk_nihi_hp_tracker_time( "sk_nihi_hp_tracker_time", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_hp_tracker_threshold( "sk_nihi_hp_tracker_threshold", "60", FCVAR_GAMEDLL );
ConVar sk_nihi_hp_tracker_threshold_vortex( "sk_nihi_hp_tracker_threshold_vortex", "30", FCVAR_GAMEDLL );
ConVar sk_nihi_hp_tracker_threshold_vortex_urgent( "sk_nihi_hp_tracker_threshold_vortex_urgent", "60", FCVAR_GAMEDLL );
ConVar sk_nihi_hp_tracker_interrupt_chance( "sk_nihi_hp_tracker_interrupt_chance", "60", FCVAR_GAMEDLL );
ConVar sk_nihi_hp_threshold_mini_flinch( "sk_nihi_hp_threshold_mini_flinch", "10", FCVAR_GAMEDLL );
ConVar sk_nihi_shielddmg_tracker_time( "sk_nihi_shielddmg_tracker_time", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_shielddmg_threshold( "sk_nihi_shielddmg_threshold", "50", FCVAR_GAMEDLL );
ConVar sk_nihi_single_pylon_healing_nihi( "sk_nihi_single_pylon_healing_nihi", "333", FCVAR_GAMEDLL );
ConVar sk_nihi_single_pylon_healing_shield( "sk_nihi_single_pylon_healing_shield", "333", FCVAR_GAMEDLL );
ConVar sk_nihi_single_pylon_min_heal_time( "sk_nihi_single_pylon_min_heal_time", "10", FCVAR_GAMEDLL );
ConVar sk_nihi_hp_max_phase2( "sk_nihi_hp_max_phase2", "800", FCVAR_GAMEDLL );
ConVar sk_nihi_hp_max( "sk_nihi_hp_max", "3000", FCVAR_GAMEDLL );
ConVar sk_nihi_hp_max_phase4( "sk_nihi_hp_max_phase4", "75", FCVAR_GAMEDLL );
ConVar sk_nihi_hp_shield( "sk_nihi_hp_shield", "4000", FCVAR_GAMEDLL|FCVAR_HIDDEN );
ConVar sk_nihi_hp_shield_phase2( "sk_nihi_hp_shield_phase2", "1000", FCVAR_GAMEDLL|FCVAR_HIDDEN );
ConVar sk_nihi_hp_shield_phase3( "sk_nihi_hp_shield_phase3", "1500", FCVAR_GAMEDLL|FCVAR_HIDDEN );
ConVar sk_nihi_hp_heal_chance( "sk_nihi_hp_heal_chance", "30", 0 );
ConVar sk_nihi_hp_before_trying_to_heal( "sk_nihi_hp_before_trying_to_heal", "0.8", 0 );
ConVar sk_nihi_hp_before_trying_to_heal_2( "sk_nihi_hp_before_trying_to_heal_2", "0.4", 0 );
ConVar sk_nihi_shield_impact_solid_angle_threshold( "sk_nihi_shield_impact_solid_angle_threshold", "7", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_shield_impact_factor_per_dmg( "sk_nihi_shield_impact_factor_per_dmg", "0.01", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_shield_impact_weakspot_dmg_scale( "sk_nihi_shield_impact_weakspot_dmg_scale", "0.4", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_shield_impact_recovery_rate( "sk_nihi_shield_impact_recovery_rate", "0.18", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_shield_impact_recovery_rate_healing( "sk_nihi_shield_impact_recovery_rate_healing", "10", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_flinch_time_p1( "sk_nihi_flinch_time_p1", "10", FCVAR_GAMEDLL );
ConVar sk_nihi_flinch_time_p2( "sk_nihi_flinch_time_p2", "15", FCVAR_GAMEDLL );
ConVar sk_nihi_flinch_time_p3( "sk_nihi_flinch_time_p3", "15", FCVAR_GAMEDLL );
ConVar sk_nihi_player_dmg_time_threshold( "sk_nihi_player_dmg_time_threshold", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_player_dmg_threshold( "sk_nihi_player_dmg_threshold", "50", FCVAR_GAMEDLL );
ConVar sk_nihi_camp_player_heal_threshold( "sk_nihi_camp_player_heal_threshold", "5", FCVAR_GAMEDLL );
ConVar sk_nihi_camp_hiding_threshold( "sk_nihi_camp_hiding_threshold", "5", FCVAR_GAMEDLL );
ConVar sk_nihi_zapstorm_initial_inaccuracy( "sk_nihi_zapstorm_initial_inaccuracy", "1000", FCVAR_GAMEDLL );
ConVar sk_nihi_zapstorm_blast_radius( "sk_nihi_zapstorm_blast_radius", "50", FCVAR_GAMEDLL );
ConVar sk_nihi_zapstorm_blast_damage( "sk_nihi_zapstorm_blast_damage", "10", FCVAR_GAMEDLL );
ConVar sk_nihi_zapstorm_accuracy_gain_per_attack( "sk_nihi_zapstorm_accuracy_gain_per_attack", "30", FCVAR_GAMEDLL );
ConVar sk_nihi_zapstorm_wait_per_strike( "sk_nihi_zapstorm_wait_per_strike", "0.4", FCVAR_GAMEDLL );
ConVar sk_nihi_zapstorm2_accuracy_gain_per_attack( "sk_nihi_zapstorm2_accuracy_gain_per_attack", "60", FCVAR_GAMEDLL );
ConVar sk_nihi_zapstorm2_wait_per_strike( "sk_nihi_zapstorm2_wait_per_strike", "0.2", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_damage_over_time( "sk_nihi_bs_damage_over_time", "2000", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_time_to_activate( "sk_nihi_bs_time_to_activate", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_time_to_activate_diff( "sk_nihi_bs_time_to_activate_diff", "1.0", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_time_to_live( "sk_nihi_bs_time_to_live", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_move_offset_pitch( "sk_nihi_bs_move_offset_pitch", "10", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_move_offset_pitch_p3( "sk_nihi_bs_move_offset_pitch_p3", "13", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_move_offset_yaw( "sk_nihi_bs_move_offset_yaw", "100", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_move_beam_count( "sk_nihi_bs_move_beam_count", "7", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_move_beam_count_max_bottom( "sk_nihi_bs_move_beam_count_max_bottom", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_beam_width( "sk_nihi_bs_beam_width", "20", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_beam_noise_amplitude_1( "sk_nihi_bs_beam_noise_amplitude_1", "5", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_beam_noise_amplitude_2( "sk_nihi_bs_beam_noise_amplitude_2", "8", FCVAR_GAMEDLL );
ConVar sk_nihi_bs_beam_scrollrate( "sk_nihi_bs_beam_scrollrate", "15", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_spawn_pos_mode( "sk_nihi_mortar_spawn_pos_mode", "3", FCVAR_GAMEDLL, "0-3" );
ConVar sk_nihi_mortar_spawn_pos_prediction( "sk_nihi_mortar_spawn_pos_prediction", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_spawn_pos_push_dist( "sk_nihi_mortar_spawn_pos_push_dist", "2000", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_time_sleep_min( "sk_nihi_mortar_time_sleep_min", "1.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_time_sleep_max( "sk_nihi_mortar_time_sleep_max", "1.5", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_time_sleep_min_p3( "sk_nihi_mortar_time_sleep_min_p3", "0.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_time_sleep_max_p3( "sk_nihi_mortar_time_sleep_max_p3", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_time_warning_min( "sk_nihi_mortar_time_warning_min", "3.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_time_warning_max( "sk_nihi_mortar_time_warning_max", "3.5", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_dmg_explode( "sk_nihi_mortar_dmg_explode", "175.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_dmg_radius( "sk_nihi_mortar_dmg_radius", "140.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_dmg_radius_p3( "sk_nihi_mortar_dmg_radius_p3", "150.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_dmg_radius_dmg_mult( "sk_nihi_mortar_dmg_radius_dmg_mult", "0.9", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p1_spawn_radius( "sk_nihi_mortar_p1_spawn_radius", "310.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p1_spawn_radius_outer_variance( "sk_nihi_p1_mortar_spawn_radius_outer_variance", "0.1", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p1_spawn_radius_inner_variance( "sk_nihi_p1_mortar_spawn_radius_inner_variance", "0.1", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p2_spawn_radius( "sk_nihi_mortar_p2_spawn_radius", "240.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p2_spawn_radius_outer_variance( "sk_nihi_mortar_p2_spawn_radius_outer_variance", "0.05", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p2_spawn_radius_inner_variance( "sk_nihi_mortar_p2_spawn_radius_inner_variance", "0.1", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p2_spawn_radius_outer2( "sk_nihi_mortar_p2_spawn_radius_outer2", "900.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p2_spawn_radius_outer2_variance( "sk_nihi_mortar_p2_spawn_radius_outer2_variance", "0.075", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p3_spawn_radius( "sk_nihi_mortar_p3_spawn_radius", "200.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p3_spawn_radius_inner_variance( "sk_nihi_mortar_p3_spawn_radius_inner_variance", "0.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p3_spawn_radius_outer( "sk_nihi_mortar_p3_spawn_radius_outer", "420.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p3_spawn_radius_outer_variance( "sk_nihi_mortar_p3_spawn_radius_outer_variance", "0.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p3_spawn_radius_outer2( "sk_nihi_mortar_p3_spawn_radius_outer2", "1100.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p3_spawn_radius_outer2_variance( "sk_nihi_mortar_p3_spawn_radius_outer2_variance", "0.0", FCVAR_GAMEDLL );
ConVar sk_nihi_mortar_p3_spawn_3x( "sk_nihi_mortar_p3_spawn_3x", "0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_heal_defenders_delay( "sk_nihi_summon_heal_defenders_delay", "1.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_heal_defenders_distthreshold( "sk_nihi_summon_heal_defenders_distthreshold", "2200.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_time_total( "sk_nihi_summon_time_total", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_time_between_spawns( "sk_nihi_summon_time_between_spawns", "0.25", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_max_before_next_attack_p1( "sk_nihi_summon_max_before_next_attack_p1", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_max_before_next_attack_p2( "sk_nihi_summon_max_before_next_attack_p2", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_max_before_next_attack_p3( "sk_nihi_summon_max_before_next_attack_p3", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_mix_type( "sk_nihi_summon_mix_type", "1", FCVAR_GAMEDLL|FCVAR_CHEAT, "0:OrignalMix 1:MixNerfed" );
ConVar sk_nihi_summon_time_delay_to_ignore_npc_count_1( "sk_nihi_summon_time_delay_to_ignore_npc_count_1", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_time_delay_to_ignore_npc_count_2( "sk_nihi_summon_time_delay_to_ignore_npc_count_2", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_time_delay_to_ignore_npc_count_3( "sk_nihi_summon_time_delay_to_ignore_npc_count_3", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_crab1_rad_min( "sk_nihi_summon_wave_crab1_rad_min", "50", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_crab1_rad_max( "sk_nihi_summon_wave_crab1_rad_max", "500", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_crab1_min( "sk_nihi_summon_wave_crab1_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_crab1_max( "sk_nihi_summon_wave_crab1_max", "4", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_crab1_per_node( "sk_nihi_summon_wave_crab1_per_node", "5", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_crab1_multi_push_dist( "sk_nihi_summon_wave_crab1_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_zmb1_rad_min( "sk_nihi_summon_wave_zmb1_rad_min", "50", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_zmb1_rad_max( "sk_nihi_summon_wave_zmb1_rad_max", "700", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_zmb1_min( "sk_nihi_summon_wave_zmb1_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_zmb1_max( "sk_nihi_summon_wave_zmb1_max", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_zmb1_per_node( "sk_nihi_summon_wave_zmb1_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_zmb1_multi_push_dist( "sk_nihi_summon_wave_zmb1_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he1_rad_min( "sk_nihi_summon_wave_he1_rad_min", "0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he1_rad_max( "sk_nihi_summon_wave_he1_rad_max", "15000", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he1_min( "sk_nihi_summon_wave_he1_min", "6", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he1_max( "sk_nihi_summon_wave_he1_max", "11", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he1_per_node( "sk_nihi_summon_wave_he1_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he1_multi_push_dist( "sk_nihi_summon_wave_he1_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_she1_rad_min( "sk_nihi_summon_wave_she1_rad_min", "250", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_she1_rad_max( "sk_nihi_summon_wave_she1_rad_max", "2500", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_she1_min( "sk_nihi_summon_wave_she1_min", "5", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_she1_max( "sk_nihi_summon_wave_she1_max", "10", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_she1_per_node( "sk_nihi_summon_wave_she1_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_she1_multi_push_dist( "sk_nihi_summon_wave_she1_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mbq1_rad_min( "sk_nihi_summon_wave_mbq1_rad_min", "100", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mbq1_rad_max( "sk_nihi_summon_wave_mbq1_rad_max", "500", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mbq1_min( "sk_nihi_summon_wave_mbq1_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mbq1_max( "sk_nihi_summon_wave_mbq1_max", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mbq1_per_node( "sk_nihi_summon_wave_mbq1_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mbq1_multi_push_dist( "sk_nihi_summon_wave_mbq1_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he2_rad_min( "sk_nihi_summon_wave_he2_rad_min", "50", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he2_rad_max( "sk_nihi_summon_wave_he2_rad_max", "500", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he2_min( "sk_nihi_summon_wave_he2_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he2_max( "sk_nihi_summon_wave_he2_max", "4", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he2_per_node( "sk_nihi_summon_wave_he2_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_he2_multi_push_dist( "sk_nihi_summon_wave_he2_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_khe2_rad_min( "sk_nihi_summon_wave_khe2_rad_min", "450", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_khe2_rad_max( "sk_nihi_summon_wave_khe2_rad_max", "2700", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_khe2_min( "sk_nihi_summon_wave_khe2_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_khe2_max( "sk_nihi_summon_wave_khe2_max", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_khe2_per_node( "sk_nihi_summon_wave_khe2_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_khe2_multi_push_dist( "sk_nihi_summon_wave_khe2_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq2_rad_min( "sk_nihi_summon_wave_bq2_rad_min", "500", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq2_rad_max( "sk_nihi_summon_wave_bq2_rad_max", "3000", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq2_min( "sk_nihi_summon_wave_bq2_min", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq2_max( "sk_nihi_summon_wave_bq2_max", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq2_per_node( "sk_nihi_summon_wave_bq2_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq2_multi_push_dist( "sk_nihi_summon_wave_bq2_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc2_rad_min( "sk_nihi_summon_wave_xc2_rad_min", "500", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc2_rad_max( "sk_nihi_summon_wave_xc2_rad_max", "3000", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc2_min( "sk_nihi_summon_wave_xc2_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc2_max( "sk_nihi_summon_wave_xc2_max", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc2_per_node( "sk_nihi_summon_wave_xc2_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc2_multi_push_dist( "sk_nihi_summon_wave_xc2_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mgr2_rad_min( "sk_nihi_summon_wave_mgr2_rad_min", "700", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mgr2_rad_max( "sk_nihi_summon_wave_mgr2_rad_max", "3000", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mgr2_min( "sk_nihi_summon_wave_mgr2_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mgr2_max( "sk_nihi_summon_wave_mgr2_max", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mgr2_per_node( "sk_nihi_summon_wave_mgr2_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_mgr2_multi_push_dist( "sk_nihi_summon_wave_mgr2_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_podmgr2_rad_min( "sk_nihi_summon_wave_podmgr2_rad_min", "100", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_podmgr2_rad_max( "sk_nihi_summon_wave_podmgr2_rad_max", "800", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_podmgr2_min( "sk_nihi_summon_wave_podmgr2_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_podmgr2_max( "sk_nihi_summon_wave_podmgr2_max", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_podmgr2_per_node( "sk_nihi_summon_wave_podmgr2_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_podmgr2_multi_push_dist( "sk_nihi_summon_wave_podmgr2_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq3_rad_min( "sk_nihi_summon_wave_bq3_rad_min", "250", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq3_rad_max( "sk_nihi_summon_wave_bq3_rad_max", "2000", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq3_min( "sk_nihi_summon_wave_bq3_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq3_max( "sk_nihi_summon_wave_bq3_max", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq3_per_node( "sk_nihi_summon_wave_bq3_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_bq3_multi_push_dist( "sk_nihi_summon_wave_bq3_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc3_rad_min( "sk_nihi_summon_wave_xc3_rad_min", "500", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc3_rad_max( "sk_nihi_summon_wave_xc3_rad_max", "2500", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc3_min( "sk_nihi_summon_wave_xc3_min", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc3_max( "sk_nihi_summon_wave_xc3_max", "4", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc3_per_node( "sk_nihi_summon_wave_xc3_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_xc3_multi_push_dist( "sk_nihi_summon_wave_xc3_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_gr3_rad_min( "sk_nihi_summon_wave_gr3_rad_min", "400", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_gr3_rad_max( "sk_nihi_summon_wave_gr3_rad_max", "2500", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_gr3_min( "sk_nihi_summon_wave_gr3_min", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_gr3_max( "sk_nihi_summon_wave_gr3_max", "4", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_gr3_per_node( "sk_nihi_summon_wave_gr3_per_node", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_summon_wave_gr3_multi_push_dist( "sk_nihi_summon_wave_gr3_multi_push_dist", "75.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_float_duration( "sk_nihi_teloported_junk_float_duration", "2.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_launch_duration( "sk_nihi_teloported_junk_launch_duration", "8.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_launch_force_starting_p1( "sk_nihi_teloported_junk_launch_force_starting_p1", "1024.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_launch_force_ending_p1( "sk_nihi_teloported_junk_launch_force_ending_p1", "8192.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_launch_force_starting_p2( "sk_nihi_teloported_junk_launch_force_starting_p2", "4024.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_launch_force_ending_p2( "sk_nihi_teloported_junk_launch_force_ending_p2", "8192.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_launch_force_starting_p3( "sk_nihi_teloported_junk_launch_force_starting_p3", "4024.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_launch_force_ending_p3( "sk_nihi_teloported_junk_launch_force_ending_p3", "16192.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_launch_force_starting_p4( "sk_nihi_teloported_junk_launch_force_starting_p4", "2048.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teloported_junk_launch_force_ending_p4( "sk_nihi_teloported_junk_launch_force_ending_p4", "12192.0", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_time_to_live( "sk_nihi_teleprop_time_to_live", "1.5", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_fov_Check_for_easynodes( "sk_nihi_teleprop_fov_Check_for_easynodes", "0", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p1_rad( "sk_nihi_teleprop_p1_rad", "9999", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p1_min( "sk_nihi_teleprop_p1_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p1_max( "sk_nihi_teleprop_p1_max", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p1_time_to_activate( "sk_nihi_teleprop_p1_time_to_activate", "2.5", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p2_rad( "sk_nihi_teleprop_p2_rad", "9999", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p2_min( "sk_nihi_teleprop_p2_min", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p2_max( "sk_nihi_teleprop_p2_max", "4", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p2_time_to_activate( "sk_nihi_teleprop_p2_time_to_activate", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p3_rad( "sk_nihi_teleprop_p3_rad", "9999", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p3_min( "sk_nihi_teleprop_p3_min", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p3_max( "sk_nihi_teleprop_p3_max", "5", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p3_count_on_face( "sk_nihi_teleprop_p3_count_on_face", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p3_time_to_activate( "sk_nihi_teleprop_p3_time_to_activate", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p4_rad( "sk_nihi_teleprop_p4_rad", "9999", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p4_min( "sk_nihi_teleprop_p4_min", "1", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p4_max( "sk_nihi_teleprop_p4_max", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p4_count_on_face( "sk_nihi_teleprop_p4_count_on_face", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_teleprop_p4_time_to_activate( "sk_nihi_teleprop_p4_time_to_activate", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_tk_max_objects( "sk_nihi_tk_max_objects", "4", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz2_activation_delay( "sk_nihi_ballz2_activation_delay", "1.0", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_activation_delay( "sk_nihi_ballz3_activation_delay", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_explosion_dmg( "sk_nihi_ballz3_explosion_dmg", "12.0", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_explosion_dmg_p1( "sk_nihi_ballz3_explosion_dmg_p1", "16.0", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_explosion_dmg_p2( "sk_nihi_ballz3_explosion_dmg_p2", "16.0", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_velocity_time( "sk_nihi_ballz3_velocity_time", "0.25", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_velocity_time_p1( "sk_nihi_ballz3_velocity_time_p1", "1.0", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_velocity_time_p2( "sk_nihi_ballz3_velocity_time_p2", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_prediction_time( "sk_nihi_ballz3_prediction_time", "0.1", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_prediction_time_p1( "sk_nihi_ballz3_prediction_time_p1", "0.05", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_prediction_time_p2( "sk_nihi_ballz3_prediction_time_p2", "0.1", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_extraballz_pushout_dist_side( "sk_nihi_ballz3_extraballz_pushout_dist_side", "400", FCVAR_GAMEDLL );
ConVar sk_nihi_ballz3_extraballz_pushout_dist_vert( "sk_nihi_ballz3_extraballz_pushout_dist_vert", "320", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_activation_delay( "sk_nihi_ballzout_activation_delay", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_drop_delay( "sk_nihi_ballzout_drop_delay", "0.1", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_velocity_time( "sk_nihi_ballzout_velocity_time", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_prediction_time( "sk_nihi_ballzout_prediction_time", "1.0", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_dmg_over_time( "sk_nihi_ballzout_dmg_over_time", "2.5", FCVAR_GAMEDLL, "Damage done every 0.1s" );
ConVar sk_nihi_ballzout_dmg_radius( "sk_nihi_ballzout_dmg_radius", "250.0", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_aoe_ttl( "sk_nihi_ballzout_aoe_ttl", "5", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_dmg_over_time_p4( "sk_nihi_ballzout_dmg_over_time_p4", "1.5", FCVAR_GAMEDLL, "Damage done every 0.1s" );
ConVar sk_nihi_ballzout_dmg_radius_p4( "sk_nihi_ballzout_dmg_radius_p4", "150.0", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_aoe_ttl_p4( "sk_nihi_ballzout_aoe_ttl_p4", "5", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_z_offset( "sk_nihi_ballzout_z_offset", "350", FCVAR_GAMEDLL );
ConVar sk_nihi_ballzout_z_offset_healingpool( "sk_nihi_ballzout_z_offset_healingpool", "500", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_dmg( "sk_nihi_shockwave_dmg", "25", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_speed( "sk_nihi_shockwave_speed", "750", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_dmg_rad_width( "sk_nihi_shockwave_dmg_rad_width", "500", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_dmg_rad_height( "sk_nihi_shockwave_dmg_rad_height", "20", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_offset( "sk_nihi_shockwave_offset", "-1200", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_offset_p4( "sk_nihi_shockwave_offset_p4", "-1200", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_die_delay( "sk_nihi_shockwave_die_delay", "20", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_wave_delay( "sk_nihi_shockwave_wave_delay", "1.0", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_wave_force_depreciated( "sk_nihi_shockwave_wave_force_depreciated", "100", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_wave_count( "sk_nihi_shockwave_wave_count", "3", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_light_R( "sk_nihi_shockwave_light_R", "255", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_light_G( "sk_nihi_shockwave_light_G", "160", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_light_B( "sk_nihi_shockwave_light_B", "160", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_light_A( "sk_nihi_shockwave_light_A", "255", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_light_intensity( "sk_nihi_shockwave_light_intensity", "8000", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_light_rad( "sk_nihi_shockwave_light_rad", "512", FCVAR_GAMEDLL );
ConVar sk_nihi_shockwave_light_offset( "sk_nihi_shockwave_light_offset", "-100", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_time_gather( "sk_nihi_vs_time_gather", "5", 0 );
ConVar sk_nihi_vs_time_prep_to_fire( "sk_nihi_vs_time_prep_to_fire", "1.0", 0 );
ConVar sk_nihi_vs_time_fire( "sk_nihi_vs_time_fire", "2", 0 );
ConVar sk_nihi_vs_time_die( "sk_nihi_vs_time_die", "1", 0 );
ConVar sk_nihi_vs_attach_offset_x( "sk_nihi_vs_attach_offset_x", "800", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_attach_offset_z( "sk_nihi_vs_attach_offset_z", "200", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_move_speed_x( "sk_nihi_vs_move_speed_x", "0.0", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_move_speed_y( "sk_nihi_vs_move_speed_y", "0.0", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_col_normal( "sk_nihi_vs_col_normal", "255 255 255 255", 0 );
ConVar sk_nihi_vs_col_impact( "sk_nihi_vs_col_impact", "255 255 255 255", 0 );
ConVar sk_nihi_vs_col_prep_to_fire( "sk_nihi_vs_col_prep_to_fire", "255 0 0 255", 0 );
ConVar sk_nihi_vs_col_shift_impact_per_dmg( "sk_nihi_vs_col_shift_impact_per_dmg", "50", 0 );
ConVar sk_nihi_vs_col_shift_delta_max( "sk_nihi_vs_col_shift_delta_max", "4", 0 );
ConVar sk_nihi_vs_col_shift_speed( "sk_nihi_vs_col_shift_speed", "0.5", 0 );
ConVar sk_nihi_vs_col_prep_to_fire_speed( "sk_nihi_vs_col_prep_to_fire_speed", "0.5", 0 );
ConVar sk_nihi_vs_dmgball_fire_dmg_scale( "sk_nihi_vs_dmgball_fire_dmg_scale", "50", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_dmgball_shock_dmg_scale( "sk_nihi_vs_dmgball_shock_dmg_scale", "50", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_dmgball_dmg_Scale_min( "sk_nihi_vs_dmgball_dmg_Scale_min", "1.0", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_dmgball_dmg_Scale_max( "sk_nihi_vs_dmgball_dmg_Scale_max", "1.5", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_ballz_pushforward_dist( "sk_nihi_vs_ballz_pushforward_dist", "15", 0 );
ConVar sk_nihi_vs_impact_max_rad( "sk_nihi_vs_impact_max_rad", "100.0", 0 );
ConVar sk_nihi_vs_impact_factor_per_dmg( "sk_nihi_vs_impact_factor_per_dmg", "0.1", 0 );
ConVar sk_nihi_vs_impact_factor_max_single( "sk_nihi_vs_impact_factor_max_single", "1.32", 0 );
ConVar sk_nihi_vs_impact_factor_gluon_mul( "sk_nihi_vs_impact_factor_gluon_mul", "1.0", 0 );
ConVar sk_nihi_vs_impact_recovery_rate( "sk_nihi_vs_impact_recovery_rate", "1.0", 0 );
ConVar sk_nihi_vs_dmgball_release_delay( "sk_nihi_vs_dmgball_release_delay", "0.05", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_dmgball_prediction_time( "sk_nihi_vs_dmgball_prediction_time", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_dmgball_spawn_spread_rad( "sk_nihi_vs_dmgball_spawn_spread_rad", "100", FCVAR_GAMEDLL );
ConVar sk_nihi_vs_dmgball_velocity_time( "sk_nihi_vs_dmgball_velocity_time", "0.1", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_tracking_rad( "sk_nihi_ff_tracking_rad", "50", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_tracking_speed( "sk_nihi_ff_tracking_speed", "0.1", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_tracking_time( "sk_nihi_ff_tracking_time", "6.2", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_chargeup_delay( "sk_nihi_ff_chargeup_delay", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_chargeup_delay_2( "sk_nihi_ff_chargeup_delay_2", "0.9", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_damagebeam_delay( "sk_nihi_ff_damagebeam_delay", "6", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_damagebeam_ttl( "sk_nihi_ff_damagebeam_ttl", "2", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_damagebeam_speed( "sk_nihi_ff_damagebeam_speed", "5000", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_damagebeam_rad( "sk_nihi_ff_damagebeam_rad", "128", FCVAR_GAMEDLL );
ConVar sk_nihi_ff_damagebeam_dmg( "sk_nihi_ff_damagebeam_dmg", "0.5", FCVAR_GAMEDLL );
ConVar sk_nihi_p1_ballz_wt( "dev_nihi_wtp1_ballz", "300", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_ballz_cd( "sk_nihi_p1_ballz_cd", "15", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_ballz_cnt( "sk_nihi_p1_ballz_cnt", "3", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_zap_wt( "sk_nihi_p1_zap_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_zap_cd( "sk_nihi_p1_zap_cd", "40", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_zap_cnt( "sk_nihi_p1_zap_cnt", "1", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_mortar_wt( "sk_nihi_p1_mortar_wt", "400", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_mortar_cd( "sk_nihi_p1_mortar_cd", "20", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_mortar_cnt( "sk_nihi_p1_mortar_cnt", "3", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_summon_wt( "sk_nihi_p1_summon_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, "500 " );
ConVar sk_nihi_p1_summon_wt2( "sk_nihi_p1_summon_wt2", "50", FCVAR_GAMEDLL|FCVAR_CHEAT, "500 " );
ConVar sk_nihi_p1_summon_cd_min( "sk_nihi_p1_summon_cd_min", "20", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_summon_cd( "sk_nihi_p1_summon_cd", "25", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_summon_cnt( "sk_nihi_p1_summon_cnt", "2", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_shockwave_wt( "sk_nihi_p1_shockwave_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_shockwave_cd( "sk_nihi_p1_shockwave_cd", "10", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_shockwave_cnt( "sk_nihi_p1_shockwave_cnt", "2", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_healing_wt( "sk_nihi_p1_healing_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_healing_cd_min( "sk_nihi_p1_healing_cd_min", "10", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_vs_wt( "sk_nihi_p1_vs_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_vs_cd_min( "sk_nihi_p1_vs_cd_min", "30", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_vs_cd( "sk_nihi_p1_vs_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_vs_cnt( "sk_nihi_p1_vs_cnt", "1", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_tk_wt( "sk_nihi_p1_tk_wt", "250", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_tk_cd( "sk_nihi_p1_tk_cd", "30", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_tk_cnt( "sk_nihi_p1_tk_cnt", "2", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_tp_wt( "sk_nihi_p1_tp_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_tp_cd( "sk_nihi_p1_tp_cd", "30", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_tp_cnt( "sk_nihi_p1_tp_cnt", "3", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_camp_wt( "sk_nihi_p1_camp_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_camp_cd_min( "sk_nihi_p1_camp_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_camp_cd( "sk_nihi_p1_camp_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p1_camp_cnt( "sk_nihi_p1_camp_cnt", "1", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_ballz_wt( "dev_nihi_wtp2_ballz", "400", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_ballz_cd( "sk_nihi_p2_ballz_cd", "30", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_ballz_cnt( "sk_nihi_p2_ballz_cnt", "4", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_zap_wt( "sk_nihi_p2_zap_wt", "300", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_zap_cd( "sk_nihi_p2_zap_cd", "20", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_zap_cnt( "sk_nihi_p2_zap_cnt", "2", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_mortar_wt( "sk_nihi_p2_mortar_wt", "500", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_mortar_cd( "sk_nihi_p2_mortar_cd", "40", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_mortar_cd_min( "sk_nihi_p2_mortar_cd_min", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_mortar_cnt( "sk_nihi_p2_mortar_cnt", "3", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_summon_wt( "sk_nihi_p2_summon_wt", "400", FCVAR_GAMEDLL|FCVAR_CHEAT, "400 " );
ConVar sk_nihi_p2_summon_cd( "sk_nihi_p2_summon_cd", "25", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_summon_cd_min( "sk_nihi_p2_summon_cd_min", "20", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_summon_cnt( "sk_nihi_p2_summon_cnt", "1", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_shockwave_wt( "sk_nihi_p2_shockwave_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_shockwave_cd( "sk_nihi_p2_shockwave_cd", "30", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_shockwave_cnt( "sk_nihi_p2_shockwave_cnt", "2", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_healing_wt( "sk_nihi_p2_healing_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_healing_cd_min( "sk_nihi_p2_healing_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_healing_cd( "sk_nihi_p2_healing_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_healing_cnt( "sk_nihi_p2_healing_cnt", "1", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_vs_wt( "sk_nihi_p2_vs_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_vs_cd_min( "sk_nihi_p2_vs_cd_min", "20", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_vs_cd( "sk_nihi_p2_vs_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_vs_cnt( "sk_nihi_p2_vs_cnt", "1", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_tk_wt( "sk_nihi_p2_tk_wt", "400", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_tk_cd( "sk_nihi_p2_tk_cd", "30", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_tk_cnt( "sk_nihi_p2_tk_cnt", "1", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_tp_wt( "sk_nihi_p2_tp_wt", "300", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_tp_cd( "sk_nihi_p2_tp_cd", "25", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_tp_cnt( "sk_nihi_p2_tp_cnt", "2", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_camp_wt( "sk_nihi_p2_camp_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_camp_cd_min( "sk_nihi_p2_camp_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_camp_cd( "sk_nihi_p2_camp_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_camp_cnt( "sk_nihi_p2_camp_cnt", "1", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_bswipe_wt( "sk_nihi_p2_bswipe_wt", "300", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_bswipe_cd_min( "sk_nihi_p2_bswipe_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_bswipe_cd( "sk_nihi_p2_bswipe_cd", "20", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p2_bswipe_cnt( "sk_nihi_p2_bswipe_cnt", "2", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_ballz_wt( "sk_nihi_p3_ballz_wt", "400", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_ballz_cd( "sk_nihi_p3_ballz_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_ballz_cd_min( "sk_nihi_p3_ballz_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_ballz_cnt( "sk_nihi_p3_ballz_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_zap_wt( "sk_nihi_p3_zap_wt", "400", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_zap_cd( "sk_nihi_p3_zap_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_zap_cd_min( "sk_nihi_p3_zap_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_zap_cnt( "sk_nihi_p3_zap_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_mortar_wt( "sk_nihi_p3_mortar_wt", "2000", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_mortar_cd( "sk_nihi_p3_mortar_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_mortar_cd_min( "sk_nihi_p3_mortar_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_mortar_cnt( "sk_nihi_p3_mortar_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_summon_wt( "sk_nihi_p3_summon_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, "400 " );
ConVar sk_nihi_p3_summon_cd( "sk_nihi_p3_summon_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_summon_cnt( "sk_nihi_p3_summon_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_shockwave_wt( "sk_nihi_p3_shockwave_wt", "2000", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_shockwave_cd_min( "sk_nihi_p3_shockwave_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_shockwave_cd( "sk_nihi_p3_shockwave_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_shockwave_cnt( "sk_nihi_p3_shockwave_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_healing_wt( "sk_nihi_p3_healing_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_vs_wt( "sk_nihi_p3_vs_wt", "320", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_vs_cd_min( "sk_nihi_p3_vs_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_vs_cd( "sk_nihi_p3_vs_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_vs_cnt( "sk_nihi_p3_vs_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_tk_wt( "sk_nihi_p3_tk_wt", "1000", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_tk_cd_min( "sk_nihi_p3_tk_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_tk_cd( "sk_nihi_p3_tk_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_tk_cnt( "sk_nihi_p3_tk_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_tp_wt( "sk_nihi_p3_tp_wt", "1400", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_tp_cd_min( "sk_nihi_p3_tp_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_tp_cd( "sk_nihi_p3_tp_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_tp_cnt( "sk_nihi_p3_tp_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_camp_wt( "sk_nihi_p3_camp_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_camp_cd_min( "sk_nihi_p3_camp_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_camp_cd( "sk_nihi_p3_camp_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_camp_cnt( "sk_nihi_p3_camp_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_barriers_min_cd( "sk_nihi_p3_barriers_min_cd", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_bswipe_wt( "sk_nihi_p3_bswipe_wt", "300", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_bswipe_cd_min( "sk_nihi_p3_bswipe_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_bswipe_cd( "sk_nihi_p3_bswipe_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p3_bswipe_cnt( "sk_nihi_p3_bswipe_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_ballz_wt( "dev_nihi_wtp3_ballz", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_ballz_cd_min( "sk_nihi_p4_ballz_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_ballz_cd( "sk_nihi_p4_ballz_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_ballz_cnt( "sk_nihi_p4_ballz_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_zap_wt( "sk_nihi_p4_zap_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_zap_cd_min( "sk_nihi_p4_zap_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_zap_cd( "sk_nihi_p4_zap_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_zap_cnt( "sk_nihi_p4_zap_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_mortar_wt( "sk_nihi_p4_mortar_wt", "00", FCVAR_GAMEDLL|FCVAR_CHEAT, "700 " );
ConVar sk_nihi_p4_mortar_cd_min( "sk_nihi_p4_mortar_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_mortar_cd( "sk_nihi_p4_mortar_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_mortar_cnt( "sk_nihi_p4_mortar_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_summon_wt( "sk_nihi_p4_summon_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, "400 " );
ConVar sk_nihi_p4_summon_cd( "sk_nihi_p4_summon_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_summon_cnt( "sk_nihi_p4_summon_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_shockwave_wt( "sk_nihi_p4_shockwave_wt", "400", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_shockwave_cd_min( "sk_nihi_p4_shockwave_cd_min", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_shockwave_cd( "sk_nihi_p4_shockwave_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_shockwave_cnt( "sk_nihi_p4_shockwave_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_healing_wt( "sk_nihi_p4_healing_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_vs_wt( "sk_nihi_p4_vs_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_vs_cd_min( "sk_nihi_p4_vs_cd_min", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_vs_cd( "sk_nihi_p4_vs_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_vs_cnt( "sk_nihi_p4_vs_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_tk_wt( "sk_nihi_p4_tk_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_tk_cd_min( "sk_nihi_p4_tk_cd_min", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_tk_cd( "sk_nihi_p4_tk_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_tk_cnt( "sk_nihi_p4_tk_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_tp_wt( "sk_nihi_p4_tp_wt", "600", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_tp_cd_min( "sk_nihi_p4_tp_cd_min", "8", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_tp_cd( "sk_nihi_p4_tp_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_tp_cnt( "sk_nihi_p4_tp_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_camp_wt( "sk_nihi_p4_camp_wt", "1000", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_camp_cd_min( "sk_nihi_p4_camp_cd_min", "7", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_camp_cd( "sk_nihi_p4_camp_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_camp_cnt( "sk_nihi_p4_camp_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_barriers_min_cd( "sk_nihi_p4_barriers_min_cd", "5", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_bswipe_wt( "sk_nihi_p4_bswipe_wt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_bswipe_cd_min( "sk_nihi_p4_bswipe_cd_min", "8", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_bswipe_cd( "sk_nihi_p4_bswipe_cd", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );
ConVar sk_nihi_p4_bswipe_cnt( "sk_nihi_p4_bswipe_cnt", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, " " );

Vector g_tempVectorRef = vec3_origin;

//-----------------------------------------------------------------------------
CNPC_Nihilanth::CNPC_Nihilanth() :
	m_pPhysicsMotionController( NULL ),
	m_bTelekinesisActive( false ),
	m_fTelekinesisMinMass( 256.0f ),
	m_flTelekinesisThrowImpulse( 2560.0f ),
	m_flTelekinesisPhysicsDamageScale( 0.25f ),
	m_flTelekinesisPhysicsDamageLimit( 50.0f ),
	m_flNextPossibleHealingRequestTime( 0.0f ),
	m_flLastHealingRequestTime( 0.0f ),
	m_bIsXenShieldDestoyed( false )
{
	m_bHealing = false;
	m_fHealTime = 0.0f;
	m_fHealDefendersTime = 0.0f;
	m_bFirstHealInPhase2 = false;
	m_nLightningSprite = -1;
	m_nextZapAttackTime = 0.0f;
	m_ZapAccuracy = 0.0f;
	m_nZapType = -1;
	m_bNeedDamageThresholdEvent = false;
	m_fDamageThreshold = 0.0f;
	m_bGodMode = false;

#ifdef _MSC_VER
	myParams.distToEnemy = -1.0f;
#endif
	myParams.zone = 0;
	myParams.lastsched = 0;
	myParams.hpLostTracker = 0.0f;
	myParams.lastHpLostTime = 0.0f;
	m_tNHState = NH_STATE_IDLE;
	myParams.Reset();

	m_pLightL = NULL;
	m_pLightR = NULL;
	memset( m_arrBeamIndex, -1, sizeof( m_arrBeamIndex ) );

	m_bCanUseVortexShield = true;
	m_bVortexSpawned = false;
	m_bFirstShockwave = true;
	m_bCanMortar2 = true;
	m_bCanMortar3 = true;
	m_bCanMortar = true;
	m_pRockBarrier1 = NULL;
	m_pRockBarrier2 = NULL;
	m_flNextPossibleHealingRequestTime = 0.0f;
	m_bIsXenShieldDestoyed = false;
	m_bForceIdle = false;
}

//-----------------------------------------------------------------------------
float CNPC_Nihilanth::MaxYawSpeed( void )
{
	return 15.0f;
}

int CNPC_Nihilanth::RangeAttack1Conditions( float flDot, float flDist )
{
	return COND_CAN_RANGE_ATTACK1;
}

void CNPC_Nihilanth::InputOnSpawnedMinionDead( inputdata_t &inputdata )
{
	m_SummonData.m_nSummonQueued--;
}

void CNPC_Nihilanth::OnPsychokinesisObjectLaunched( CBaseEntity *pObject, bool bSummoned )
{
}

IMotionEvent::simresult_e CNPC_Nihilanth::Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular )
{
	if ( !pObject )
		return SIM_NOTHING;

	linear.Init();
	angular.Init();

	linear.z += 600.0f;
	linear.z += m_bTelekinesisActive ? 0.0f : m_fTelekinesisMinMass;

	Vector vecVelocity;
	pObject->GetVelocity( &vecVelocity, NULL );
	linear.z -= vecVelocity.z;

	return SIM_GLOBAL_ACCELERATION;
}

void CNPC_Nihilanth::InputNotifyXenShieldIsDestroyed( inputdata_t &inputdata )
{
	m_bIsXenShieldDestoyed = true;
}

void CNPC_Nihilanth::InputSetGodMode( inputdata_t &inputdata )
{
	m_bGodMode = inputdata.value.Int() > 0;
}

void CNPC_Nihilanth::InputEnableForcedIDLE( inputdata_t &inputdata )
{
	ClearCondition( COND_NIHI_BREAK_FORCED_IDLE );
	m_bForceIdle = true;
}

void CNPC_Nihilanth::InputDisableForcedIDLE( inputdata_t &inputdata )
{
	SetCondition( COND_NIHI_BREAK_FORCED_IDLE );
	m_bForceIdle = false;
}

void CNPC_Nihilanth::InputSetDamageThresholdPercent( inputdata_t &inputdata )
{
	m_fDamageThreshold = GetMaxHealth() * inputdata.value.Float();
	m_bNeedDamageThresholdEvent = true;
}

void CNPC_Nihilanth::InputSetDamageThreshold( inputdata_t &inputdata )
{
	m_fDamageThreshold = inputdata.value.Float();
	m_bNeedDamageThresholdEvent = true;
}

BEGIN_DATADESC( CNPC_Nihilanth )
	DEFINE_EMBEDDED( m_AttackPsychokinesis ),
	DEFINE_EMBEDDED( m_AttackBlastRain ),
	DEFINE_FIELD( m_flNextPossibleHealingRequestTime, FIELD_TIME ),
	DEFINE_FIELD( m_bIsXenShieldDestoyed, FIELD_BOOLEAN ),
	DEFINE_PHYSPTR( m_pPhysicsMotionController ),
	DEFINE_UTLVECTOR( m_selectedTelekinesisObjectsList, FIELD_EHANDLE ),
	DEFINE_FIELD( m_nLightningSprite, FIELD_INTEGER ),
	DEFINE_FIELD( m_nextZapAttackTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_ZapAccuracy, FIELD_FLOAT ),
	DEFINE_FIELD( m_nZapType, FIELD_INTEGER ),
	DEFINE_FIELD( m_vecBeamSwipe_EndOffset, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecBeamSwipe_Velocity, FIELD_VECTOR ),
	DEFINE_FIELD( m_bCanUseVortexShield, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bVortexSpawned, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bFirstShockwave, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bHealing, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fHealTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_fHealDefendersTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_bFirstHealInPhase2, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bNeedDamageThresholdEvent, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fDamageThreshold, FIELD_FLOAT ),
	DEFINE_FIELD( m_pShield, FIELD_CLASSPTR ),
	DEFINE_FIELD( m_bGodMode, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bForceIdle, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_tNHState, FIELD_INTEGER, "m_tNHState" ),
	DEFINE_FIELD( myParams.distToEnemy, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.zone, FIELD_INTEGER ),
	DEFINE_FIELD( myParams.lastsched, FIELD_INTEGER ),
	DEFINE_FIELD( myParams.bLatScheduleWasRelief, FIELD_BOOLEAN ),
	DEFINE_FIELD( myParams.hpLostTracker, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.lastHpLostTime, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.shieldDmgTracker, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.lastShieldDmgTime, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.playerCampingMeter, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.bPlayerInHealingPool, FIELD_BOOLEAN ),
	DEFINE_FIELD( myParams.playerHealingTime, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.bPlayerDamaged, FIELD_BOOLEAN ),
	DEFINE_FIELD( myParams.lastPlayerDmgTime, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.lastPlayerHP, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.nextFlinchTime, FIELD_FLOAT ),
	DEFINE_ARRAY( myParams.arrAtksBlocked, FIELD_INTEGER, NIHI_WT_COUNT ),
	DEFINE_ARRAY( myParams._debug_AIP, FIELD_INTEGER, NIHI_WT_COUNT ),
	DEFINE_ARRAY( myParams.arrAtksPRobBuff, FIELD_INTEGER, NIHI_WT_COUNT ),
	DEFINE_FIELD( m_pLightL, FIELD_CLASSPTR ),
	DEFINE_FIELD( m_pLightR, FIELD_CLASSPTR ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "InputSetDamageThreshold", InputSetDamageThreshold ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "InputSetDamageThresholdPercent", InputSetDamageThresholdPercent ),
	DEFINE_OUTPUT( m_OnDamageThreshold, "OnDamageThreshold" ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "InputChangeInternalState", InputChangeInternalState ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputOnPhaseEnd", InputOnPhaseEnd ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputOnSpawnedMinionDead", InputOnSpawnedMinionDead ),
	DEFINE_INPUTFUNC( FIELD_STRING, "InputRegisterPylon", InputRegisterPylon ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetGodMode", InputSetGodMode ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputEnableForcedIDLE", InputEnableForcedIDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputDisableForcedIDLE", InputDisableForcedIDLE ),
	DEFINE_INPUTFUNC( FIELD_STRING, "InputSetRockBarrier1", InputSetRockBarrier1 ),
	DEFINE_INPUTFUNC( FIELD_STRING, "InputSetRockBarrier2", InputSetRockBarrier2 ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputPlayerHealingPoolEnter", InputPlayerHealingPoolEnter ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputPlayerHealingPoolExit", InputPlayerHealingPoolExit ),
	DEFINE_INPUTFUNC( FIELD_VOID, "NotifyXenShieldIsDestroyed", InputNotifyXenShieldIsDestroyed ),
	DEFINE_OUTPUT( m_OnFirstShockWave, "OnFirstShockWave" ),
	DEFINE_OUTPUT( m_OnMortarPhasee3, "OnMortarPhasee3" ),
	DEFINE_OUTPUT( m_OnPhase2Enter, "OnPhase2Enter" ),
	DEFINE_OUTPUT( m_OnPhase3Enter, "OnPhase3Enter" ),
	DEFINE_OUTPUT( m_OnPhase4Enter, "OnPhase4Enter" ),
	DEFINE_OUTPUT( m_OnBarrierRequest, "OnBarrierRequest" ),
	DEFINE_OUTPUT( m_OnEverythingMustPerish, "OnEverythingMustPerish" ),
END_DATADESC()

//-----------------------------------------------------------------------------
// Schedules
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( npc_nihilanth, CNPC_Nihilanth )

	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_SHOCKWAVE )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_SHOCKWAVE_DUMMY )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE_DUMMY )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE_2 )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_SUMMON_ENTER )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_SUMMON_LOOP )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_SUMMON_END )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_VORTEX_SHIELD )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_TELE_PROP_ENTER )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_TELE_PROP_LOOP )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_TELE_PROP_END )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_DROP_MOON )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_TELEKENESIS )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_PSYCHOKINESIS )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_BALLZ )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_BALLZ_P2 )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_BALLZ_P3 )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_BALLZ_OUT )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_ZAP )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_ZAP_P2 )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_FINAL_FLASH )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ATTACK_BEAM_SWIPE )
	DECLARE_ACTIVITY( ACT_NIHILANTH_HEAL )
	DECLARE_ACTIVITY( ACT_NIHILANTH_HEAL_ENTER )
	DECLARE_ACTIVITY( ACT_NIHILANTH_HEAL_END )
	DECLARE_ACTIVITY( ACT_NIHILANTH_HEAL_INTERRUPT )
	DECLARE_ACTIVITY( ACT_IDLE_SWITCH )
	DECLARE_ACTIVITY( ACT_NIHILANTH_ANGER )
	DECLARE_ACTIVITY( ACT_NIHILANTH_FLINCH_BIG )
	DECLARE_ACTIVITY( ACT_NIHILANTH_SCARED )
	DECLARE_ACTIVITY( ACT_NIHILANTH_FLINCH_LIGHT )
	DECLARE_ACTIVITY( ACT_AGONY_START )
	DECLARE_ACTIVITY( ACT_AGONY )
	DECLARE_ACTIVITY( ACT_NIHILANTH_TAUNT )
	DECLARE_ACTIVITY( ACT_NIHILANTH_LAUGH )
	DECLARE_ACTIVITY( ACT_NIHILANTH_SCARED_FAST1 )
	DECLARE_ACTIVITY( ACT_NIHILANTH_SCARED_FAST2 )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_SHOCKWAVE_A )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_SHOCKWAVE_B )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_SHOCKWAVE_C )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_SHOCKWAVE_P3_A )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_SHOCKWAVE_P3_B )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_SHOCKWAVE_P3_C )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_MORTAR_SIMPLE )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_MORTAR_SIMPLE_2 )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_SUMMON )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_VORTEX_SHIELD )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_TELE_PROP )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_DROP_MOON )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_TELEKENESIS_BEGIN )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_TELEKENESIS_END )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BALLZ )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BALLZ_P2_0 )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BALLZ_P2_1 )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BALLZ_P2_2 )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BALLZ_P2_3 )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BALLZ_P2_4 )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BALLZ_P3 )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BALLZ_OUT )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_ZAP_START )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_ZAP_END )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_ZAP_P2_START )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_ZAP_P2_END )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_ZAP_P3_START )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_ZAP_P3_END )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BEAM_SWIPE_START )
	DECLARE_ANIMEVENT( AE_NIHILANTH_ATTACK_BEAM_SWIPE_END )
	DECLARE_ANIMEVENT( AE_NIHILANTH_DRAW_HEALTH )
	DECLARE_ANIMEVENT( AE_NIHILANTH_BARRIER_REQUEST )
	DECLARE_ANIMEVENT( AE_NIHILANTH_LIGHT_ON )
	DECLARE_ANIMEVENT( AE_NIHILANTH_LIGHT_OFF )

	DECLARE_CONDITION( COND_NIHILANTH_PYLON_KILLED )
	DECLARE_CONDITION( COND_NIHI_ZONE_CHANGED )
	DECLARE_CONDITION( COND_ATK_AVAILABLE )
	DECLARE_CONDITION( COND_ATK_BALLZ )
	DECLARE_CONDITION( COND_ATK_ZAP )
	DECLARE_CONDITION( COND_ATK_MORTAR )
	DECLARE_CONDITION( COND_ATK_SUMMON )
	DECLARE_CONDITION( COND_ATK_SHOCKWAVE )
	DECLARE_CONDITION( COND_ATK_HEALING )
	DECLARE_CONDITION( COND_ATK_VORTEX_SHIELD )
	DECLARE_CONDITION( COND_ATK_VORTEX_SHIELD_URGENT )
	DECLARE_CONDITION( COND_ATK_TELEKENESIS )
	DECLARE_CONDITION( COND_ATK_TELEPORT_PROPS )
	DECLARE_CONDITION( COND_ATK_CAMPING_COUNTER )
	DECLARE_CONDITION( COND_ATK_BEAMSWIPE )
	DECLARE_CONDITION( COND_SHIELD_DAMAGED_LIGHT )
	DECLARE_CONDITION( COND_SHIELD_DAMAGED_HEAVY )
	DECLARE_CONDITION( COND_NIHI_INTERRUPT_NEED_HEAL_URGENT )
	DECLARE_CONDITION( COND_NIHI_INTERRUPT_STATE_CHANGED )
	DECLARE_CONDITION( COND_NIHI_INTERRUPT_HEAVY_DAMAGE )
	DECLARE_CONDITION( COND_NIHI_P3_READY_FOR_NEXT_ATTACK )
	DECLARE_CONDITION( COND_NIHI_TAUNT )
	DECLARE_CONDITION( COND_NIHI_BREAK_FORCED_IDLE )
	DECLARE_TASK( TASK_NIHILANTH_ZAP_P1_START )
	DECLARE_TASK( TASK_NIHILANTH_ZAP_P1_END )
	DECLARE_TASK( TASK_NIHILANTH_ZAP_P2_START )
	DECLARE_TASK( TASK_NIHILANTH_ZAP_P2_END )
	DECLARE_TASK( TASK_NIHILANTH_ZAP_FF_START )
	DECLARE_TASK( TASK_NIHILANTH_ZAP_FF_END )
	DECLARE_TASK( TASK_NIHILANTH_BEAM_SWIPE_START )
	DECLARE_TASK( TASK_NIHILANTH_BEAM_SWIPE_END )
	DECLARE_TASK( TASK_NIHILANTH_HEALING_FIND_DICKS )
	DECLARE_TASK( TASK_NIHILANTH_HEALING_EXECUTE )
	DECLARE_TASK( TASK_NIHILANTH_HEALING_END )
	DECLARE_TASK( TASK_NIHILANTH_VORTEX_SHIELD_CREATE )
	DECLARE_TASK( TASK_NIHILANTH_SUMMON )
	DECLARE_TASK( TASK_NIHILANTH_SUMMON_ONLY_GATHER )
	DECLARE_TASK( TASK_NIHILANTH_TELE_PROP )
	DECLARE_TASK( TASK_NIHILANTH_WAIT_TILL_DEATHS_EMBRACE )
	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_RELIEF_ANGER,

		"   Tasks"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_ANGER"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_RELIEF_FLINCH,

		"   Tasks"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_FLINCH_BIG"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_RELIEF_SCARED,

		"   Tasks"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_SCARED"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_RELIEF_QUICK_BREAK1,

		"   Tasks"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_SCARED_FAST1"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_P3_READY_FOR_NEXT_ATTACK"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_RELIEF_QUICK_BREAK2,

		"   Tasks"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_SCARED_FAST2"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_P3_READY_FOR_NEXT_ATTACK"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_RELIEF_TAUNT,

		"   Tasks"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_TAUNT"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_RELIEF_LAUGH,

		"   Tasks"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_LAUGH"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_ENERGY_BALL_ATTACK,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_BALLZ"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P2,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_BALLZ_P2"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P3,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_BALLZ_P3"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_BALLZ_OUT,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_BALLZ_OUT"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_ZAP,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE_FACE_ENEMY\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_ZAP"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_ZAP_P2,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_ZAP_P2"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_FINAL_FLASH,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_NIHILANTH_ZAP_FF_START\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_FINAL_FLASH"
		"       TASK_NIHILANTH_ZAP_FF_END\t\t\t\t\t0"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_FINAL_FLASH_WAIT,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_NIHILANTH_ZAP_FF_START\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_FINAL_FLASH"
		"       TASK_NIHILANTH_ZAP_FF_END\t\t\t\t\t0"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_BEAM_SWIPE,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_NIHILANTH_BEAM_SWIPE_START\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_BEAM_SWIPE"
		"       TASK_NIHILANTH_BEAM_SWIPE_END\t\t\t\t\t0"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_BEAM_SWIPE_WAIT,

		"   Tasks"
		"       TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_NIHILANTH_BEAM_SWIPE_START\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_BEAM_SWIPE"
		"       TASK_NIHILANTH_BEAM_SWIPE_END\t\t\t\t\t0"
		"       TASK_FACE_ENEMY\t\t\t\t\t\t\t\t0"
		"       TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ANGER"
		"   Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_SHOCKWAVE_ATTACK,

		"    Tasks"
		"\t\tTASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"\t\tTASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_SHOCKWAVE_DUMMY"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_SHOCKWAVE_ATTACK_WAIT,

		"    Tasks"
		"\t\tTASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"\t\tTASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_SHOCKWAVE"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_MORTAR_SIMPLE,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_MORTAR_SIMPLE_NOWAIT,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE_DUMMY"
		"\t\tTASK_WAIT\t\t\t\t\t\t\t\t\t1"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_MORTAR_SIMPLE_WAIT,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE_DUMMY"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_MORTAR_SIMPLE_2,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_MORTAR_SIMPLE_2"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_TELE_PROP,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_TELE_PROP_ENTER"
		"        TASK_NIHILANTH_TELE_PROP\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_TELE_PROP_END"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_TELE_PROP_QUICK,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_NIHILANTH_TELE_PROP\t\t\t\t\t0"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_TELEKINESIS,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_TELEKENESIS"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_VORTEX_SHIELD,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_NIHILANTH_VORTEX_SHIELD_CREATE\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_VORTEX_SHIELD"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_DROP_MOON,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_DROP_MOON"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_DRAW_HEALTH,

		"    Tasks"
		"        TASK_SET_FAIL_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_NIHILANTH_DRAW_HEALTH_INTERRUPT"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_HEAL_ENTER"
		"        TASK_NIHILANTH_HEALING_EXECUTE\t\t\t\t0"
		"        TASK_NIHILANTH_HEALING_END\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_HEAL_END"
		"    Interrupts"
		"       COND_NIHILANTH_PYLON_KILLED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_DRAW_HEALTH_INTERRUPT,

		"    Tasks"
		"        TASK_NIHILANTH_HEALING_END\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_HEAL_INTERRUPT"
		"    Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_SUMMON,

		"    Tasks"
		"        TASK_TARGET_PLAYER\t\t\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_SUMMON_ENTER"
		"        TASK_NIHILANTH_SUMMON\t\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_NIHILANTH_ATTACK_SUMMON_END"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
		"\t\tCOND_NIHI_INTERRUPT_NEED_HEAL_URGENT"
		"\t\tCOND_NIHI_INTERRUPT_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_SUMMON_AND_HEAL,

		"    Tasks"
		"        TASK_NIHILANTH_SUMMON_ONLY_GATHER\t\t\t0"
		"\t\tTASK_SET_SCHEDULE\t\t\t\t\t\t\tSCHEDULE:SCHED_NIHILANTH_DRAW_HEALTH"
		"       TASK_SET_FAIL_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_NIHILANTH_DRAW_HEALTH"
		"    Interrupts"
		"\t\tCOND_NIHI_INTERRUPT_STATE_CHANGED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_AGONY,

		"\tTasks"
		"\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t\t0.25"
		"\t\tTASK_PLAY_SEQUENCE\t\t\t\t\t\t\t\tACTIVITY:ACT_AGONY_START"
		"\t\tTASK_PLAY_SEQUENCE\t\t\t\t\t\t\t\tACTIVITY:ACT_AGONY"
		"\t\tTASK_WAIT_INDEFINITE\t\t\t\t\t\t\t0"
		"\tInterrupts"
		"\t\tCOND_NO_CUSTOM_INTERRUPTS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_NIHILANTH_FORCED_IDLE,

		"\tTasks"
		"        TASK_NIHILANTH_HEALING_END\t\t\t\t\t0"
		"        TASK_PLAY_SEQUENCE\t\t\t\t\t\t\tACTIVITY:ACT_IDLE"
		"\t\t TASK_WAIT_INDEFINITE\t\t\t\t\t\t0"
		"\tInterrupts"
		"\t\tCOND_NIHI_BREAK_FORCED_IDLE"
	)

AI_END_CUSTOM_NPC()

IMPLEMENT_SERVERCLASS_ST( CNPC_Nihilanth, DT_NPC_Nihilanth )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( npc_nihilanth, CNPC_Nihilanth );
LINK_ENTITY_TO_CLASS( info_nihilanth_summon, CInfoNihilanthSummon );

BEGIN_DATADESC( CInfoNihilanthSummon )
END_DATADESC()

void CNPC_Nihilanth::InputPlayerHealingPoolExit( inputdata_t &inputdata )
{
	DevMsg( "CNPC_Nihilanth::InputPlayerHealingPoolExit Called \n" );
	myParams.bPlayerInHealingPool = false;
	myParams.playerHealingTime = gpGlobals->curtime;
}

void CNPC_Nihilanth::InputPlayerHealingPoolEnter( inputdata_t &inputdata )
{
	DevMsg( "CNPC_Nihilanth::InputPlayerHealingPoolEnter Called \n" );
	myParams.bPlayerInHealingPool = true;
	myParams.playerHealingTime = gpGlobals->curtime + sk_nihi_camp_player_heal_threshold.GetFloat();
}

bool CNPC_Nihilanth::FVisible( CBaseEntity *pEntity, int traceMask, CBaseEntity **ppBlocker )
{
	return BaseClass::FVisible( pEntity, traceMask, ppBlocker );
}

int CNPC_Nihilanth::OnTakeDamage_Dead( const CTakeDamageInfo &info )
{
	return BaseClass::OnTakeDamage_Dead( info );
}

void CNPC_Nihilanth::OnChangeActivity( Activity eNewActivity )
{
	BaseClass::OnChangeActivity( eNewActivity );
}

void CNPC_Nihilanth::BuildScheduleTestBits( void )
{
	BaseClass::BuildScheduleTestBits();
}

//-----------------------------------------------------------------------------
void CNPC_Nihilanth::Precache( void )
{
	PrecacheModel( "models/xenians/nihilanth.mdl" );
	PrecacheModel( "sprites/vortring1.vmt" );
	PrecacheScriptSound( "Nihilanth.PainLaugh" );
	PrecacheScriptSound( "Nihilanth.Pain" );
	PrecacheScriptSound( "Nihilanth.Die" );
	PrecacheScriptSound( "Nihilanth.FriendBeam" );
	PrecacheScriptSound( "Nihilanth.Attack" );
	PrecacheScriptSound( "Nihilanth.BallAttack" );
	PrecacheScriptSound( "Nihilanth.Recharge" );
	PrecacheParticleSystem( "nihilanth_beam" );
	PrecacheParticleSystem( "nihilanth_head_glow" );
	PrecacheParticleSystem( "nihilanth_hands_glow" );
	PrecacheParticleSystem( "nihilanth_shockwave" );
	PrecacheParticleSystem( "nihilanth_summon" );
	PrecacheParticleSystem( "nihilanth_headcrystal_hurt" );
	PrecacheParticleSystem( "blood_impact_nihilanth" );
	PrecacheModel( "models/props_xen/c4a4/nihilanth_shockwave_disc.mdl" );
	PrecacheParticleSystem( "nihilanth_attack_bullethell_zap" );
	m_nLightningSprite = PrecacheModel( "sprites/lgtning.vmt" );
	PrecacheParticleSystem( "vortigaunt_zap" );
	PrecacheParticleSystem( "vortigaunt_beam_charge" );
	PrecacheParticleSystem( "xen_portal" );
	PrecacheParticleSystem( "xen_portal_lines" );
	PrecacheScriptSound( "XenPortal.Sound" );
	UTIL_PrecacheOther( "nihilanth_energy_ball" );
	UTIL_PrecacheOther( "npc_headcrab" );
	UTIL_PrecacheOther( "npc_headcrab_baby" );
	UTIL_PrecacheOther( "npc_headcrab_fast" );
	UTIL_PrecacheOther( "npc_headcrab_poison" );
	UTIL_PrecacheOther( "npc_houndeye_suicide" );
	UTIL_PrecacheOther( "npc_houndeye_knockback" );
	UTIL_PrecacheOther( "npc_houndeye" );
	UTIL_PrecacheOther( "npc_zombie_hev" );
	UTIL_PrecacheOther( "npc_zombie_grunt" );
	UTIL_PrecacheOther( "npc_zombie_security" );
	UTIL_PrecacheOther( "npc_zombie_scientist" );
	UTIL_PrecacheOther( "npc_bullsquid" );
	UTIL_PrecacheOther( "npc_bullsquid_melee" );
	UTIL_PrecacheOther( "npc_xontroller" );
	UTIL_PrecacheOther( "npc_xen_grunt" );
	UTIL_PrecacheOther( "npc_alien_grunt_melee" );
	PrecacheModel( "models/props_office/office_chair.mdl" );
	PrecacheModel( "models/props_industrial/nitrogentank_xl.mdl" );
	PrecacheModel( "models/props_canteen/canteenbin.mdl" );
	PrecacheModel( "models/props_vehicles/jeep03.mdl" );
	PrecacheModel( "models/props_vehicles/forklift01_phys.mdl" );
	PrecacheModel( "models/props_vehicles/jeep01_phys.mdl" );
	PrecacheModel( "models/props_vehicles/hummer_phys.mdl" );
	PrecacheModel( "models/props_vehicles/abrams_phys.mdl" );
	PrecacheModel( "models/props_vehicles/lav_phys.mdl" );
	PrecacheModel( "models/props_industrial/shipping_crate_phys.mdl" );
	PrecacheModel( "models/props_xen/c4a4/nihilanth_teleprop_portal.mdl" );
	PrecacheParticleSystem( "controller_obj_lift" );
	PrecacheParticleSystem( "nihilanth_heal_beam" );
	PrecacheModel( "models/props_xen/c4a4/nihilanth_groundrocks_alley.mdl" );
	PrecacheModel( "models/props_xen/c4a4/nihilanth_groundrocks_circle.mdl" );

	BaseClass::Precache();
}

void CNPC_Nihilanth::PopulatePoseParameters( void )
{
	m_arrBeamIndex[0] = LookupAttachment( "Hand_L" );
	m_arrBeamIndex[1] = LookupAttachment( "Hand_R" );
	m_arrBeamIndex[2] = LookupAttachment( "Ball1" );
	m_arrBeamIndex[3] = LookupAttachment( "Ball1" );
	m_arrBeamIndex[4] = LookupAttachment( "Ball2" );
	m_arrBeamIndex[5] = LookupAttachment( "Ball3" );
	m_arrBeamIndex[6] = LookupAttachment( "Ball4" );
	m_arrBeamIndex[7] = LookupAttachment( "Ball5" );
	m_arrBeamIndex[8] = LookupAttachment( "attack1" );

	BaseClass::PopulatePoseParameters();
}

void CNPC_Nihilanth::Event_Dying( const CTakeDamageInfo &info )
{
	m_OnEverythingMustPerish.FireOutput( this, this );
	BaseClass::Event_Dying( info );
}

int CNPC_Nihilanth::TranslateSchedule( int scheduleType )
{
	return BaseClass::TranslateSchedule( scheduleType );
}

void CNPC_Nihilanth::InputSetRockBarrier1( inputdata_t &inputdata )
{
	if ( inputdata.value.String() && m_pRockBarrier1 )
	{
		UTIL_Remove( m_pRockBarrier1 );
		m_pRockBarrier1 = NULL;
		CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, inputdata.value.String() );
		m_pRockBarrier1 = dynamic_cast<CDynamicProp *>( pEntity );
	}
}

void CNPC_Nihilanth::InputSetRockBarrier2( inputdata_t &inputdata )
{
	if ( inputdata.value.String() && m_pRockBarrier1 )
	{
		UTIL_Remove( m_pRockBarrier1 );
		m_pRockBarrier1 = NULL;
		CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, inputdata.value.String() );
		m_pRockBarrier1 = dynamic_cast<CDynamicProp *>( pEntity );
	}
}

void CNPC_Nihilanth::InputRegisterPylon( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = NULL;
	bool bFound = false;
	while ( ( pEntity = gEntList.FindEntityByName( pEntity, inputdata.value.String() ) ) != NULL )
	{
		CNPC_NihilanthPylon *pPylon = dynamic_cast<CNPC_NihilanthPylon *>( pEntity );
		if ( pPylon )
		{
			RegisterPylon( pPylon );
			pPylon->RegisterNihi( this );
			bFound = true;
		}
	}

	if ( !bFound )
	{
		Warning( "NIHI - I/O RegisterPylon Called with wrong param" );
	}
}

void CNPC_Nihilanth::OnPsychokinesisObjectLifted( CBaseEntity *pObject, bool bSummoned )
{
	if ( bSummoned )
		return;

	CPsychokinesisProjectile *pProjectile = dynamic_cast<CPsychokinesisProjectile *>( CreateEntityByName( "misc_psychokinesis_projectile" ) );
	if ( pProjectile )
	{
		pProjectile->SetAbsOrigin( GetAbsOrigin() );
		pProjectile->SetAbsAngles( GetAbsAngles() );
		pProjectile->Precache();
		DispatchSpawn( pProjectile );
		pProjectile->Activate();
		pProjectile->SetTargetEntity( pObject );
	}
}

void CNPC_Nihilanth::OnHoleDamage( const CTakeDamageInfo &info )
{
	Msg( "CNPC_Nihilanth::OnHoleDamage - DMG = %f \n", info.GetDamage() );
	CTakeDamageInfo dmgInfo = info;
	TakeDamage( info );
}

int FunCompareVectors( const Vector *a, const Vector *b )
{
	return ( *a - g_tempVectorRef ).Length() > ( *b - g_tempVectorRef ).Length();
}

void CNPC_Nihilanth::TraceAttack( const CTakeDamageInfo &inputInfo, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	CTakeDamageInfo info = inputInfo;

	bool bSpecial = ( ptr->hitgroup & 0x1000 ) != 0;
	if ( bSpecial )
	{
		if ( info.GetDamageType() & ( DMG_BULLET | DMG_CLUB | DMG_BUCKSHOT ) )
		{
			g_pEffects->Sparks( ptr->endpos, 1, 64, &ptr->plane.normal );
		}

		info = CTakeDamageInfo( this, this, 0, 0 );
		ptr->hitgroup &= ~0x1000;
	}

	if ( m_tNHState == NH_STATE_PHASE4 )
	{
		if ( ptr->hitgroup != 10 )
		{
			info = CTakeDamageInfo( this, this, 0, 0 );
		}
		else
		{
			info = inputInfo;
			ptr->hitgroup = HITGROUP_GENERIC;
			DispatchParticleEffect( "nihilanth_headcrystal_hurt", info.GetDamagePosition(), vec3_angle );
		}
	}

	BaseClass::TraceAttack( info, vecDir, ptr, pAccumulator );
}

int CNPC_Nihilanth::OnTakeDamage_Dying( const CTakeDamageInfo &info )
{
	if ( m_tNHState == NH_STATE_PHASE1 )
	{
		m_iHealth = 200;
		return 0;
	}
	else if ( m_tNHState == NH_STATE_PHASE2 )
	{
		m_iHealth = 200;
		return 0;
	}
	else if ( m_tNHState == NH_STATE_PHASE3 )
	{
		m_iHealth = 200;
		return 0;
	}

	return BaseClass::OnTakeDamage_Dying( info );
}

CNPC_Nihilanth::~CNPC_Nihilanth()
{
}

void CNPC_Nihilanth::RegisterPylon( CNPC_NihilanthPylon *pPylon )
{
	m_listPylons.AddToTail( pPylon );
}


void CNPC_Nihilanth::Spawn( void )
{
	Precache();
	SetModel( "models/xenians/nihilanth.mdl" );

	BaseClass::Spawn();

	SetMoveType( MOVETYPE_FLY );
	SetSolid( SOLID_BBOX );
	SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
	SetSolidFlags( FSOLID_NOT_STANDABLE );
	SetAnimatedEveryTick( true );
	SetHullType( (Hull_t)14 );
	SetHullSizeNormal();

	float flScale = sk_nihi_collision_scale.GetFloat();
	UTIL_SetSize( this, Vector( -16 * flScale, -16 * flScale, -28 * flScale ), Vector( 16 * flScale, 16 * flScale, 38 * flScale ) );
	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );
	UTIL_SetOrigin( this, GetAbsOrigin() - Vector( 0, 0, 64 ) );

	m_iHealth = sk_nihi_hp_max.GetInt();
	m_iMaxHealth = sk_nihi_hp_max.GetInt();
	SetBloodColor( BLOOD_COLOR_YELLOW );
	AddFlag( FL_NPC );
	SetHintGroup( NULL_STRING );

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_FRIENDLY_DMG_IMMUNE );

	SetViewOffset( Vector( 0, 0, 300 ) );
	m_flFieldOfView = -1.0f;
	SetDistLook( FLT_MAX );

	NPCInit();

	m_takedamage = DAMAGE_YES;
	SetEnemy( UTIL_GetLocalPlayer() );
	GetMotor()->SetMoveInterval( 0.001f );

	m_pRockBarrier1 = dynamic_cast<CDynamicProp *>( CreateEntityByName( "prop_dynamic" ) );
	if ( m_pRockBarrier1 )
	{
		m_pRockBarrier1->KeyValue( "fademindist", "-1" );
		m_pRockBarrier1->KeyValue( "fademaxdist", "0" );
		m_pRockBarrier1->KeyValue( "fadescale", "1" );
		m_pRockBarrier1->KeyValue( "model", "models/props_xen/c4a4/nihilanth_groundrocks_alley.mdl" );
	}
	m_pRockBarrier1->SetAbsOrigin( GetAbsOrigin() - Vector( 0, 0, 1000 ) );
	m_pRockBarrier1->Precache();
	DispatchSpawn( m_pRockBarrier1 );
	m_pRockBarrier1->Activate();

	m_pRockBarrier2 = dynamic_cast<CDynamicProp *>( CreateEntityByName( "prop_dynamic" ) );
	if ( m_pRockBarrier2 )
	{
		m_pRockBarrier2->KeyValue( "fademindist", "-1" );
		m_pRockBarrier2->KeyValue( "fademaxdist", "0" );
		m_pRockBarrier2->KeyValue( "fadescale", "1" );
		m_pRockBarrier2->KeyValue( "model", "models/props_xen/c4a4/nihilanth_groundrocks_circle.mdl" );
	}
	m_pRockBarrier2->SetAbsOrigin( GetAbsOrigin() - Vector( 0, 0, 1000 ) );
	m_pRockBarrier2->Precache();
	DispatchSpawn( m_pRockBarrier2 );
	m_pRockBarrier2->Activate();

	SetupStateData();

	m_AttackPsychokinesis.SetParentCombatCharacter( this );
	m_AttackBlastRain.SetParentCombatCharacter( this );

	ClearCondition( COND_NIHI_BREAK_FORCED_IDLE );

	if ( !m_pLightL )
	{
		m_pLightL = (CNewLightPoint *)CreateEntityByName( "newlight_point" );
		m_pLightL->SetParent( this, m_arrBeamIndex[0] );
		m_pLightL->SetLocalOrigin( vec3_origin );
		m_pLightL->m_tLightType = 2;
		m_pLightL->m_tColor.SetR( 255 );
		m_pLightL->m_tColor.SetG( 255 );
		m_pLightL->m_tColor.SetB( 255 );
		m_pLightL->m_tColor.SetA( 255 );
		m_pLightL->m_fRange = 5000.0f;
		m_pLightL->m_fIntensity = 4000.0f;
		m_pLightL->m_bEnabled = false;
	}

	if ( !m_pLightR )
	{
		m_pLightR = (CNewLightPoint *)CreateEntityByName( "newlight_point" );
		m_pLightR->SetParent( this, m_arrBeamIndex[1] );
		m_pLightR->SetLocalOrigin( vec3_origin );
		m_pLightR->m_tLightType = 2;
		m_pLightR->m_tColor.SetR( 255 );
		m_pLightR->m_tColor.SetG( 255 );
		m_pLightR->m_tColor.SetB( 255 );
		m_pLightR->m_tColor.SetA( 255 );
		m_pLightR->m_fRange = 5000.0f;
		m_pLightR->m_fIntensity = 4000.0f;
		m_pLightR->m_bEnabled = false;
	}
}

inline void CNPC_Nihilanth::SummonClearData( void )
{
	m_SummonData.ResetAll();
}

#define NIHI_SUMMON_TYPE( name, air ) \
	type.fMultiPushDist = sk_nihi_summon_wave_##name##_multi_push_dist.GetFloat(); \
	type.bAir = air; \
	type.fRadMin = sk_nihi_summon_wave_##name##_rad_min.GetFloat(); \
	type.fRadMax = sk_nihi_summon_wave_##name##_rad_max.GetFloat(); \
	type.nMin = sk_nihi_summon_wave_##name##_min.GetInt(); \
	type.nMax = sk_nihi_summon_wave_##name##_max.GetInt(); \
	type.nPerNode = sk_nihi_summon_wave_##name##_per_node.GetFloat(); \
	m_SummonData.m_listSummonTypes.AddToTail( type );

void CNPC_Nihilanth::SetupSummonData( NIHILANT_STATE_T state )
{
	SummonClearData();

	switch ( state )
	{
	case NH_STATE_PHASE1:
	case NH_STATE_SUMMON:
		{
			SummonClearData();
			m_SummonData.m_nSummonMaxBeforeNextAttack = sk_nihi_summon_max_before_next_attack_p1.GetInt();
			m_SummonData.m_fSummonTimeDelayToIgnoreNPCCount = sk_nihi_summon_time_delay_to_ignore_npc_count_1.GetFloat();

			if ( sk_nihi_summon_mix_type.GetInt() == 1 )
			{
				NIHI_SUMMON_NPC_TYPE_t type;
				NIHI_SUMMON_NPC_CLASS_t npc;
				npc.fWeight = 100.0f;
				npc.iszClassname = MAKE_STRING( "npc_houndeye" );
				type.listClasses.AddToTail( npc );
				NIHI_SUMMON_TYPE( he1, false );
			}
			else
			{
				{
					NIHI_SUMMON_NPC_TYPE_t type;
					NIHI_SUMMON_NPC_CLASS_t npc;
					npc.fWeight = 100.0f;
					npc.iszClassname = MAKE_STRING( "npc_houndeye" );
					type.listClasses.AddToTail( npc );
					NIHI_SUMMON_TYPE( he1, false );
				}
				{
					NIHI_SUMMON_NPC_TYPE_t type;
					NIHI_SUMMON_NPC_CLASS_t npc;
					npc.fWeight = 100.0f;
					npc.iszClassname = MAKE_STRING( "npc_bullsquid_melee" );
					type.listClasses.AddToTail( npc );
					type.fMultiPushDist = sk_nihi_summon_wave_mbq1_multi_push_dist.GetFloat();
					type.nPerNode = sk_nihi_summon_wave_mbq1_per_node.GetFloat();
					type.bAir = false;
					type.fRadMin = sk_nihi_summon_wave_mbq1_rad_min.GetFloat();
					type.fRadMax = sk_nihi_summon_wave_mbq1_rad_max.GetFloat();
					type.nMin = sk_nihi_summon_wave_mbq1_min.GetInt();
					type.nMax = sk_nihi_summon_wave_mbq1_max.GetInt();
					m_SummonData.m_listSummonTypes.AddToTail( type );
				}
			}
		}
		break;

	case NH_STATE_PHASE2:
	case NH_STATE_SUMMON_2:
		{
			SummonClearData();
			m_SummonData.m_nSummonMaxBeforeNextAttack = sk_nihi_summon_max_before_next_attack_p2.GetInt();
			m_SummonData.m_fSummonTimeDelayToIgnoreNPCCount = sk_nihi_summon_time_delay_to_ignore_npc_count_2.GetFloat();

			if ( sk_nihi_summon_mix_type.GetInt() == 1 )
			{
				NIHI_SUMMON_NPC_TYPE_t type;
				NIHI_SUMMON_NPC_CLASS_t npc;
				npc.fWeight = 100.0f;
				npc.iszClassname = MAKE_STRING( "npc_houndeye" );
				type.listClasses.AddToTail( npc );
				NIHI_SUMMON_TYPE( he1, false );
			}
			else
			{
				NIHI_SUMMON_NPC_TYPE_t type;
				NIHI_SUMMON_NPC_CLASS_t npc;
				npc.fWeight = 100.0f;
				npc.iszClassname = MAKE_STRING( "npc_houndeye" );
				type.listClasses.AddToTail( npc );
				NIHI_SUMMON_TYPE( he1, false );
			}
		}
		break;

	case NH_STATE_PHASE3:
	case NH_STATE_SUMMON_3:
		{
			SummonClearData();
			m_SummonData.m_nSummonMaxBeforeNextAttack = sk_nihi_summon_max_before_next_attack_p3.GetInt();
			m_SummonData.m_fSummonTimeDelayToIgnoreNPCCount = sk_nihi_summon_time_delay_to_ignore_npc_count_3.GetFloat();

			if ( sk_nihi_summon_mix_type.GetInt() == 1 )
			{
				{
					NIHI_SUMMON_NPC_TYPE_t type;
					NIHI_SUMMON_NPC_CLASS_t npc;
					npc.fWeight = 100.0f;
					npc.iszClassname = MAKE_STRING( "npc_xontroller" );
					type.listClasses.AddToTail( npc );
					NIHI_SUMMON_TYPE( xc3, true );
				}
				{
					NIHI_SUMMON_NPC_TYPE_t type;
					NIHI_SUMMON_NPC_CLASS_t npc;
					npc.fWeight = 100.0f;
					npc.iszClassname = MAKE_STRING( "npc_xen_grunt" );
					type.listClasses.AddToTail( npc );
					NIHI_SUMMON_TYPE( gr3, false );
				}
			}
			else
			{
				if ( sk_nihi_summon_mix_type.GetInt() == 0 )
				{
					NIHI_SUMMON_NPC_TYPE_t type;
					NIHI_SUMMON_NPC_CLASS_t npc;
					npc.fWeight = 30.0f;
					npc.iszClassname = MAKE_STRING( "npc_bullsquid" );
					type.listClasses.AddToTail( npc );
					npc.fWeight = 70.0f;
					npc.iszClassname = MAKE_STRING( "npc_bullsquid_melee" );
					type.listClasses.AddToTail( npc );
					NIHI_SUMMON_TYPE( bq3, false );
				}
				{
					NIHI_SUMMON_NPC_TYPE_t type;
					NIHI_SUMMON_NPC_CLASS_t npc;
					npc.fWeight = 100.0f;
					npc.iszClassname = MAKE_STRING( "npc_xontroller" );
					type.listClasses.AddToTail( npc );
					NIHI_SUMMON_TYPE( xc3, true );
				}
				{
					NIHI_SUMMON_NPC_TYPE_t type;
					NIHI_SUMMON_NPC_CLASS_t npc;
					npc.fWeight = 50.0f;
					npc.iszClassname = MAKE_STRING( "npc_xen_grunt" );
					type.listClasses.AddToTail( npc );
					npc.fWeight = 50.0f;
					npc.iszClassname = MAKE_STRING( "npc_alien_grunt_melee" );
					type.listClasses.AddToTail( npc );
					NIHI_SUMMON_TYPE( gr3, false );
				}
			}
		}
		break;
	}
}

#define NIHI_ATK( type, min, cd, cnt ) \
	myParams.arrAtks[type].fCoolDownMin = min; \
	myParams.arrAtks[type].fCoolDown = cd; \
	myParams.arrAtks[type].nCount = cnt;

#define NIHI_TELEPROP_VARIANT( mass, model ) \
	{ \
		NIHI_TELEPROP_PROP_VARIANT_t variant; \
		variant.fWeight = mass; \
		variant.iszModel = MAKE_STRING( model ); \
		variant.iszPortalModel = MAKE_STRING( "models/props_xen/c4a4/nihilanth_teleprop_portal.mdl" ); \
		variant.fPortalScale = 100.0f; \
		m_TelePropData.listVariants.AddToTail( variant ); \
	}

void CNPC_Nihilanth::SetupStateData( void )
{
	ClearCondition( COND_NIHI_TAUNT );

	myParams.Reset();

	SetupSummonData( NH_STATE_IDLE );

	switch ( m_tNHState )
	{
	case NH_STATE_PHASE1:
		NIHI_ATK( NIHI_WT_BALLZ, 0, sk_nihi_p1_ballz_cd.GetFloat(), sk_nihi_p1_ballz_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_ZAP, 0, sk_nihi_p1_zap_cd.GetFloat(), sk_nihi_p1_zap_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_MORTAR, 0, sk_nihi_p1_mortar_cd.GetFloat(), sk_nihi_p1_mortar_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_SUMMON, sk_nihi_p1_summon_cd_min.GetFloat(), sk_nihi_p1_summon_cd.GetFloat(), sk_nihi_p1_summon_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_SHOCKWAVE, 0, sk_nihi_p1_shockwave_cd.GetFloat(), sk_nihi_p1_shockwave_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_HEALING, sk_nihi_p1_healing_cd_min.GetFloat(), FLT_MAX, 0 );
		NIHI_ATK( NIHI_WT_TELEKINESIS, 0, sk_nihi_p1_tk_cd.GetFloat(), sk_nihi_p1_tk_cnt.GetFloat() );
		NIHI_ATK( NIHI_WT_TELEPROPS, 0, sk_nihi_p1_tp_cd.GetFloat(), sk_nihi_p1_tp_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_CAMP, sk_nihi_p1_camp_cd_min.GetFloat(), sk_nihi_p1_camp_cd.GetFloat(), sk_nihi_p1_camp_cnt.GetInt() );
		break;

	case NH_STATE_PHASE2:
		SetupSummonData( NH_STATE_PHASE1 );
		NIHI_ATK( NIHI_WT_BALLZ, 0, sk_nihi_p2_ballz_cd.GetFloat(), sk_nihi_p2_ballz_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_ZAP, 0, sk_nihi_p2_zap_cd.GetFloat(), sk_nihi_p2_zap_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_MORTAR, sk_nihi_p2_mortar_cd_min.GetFloat(), sk_nihi_p2_mortar_cd.GetFloat(), sk_nihi_p2_mortar_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_SUMMON, sk_nihi_p2_summon_cd_min.GetFloat(), sk_nihi_p2_summon_cd.GetFloat(), sk_nihi_p2_summon_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_SHOCKWAVE, 0, sk_nihi_p2_shockwave_cd.GetFloat(), sk_nihi_p2_shockwave_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_HEALING, sk_nihi_p2_healing_cd_min.GetFloat(), sk_nihi_p2_healing_cd.GetFloat(), sk_nihi_p2_healing_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_TELEKINESIS, 0, sk_nihi_p2_tk_cd.GetFloat(), sk_nihi_p2_tk_cnt.GetFloat() );
		NIHI_ATK( NIHI_WT_TELEPROPS, 0, sk_nihi_p2_tp_cd.GetFloat(), sk_nihi_p2_tp_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_CAMP, sk_nihi_p2_camp_cd_min.GetFloat(), sk_nihi_p2_camp_cd.GetFloat(), sk_nihi_p2_camp_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_BEAMSWIPE, sk_nihi_p2_bswipe_cd_min.GetFloat(), sk_nihi_p2_bswipe_cd.GetFloat(), sk_nihi_p2_bswipe_cnt.GetInt() );
		break;

	case NH_STATE_PHASE3:
		NIHI_ATK( NIHI_WT_BALLZ, sk_nihi_p3_ballz_cd_min.GetFloat(), sk_nihi_p3_ballz_cd.GetFloat(), sk_nihi_p3_ballz_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_ZAP, sk_nihi_p3_zap_cd_min.GetFloat(), sk_nihi_p3_zap_cd.GetFloat(), sk_nihi_p3_zap_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_MORTAR, sk_nihi_p3_mortar_cd_min.GetFloat(), sk_nihi_p3_mortar_cd.GetFloat(), sk_nihi_p3_mortar_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_SHOCKWAVE, sk_nihi_p3_shockwave_cd_min.GetFloat(), sk_nihi_p3_shockwave_cd.GetFloat(), sk_nihi_p3_shockwave_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_VORTEXSHIELD, sk_nihi_p3_vs_cd_min.GetFloat() + sk_nihi_vs_time_gather.GetFloat() + sk_nihi_vs_time_prep_to_fire.GetFloat() + sk_nihi_vs_time_fire.GetFloat() + sk_nihi_vs_time_die.GetFloat(), sk_nihi_p3_vs_cd.GetFloat(), sk_nihi_p3_vs_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_TELEKINESIS, sk_nihi_p3_tk_cd_min.GetFloat(), sk_nihi_p3_tk_cd.GetFloat(), sk_nihi_p3_tk_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_TELEPROPS, sk_nihi_p3_tp_cd_min.GetFloat(), sk_nihi_p3_tp_cd.GetFloat(), sk_nihi_p3_tp_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_CAMP, sk_nihi_p3_camp_cd_min.GetFloat(), sk_nihi_p3_camp_cd.GetFloat(), sk_nihi_p3_camp_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_BARRIERS, sk_nihi_p3_barriers_min_cd.GetFloat(), 0, 0 );
		NIHI_ATK( NIHI_WT_BEAMSWIPE, sk_nihi_p3_bswipe_cd_min.GetFloat(), sk_nihi_p3_bswipe_cd.GetFloat(), sk_nihi_p3_bswipe_cnt.GetInt() );
		break;

	case NH_STATE_PHASE4:
		NIHI_ATK( NIHI_WT_MORTAR, sk_nihi_p4_mortar_cd_min.GetFloat(), sk_nihi_p4_mortar_cd.GetFloat(), sk_nihi_p4_mortar_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_SHOCKWAVE, sk_nihi_p4_shockwave_cd_min.GetFloat(), sk_nihi_p4_shockwave_cd.GetFloat(), sk_nihi_p4_shockwave_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_TELEKINESIS, sk_nihi_p4_tk_cd_min.GetFloat(), sk_nihi_p4_tk_cd.GetFloat(), sk_nihi_p4_tk_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_TELEPROPS, sk_nihi_p4_tp_cd_min.GetFloat(), sk_nihi_p4_tp_cd.GetFloat(), sk_nihi_p4_tp_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_CAMP, sk_nihi_p4_camp_cd_min.GetFloat(), sk_nihi_p4_camp_cd.GetFloat(), sk_nihi_p4_camp_cnt.GetInt() );
		NIHI_ATK( NIHI_WT_BARRIERS, sk_nihi_p4_barriers_min_cd.GetFloat(), 0, 0 );
		break;
	}

	m_TelePropData.Reset();

	switch ( m_tNHState )
	{
	case NH_STATE_PHASE1:
	case NH_STATE_PHASE2:
	case NH_STATE_TELE_PROPS:
	case NH_STATE_TELEPROPS_2:
		m_TelePropData.nMin = sk_nihi_teleprop_p2_min.GetInt();
		m_TelePropData.nMax = sk_nihi_teleprop_p2_max.GetInt();
		m_TelePropData.fTimeBetweenSpawns = sk_nihi_teleprop_p2_time_to_activate.GetInt();
		m_TelePropData.fTimeToActivate = sk_nihi_teleprop_p2_time_to_activate.GetInt();
		m_TelePropData.fRadius = sk_nihi_teleprop_p2_rad.GetInt();
		NIHI_TELEPROP_VARIANT( 33.0f, "models/props_vehicles/forklift01_phys.mdl" );
		NIHI_TELEPROP_VARIANT( 33.0f, "models/props_vehicles/jeep01_phys.mdl" );
		NIHI_TELEPROP_VARIANT( 34.0f, "models/props_vehicles/hummer_phys.mdl" );
		break;

	case NH_STATE_PHASE3:
	case NH_STATE_TELEPROPS_3:
		m_TelePropData.nMin = sk_nihi_teleprop_p3_min.GetInt();
		m_TelePropData.nMax = sk_nihi_teleprop_p3_max.GetInt();
		m_TelePropData.fTimeBetweenSpawns = sk_nihi_teleprop_p3_time_to_activate.GetInt();
		m_TelePropData.fTimeToActivate = sk_nihi_teleprop_p3_time_to_activate.GetInt();
		m_TelePropData.fRadius = sk_nihi_teleprop_p3_rad.GetInt();
		m_TelePropData.fCountOnFaceRatio = sk_nihi_teleprop_p3_count_on_face.GetFloat();
		NIHI_TELEPROP_VARIANT( 33.0f, "models/props_vehicles/abrams_phys.mdl" );
		NIHI_TELEPROP_VARIANT( 33.0f, "models/props_vehicles/lav_phys.mdl" );
		NIHI_TELEPROP_VARIANT( 34.0f, "models/props_industrial/shipping_crate_phys.mdl" );
		break;

	case NH_STATE_PHASE4:
		m_TelePropData.nMin = sk_nihi_teleprop_p4_min.GetInt();
		m_TelePropData.nMax = sk_nihi_teleprop_p4_max.GetInt();
		m_TelePropData.fTimeBetweenSpawns = sk_nihi_teleprop_p4_time_to_activate.GetInt();
		m_TelePropData.fTimeToActivate = sk_nihi_teleprop_p4_time_to_activate.GetInt();
		m_TelePropData.fRadius = sk_nihi_teleprop_p4_rad.GetInt();
		m_TelePropData.fCountOnFaceRatio = sk_nihi_teleprop_p4_count_on_face.GetFloat();
		NIHI_TELEPROP_VARIANT( 33.0f, "models/props_vehicles/abrams_phys.mdl" );
		NIHI_TELEPROP_VARIANT( 33.0f, "models/props_vehicles/lav_phys.mdl" );
		NIHI_TELEPROP_VARIANT( 34.0f, "models/props_industrial/shipping_crate_phys.mdl" );
		break;
	}
}

void CNPC_Nihilanth::OnRestore( void )
{
	SetupStateData();
	BaseClass::OnRestore();
}

#ifdef _MSC_VER
void CNPC_Nihilanth::NIHI_SUMMON_DATA_t::Reset( void )
{
	m_listSummonNodes.RemoveAll();
	m_listSummonNodesAir.RemoveAll();
	m_fSummonNextSpawnTime = 0;
	m_nSummonPerSpawn = 0;
	m_nSummonSpawnSteps = 0;
	m_listSummonSpawnQueue.RemoveAll();
}

void CNPC_Nihilanth::NIHI_SUMMON_DATA_t::ResetAll( void )
{
	m_listSummonTypes.RemoveAll();
	m_listSummonNodes.RemoveAll();
	m_listSummonNodesAir.RemoveAll();
	m_fSummonNextSpawnTime = 0;
	m_nSummonPerSpawn = 0;
	m_nSummonSpawnSteps = 0;
	m_listSummonSpawnQueue.RemoveAll();
	m_nSummonQueued = 0;
	m_nSummonMaxBeforeNextAttack = 0;
	m_fSummonTimeDelayToIgnoreNPCCount = 0;
	m_fSummonIgnoreCountTime = 0;
}

void NIHI_TELEPROP_DATA_t::Reset( void )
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
#endif

inline bool CNPC_Nihilanth::FValidateHintType( CAI_Hint *pHint )
{
	if ( pHint->HintType() == 1207 || pHint->HintType() == 1208 || pHint->HintType() == 1203 )
		return true;

	return BaseClass::FValidateHintType( pHint );
}

float GetDotForNihilanthAndPylon( Vector2D vecNihi, Vector2D vecPylon, const Vector2D &vecDir )
{
	Vector2D vecToNihi = vecNihi - vecPylon;
	Vector2DNormalize( vecToNihi );
	return DotProduct2D( vecToNihi, vecDir );
}

bool CNPC_Nihilanth::CanHeal( void )
{
	if ( m_pShield )
	{
		return m_pShield->GetHealth() < 101.0f && m_listPylons.Count() > 0;
	}

	return m_listPylons.Count() > 0 && GetHealth() < GetMaxHealth() * sk_nihi_hp_before_trying_to_heal.GetFloat();
}

int CNPC_Nihilanth::SelectCombatSchedule_Phase4( void )
{
	return SCHED_NIHILANTH_AGONY;
}

void CNPC_Nihilanth::Zap1Start( void )
{
	m_nZapType = 1;
	m_ZapAccuracy = 0;
}

void CNPC_Nihilanth::Zap1End( void )
{
	m_nZapType = -1;
	myParams.arrAtks[NIHI_WT_ZAP].DoAttack();
}

void CNPC_Nihilanth::Zap2Start( void )
{
	m_nZapType = 2;
	m_ZapAccuracy = 0;
}

void CNPC_Nihilanth::Zap2End( void )
{
	m_nZapType = -1;
	myParams.arrAtks[NIHI_WT_ZAP].DoAttack();
}

void CNPC_Nihilanth::Zap4Start( void )
{
}

void CNPC_Nihilanth::Zap4End( void )
{
}

void CNPC_Nihilanth::LaunchBarriers( void )
{
	m_OnBarrierRequest.FireOutput( this, this );
}

bool CNPC_Nihilanth::IsThereAPylonWithOkCrystals( void )
{
	return m_listPylons.Count() > 0;
}

bool CNPC_Nihilanth::HealingEnd( void )
{
	bool bClosed = false;
	m_bHealing = false;

	for ( int i = 0; i < m_listPylons.Count(); i++ )
	{
		if ( m_listPylons[i] )
		{
			bClosed = true;
			m_listPylons[i]->CloseCrystal();
		}
	}

	if ( bClosed && m_pShield )
	{
		m_pShield->m_fHealingBoost = 1.0f;
		m_pShield->MahThink();
	}

	m_bFirstHealInPhase2 = false;
	return bClosed;
}

bool CNPC_Nihilanth::SummonCanDoNextAttack( float flTime )
{
	return ( m_SummonData.m_nSummonQueued < m_SummonData.m_nSummonMaxBeforeNextAttack || flTime > m_SummonData.m_fSummonIgnoreCountTime );
}

void CNPC_Nihilanth::OnPhaseEnd( NIHILANT_STATE_T state )
{
	switch ( m_tNHState )
	{
	case NH_STATE_PHASE1:
		m_tNHState = NH_STATE_PHASE2;
		SetupStateData();
		m_bFirstHealInPhase2 = false;
		m_bGodMode = true;
		m_iMaxHealth = sk_nihi_hp_max_phase2.GetFloat();
		m_iHealth = sk_nihi_hp_max_phase2.GetFloat();
		SetCondition( COND_NIHI_INTERRUPT_STATE_CHANGED );
		m_OnPhase2Enter.FireOutput( this, this );
		break;

	case NH_STATE_PHASE2:
		m_tNHState = NH_STATE_PHASE3;
		SetupStateData();
		m_bFirstShockwave = true;
		m_bCanMortar2 = true;
		m_bCanMortar3 = true;
		m_bCanMortar = true;
		m_bGodMode = true;
		m_iMaxHealth = sk_nihi_hp_max.GetFloat();
		m_iHealth = sk_nihi_hp_max.GetFloat();
		SetCondition( COND_NIHI_INTERRUPT_STATE_CHANGED );
		m_OnPhase3Enter.FireOutput( this, this );
		break;

	case NH_STATE_PHASE3:
		m_tNHState = NH_STATE_PHASE4;
		SetupStateData();
		myParams.nextAttackTime = gpGlobals->curtime + 4.0;
		m_iMaxHealth = sk_nihi_hp_max_phase4.GetFloat();
		m_iHealth = sk_nihi_hp_max_phase4.GetFloat();
		SetCondition( COND_NIHI_INTERRUPT_STATE_CHANGED );
		m_OnPhase4Enter.FireOutput( this, this );
		m_bGodMode = true;
		break;
	}

	ClearCondition( COND_NIHI_BREAK_FORCED_IDLE );
	m_bForceIdle = true;
}

void CNPC_Nihilanth::InputOnPhaseEnd( inputdata_t &inputdata )
{
	OnPhaseEnd( (NIHILANT_STATE_T)m_tNHState );
}

void CNPC_Nihilanth::UnRegisterPylon( CNPC_NihilanthPylon *pPylon )
{
	static ConVarRef sk_nihi_hp_shield( "sk_nihi_hp_shield" );

	SetCondition( COND_NIHILANTH_PYLON_KILLED );
	m_listPylons.FindAndRemove( pPylon );

	if ( m_listPylons.Count() == 0 )
	{
		if ( m_tNHState == NH_STATE_PHASE2 )
		{
			OnPhaseEnd( (NIHILANT_STATE_T)m_tNHState );
		}
		return;
	}

	if ( m_pShield )
	{
		m_pShield->m_iHealth = std::max( m_pShield->GetHealth(), sk_nihi_hp_shield_phase2.GetInt() / 2 );
	}
	else
	{
		m_iHealth = std::max( GetHealth(), sk_nihi_hp_max.GetInt() / 2 );
	}
}

void CNPC_Nihilanth::InputUnRegisterPylon( inputdata_t &inputdata )
{
	CNPC_NihilanthPylon *pPylon = (CNPC_NihilanthPylon *)inputdata.value.Entity().Get();
	if ( pPylon )
	{
		UnRegisterPylon( pPylon );
	}
	else
	{
		Warning( "NIHI - I/O UnRegisterPylon Called with wrong param" );
	}
}

void CNPC_Nihilanth::InputChangeInternalState( inputdata_t &inputdata )
{
	DevMsg( "CNPC_Nihilanth::InputChangeInternalState Called - %d \n", inputdata.value.Int() );
	m_tNHState = inputdata.value.Int();
	SetupStateData();

	if ( m_tNHState == NH_STATE_PHASE2 )
	{
		m_iMaxHealth = sk_nihi_hp_max_phase2.GetFloat();
		m_iHealth = sk_nihi_hp_max_phase2.GetFloat();
		m_OnPhase2Enter.FireOutput( this, this );
	}

	if ( m_tNHState == NH_STATE_PHASE3 )
	{
		m_iMaxHealth = sk_nihi_hp_max.GetFloat();
		m_iHealth = sk_nihi_hp_max.GetFloat();
		m_OnPhase2Enter.FireOutput( this, this );
		m_OnPhase3Enter.FireOutput( this, this );
	}

	if ( m_tNHState == NH_STATE_PHASE4 )
	{
		m_iMaxHealth = sk_nihi_hp_max.GetFloat();
		m_iHealth = sk_nihi_hp_max.GetFloat();
		m_OnPhase2Enter.FireOutput( this, this );
		m_OnPhase3Enter.FireOutput( this, this );
		m_OnPhase4Enter.FireOutput( this, this );
	}
}

void CNPC_Nihilanth::LaunchTelePropAttack( void )
{
	int nCount = RandomInt( m_TelePropData.nMin, m_TelePropData.nMax );
	TelePropGatherNodes();
	TelePropWave( nCount + 10, nCount, m_TelePropData.fRadius, m_TelePropData );
}

void CNPC_Nihilanth::LaunchRockBarrier1( void )
{
	DevMsg( "CNPC_Nihilanth::LaunchRockBarrier1 tickling dynamic prop \n" );

	if ( m_pRockBarrier1 )
	{
		Vector vecOrigin = GetAbsOrigin();
		if ( GetEnemy() )
		{
			Vector vecEnemy = GetEnemy()->GetAbsOrigin();
			Vector vecDir = vecEnemy - GetAbsOrigin();
			vecDir.z = 0;
			vecDir.NormalizeInPlace();

			QAngle angles;
			VectorAngles( vecDir, angles );
			m_pRockBarrier1->SetAbsAngles( angles );

			vecOrigin.z = GetEnemy()->GetAbsOrigin().z;
		}

		m_pRockBarrier1->SetAbsOrigin( vecOrigin );
		m_pRockBarrier1->PropSetSequence( m_pRockBarrier1->LookupSequence( "idle_before" ) );
	}
}

void CNPC_Nihilanth::LaunchRockBarrier2( void )
{
	DevMsg( "CNPC_Nihilanth::LaunchRockBarrier2 tickling dynamic prop \n" );

	if ( m_pRockBarrier2 )
	{
		Vector vecOrigin = GetAbsOrigin();
		if ( GetEnemy() )
		{
			vecOrigin = GetEnemy()->GetAbsOrigin();
		}

		m_pRockBarrier2->SetAbsOrigin( vecOrigin );
		m_pRockBarrier2->PropSetSequence( m_pRockBarrier1->LookupSequence( "cinephys" ) );
	}
}

bool CNPC_Nihilanth::HealingEnter( void )
{
	m_bHealing = true;

	bool bOpened = false;
	for ( int i = 0; i < m_listPylons.Count(); i++ )
	{
		if ( m_listPylons[i] )
		{
			bOpened = true;
			m_listPylons[i]->OpenCrystal();
		}
	}

	if ( bOpened && m_pShield )
	{
		float flBoost = sk_nihi_shield_impact_recovery_rate_healing.GetFloat();
		m_pShield->m_fHealingBoost = flBoost;
		m_pShield->MahThink();
	}

	m_fHealTime = gpGlobals->curtime + sk_nihi_single_pylon_min_heal_time.GetFloat();
	m_fHealDefendersTime = gpGlobals->curtime + sk_nihi_summon_heal_defenders_delay.GetFloat();
	return bOpened;
}

int CNPC_Nihilanth::IsThereTelekinesisPropsInMap( const string_t &strName )
{
	int nCount = 0;
	if ( strName != NULL_STRING )
	{
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = gEntList.FindEntityByName( pEntity, strName, this, this, this ) ) != NULL )
		{
			if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS && pEntity->VPhysicsGetObject() )
			{
				nCount++;
			}
		}
	}

	return nCount;
}

Vector CNPC_Nihilanth::GetTelekinesisTargetPosition( void )
{
	Vector vecTarget;
	Vector vecEye = GetAbsOrigin() + GetViewOffset();

	CBaseEntity *pEnemy = GetEnemy();
	if ( pEnemy )
	{
		vecTarget = pEnemy->GetAbsOrigin() + pEnemy->GetViewOffset();
	}
	else
	{
		vecTarget = vecEye + BodyDirection3D() * 65536.0f;
	}

	vecTarget.z += 64.0f;
	return vecTarget;
}

void CNPC_Nihilanth::TelekinesisBeginWithSelectedObjects( void )
{
	if ( !m_pPhysicsMotionController )
	{
		m_pPhysicsMotionController = physenv->CreateMotionController( this );
	}

	if ( m_selectedTelekinesisObjectsList.Count() == 0 )
	{
		Warning( "CNPC_Nihilanth::TelekinesisBeginWithSelectedObjects - 0 Objects" );
	}

	for ( int i = m_selectedTelekinesisObjectsList.Count() - 1; i >= 0; i-- )
	{
		CBaseEntity *pObject = m_selectedTelekinesisObjectsList[i];
		if ( !pObject )
		{
			m_selectedTelekinesisObjectsList.Remove( i );
			continue;
		}

		pObject->EmitSound( "npc_sounds_xontroller.TelekinesisBegin" );
		m_pPhysicsMotionController->AttachObject( pObject->VPhysicsGetObject(), true );
		m_pPhysicsMotionController->WakeObjects();
		DispatchParticleEffect( "controller_obj_lift", PATTACH_ABSORIGIN_FOLLOW, pObject );
	}
}

void CNPC_Nihilanth::TelekinesisEndWithSelectedObjects( void )
{
	for ( int i = m_selectedTelekinesisObjectsList.Count() - 1; i >= 0; i-- )
	{
		CBaseEntity *pObject = m_selectedTelekinesisObjectsList[i];
		if ( pObject )
		{
			StopParticleEffects( pObject );
		}
	}

	m_selectedTelekinesisObjectsList.RemoveAll();

	if ( m_pPhysicsMotionController )
	{
		m_pPhysicsMotionController->ClearObjects();
		physenv->DestroyMotionController( m_pPhysicsMotionController );
		m_pPhysicsMotionController = NULL;
	}
}

bool CNPC_Nihilanth::TelekinesisGatherPropsByName( const string_t &strName, int nMax, CUtlVector<EHANDLE> &list, bool bAppend )
{
	if ( !bAppend )
	{
		list.RemoveAll();
	}

	if ( strName != NULL_STRING )
	{
		CBaseEntity *pEntity = NULL;
		while ( list.Count() < nMax )
		{
			pEntity = gEntList.FindEntityByName( pEntity, STRING( strName ), this, this, this );
			if ( !pEntity )
				break;

			if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS && pEntity->VPhysicsGetObject() )
			{
				list.AddToTail( pEntity->GetRefEHandle() );
			}
		}
	}

	return list.Count() != 0;
}

int CNPC_Nihilanth::SelectSchedule( void )
{
	UpdateEnemyMemory( UTIL_GetLocalPlayer(), UTIL_GetLocalPlayer()->GetAbsOrigin() );

	if ( m_NPCState == NPC_STATE_COMBAT )
		return SelectCombatSchedule();

	return BaseClass::SelectSchedule();
}

bool CNPC_Nihilanth::SpawnAPortalEffect( Vector vecOrigin )
{
	EmitSound( "XenPortal.Sound" );

	CEffectData data;
	data.m_nEntIndex = entindex();
	data.m_vOrigin = vecOrigin;
	data.m_flScale = 40.0f;
	DispatchEffect( "XenPortalFx", data );
	return true;
}

int CNPC_Nihilanth::OnShieldDamage( const CTakeDamageInfo &info )
{
	if ( info.GetAttacker() == this )
		return 0;
	if ( info.GetInflictor() == this )
		return 0;

	float flShieldHP = m_pShield->GetHealth();
	Msg( "CNPC_Nihilanth::OnShieldDamage - Shield_HP = %f DMG = %f \n", flShieldHP, info.GetDamage() );

	if ( flShieldHP < 101.0f && m_tNHState == NH_STATE_PHASE1 )
	{
		OnPhaseEnd( NH_STATE_PHASE1 );
		return 0;
	}

	if ( IsCurSchedule( SCHED_NIHILANTH_DRAW_HEALTH ) || IsCurSchedule( SCHED_NIHILANTH_SUMMON_AND_HEAL ) )
		return 0;

	if ( m_tNHState == NH_STATE_PHASE2 )
	{
		if ( m_listPylons.Count() > 0 && flShieldHP < 100.0f )
			return 0;
	}

	if ( IsLightDamage( info ) )
	{
		SetCondition( COND_SHIELD_DAMAGED_LIGHT );
	}

	if ( IsHeavyDamage( info ) )
	{
		SetCondition( COND_SHIELD_DAMAGED_HEAVY );
	}

	if ( gpGlobals->curtime - myParams.lastShieldDmgTime < sk_nihi_shielddmg_tracker_time.GetFloat() )
	{
		myParams.shieldDmgTracker += info.GetDamage();
	}
	else
	{
		myParams.shieldDmgTracker = info.GetDamage();
	}
	myParams.lastShieldDmgTime = gpGlobals->curtime;

	return CEntityWithNihiShield::OnShieldDamage( info );
}

void CNPC_Nihilanth::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_NIHILANTH_SUMMON:
		if ( !SummonProcessSpawnQueue() )
		{
			TaskComplete();
			myParams.arrAtks[NIHI_WT_SUMMON].DoAttack();
			m_SummonData.m_fSummonIgnoreCountTime = gpGlobals->curtime + m_SummonData.m_fSummonTimeDelayToIgnoreNPCCount;
		}
		break;

	case TASK_NIHILANTH_TELE_PROP:
		if ( !TelePropProcessSpawnQueue( false ) )
		{
			TaskComplete();
			myParams.arrAtks[NIHI_WT_TELEPROPS].DoAttack( 1.0f );
			myParams.NotifyAttackInternal( NIHI_WT_TELEPROPS, false );
		}
		break;

	case TASK_NIHILANTH_HEALING_EXECUTE:
		{
			int nResult = ExecuteHealingFromPylons();
			Vector vecDelta = GetAbsOrigin() - GetEnemy()->GetAbsOrigin();
			float flDist = vecDelta.AsVector2D().Length();

			if ( gpGlobals->curtime > m_fHealDefendersTime && flDist < sk_nihi_summon_heal_defenders_distthreshold.GetFloat() )
			{
				SummonProcessSpawnQueue();
			}

			if ( nResult < 0 )
			{
				TaskFail( FAIL_NO_GOAL );
			}
			else if ( nResult == 0 )
			{
				TaskComplete();
			}
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

bool CNPC_Nihilanth::OnShieldDead( void )
{
	OnPhaseEnd( NH_STATE_PHASE2 );
	return CEntityWithNihiShield::OnShieldDead();
}

void CNPC_Nihilanth::NPCThink( void )
{
	if ( m_nZapType > 0 && gpGlobals->curtime > m_nextZapAttackTime )
	{
		switch ( m_nZapType )
		{
		case 1:
			m_ZapAccuracy += sk_nihi_zapstorm_accuracy_gain_per_attack.GetFloat();
			m_nextZapAttackTime = gpGlobals->curtime + sk_nihi_zapstorm_wait_per_strike.GetFloat();
			LaunchZapBeamStorm( m_ZapAccuracy );
			break;
		case 2:
			m_ZapAccuracy += sk_nihi_zapstorm2_accuracy_gain_per_attack.GetFloat();
			m_nextZapAttackTime = gpGlobals->curtime + sk_nihi_zapstorm2_wait_per_strike.GetFloat();
			LaunchZapBeamStorm( m_ZapAccuracy );
			break;
		default:
			m_ZapAccuracy = 0;
			m_nextZapAttackTime = -1.0f;
			LaunchZapBeamStorm( 0 );
			break;
		}
	}

	BaseClass::NPCThink();

	if ( !m_bForceIdle && m_tNHState == NH_STATE_PHASE4 && gpGlobals->curtime > myParams.nextAttackTime )
	{
		SelectCombatSchedule_Phase4_Think();
		myParams.nextAttackTime = gpGlobals->curtime + 2.0;

		NIHI_ATTACK_WT_t &shockwave = myParams.arrAtks[NIHI_WT_SHOCKWAVE];
		if ( gpGlobals->curtime > shockwave.fNextTime && ( shockwave.listTimes.Count() < shockwave.nCount || shockwave.nCount == 0 ) )
		{
			LaunchShockwave();
		}
	}

	if ( m_bHealing )
	{
		for ( int i = 0; i < m_listPylons.Count(); i++ )
		{
			CNPC_NihilanthPylon *pPylon = m_listPylons[i];
			if ( pPylon )
			{
				Vector vecCrystal = pPylon->GetAbsOrigin();
				pPylon->GetAttachment( "crystal", vecCrystal );

				EntityMessageBegin( this, true );
					WRITE_BYTE( 2 );
					WRITE_VEC3COORD( vecCrystal );
				MessageEnd();
			}
		}
	}
}

void CNPC_Nihilanth::PrescheduleThink( void )
{
	if ( dev_nihi_State.GetInt() >= 0 )
	{
		m_tNHState = dev_nihi_State.GetInt();
		dev_nihi_State.SetValue( -1 );
		m_flNextAttack = 0;
		SetEnemy( UTIL_GetLocalPlayer() );

		if ( m_tNHState == NH_STATE_PHASE4 )
		{
			myParams.nextAttackTime = gpGlobals->curtime + 4.0;
			m_iMaxHealth = sk_nihi_hp_max_phase4.GetFloat();
			m_iHealth = sk_nihi_hp_max_phase4.GetFloat();
		}

		SetupStateData();
	}

	BaseClass::PrescheduleThink();
}

//-----------------------------------------------------------------------------
// Not yet written
//-----------------------------------------------------------------------------
void CNPC_Nihilanth::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();
	if ( nEvent == AE_NIHILANTH_LIGHT_ON )
	{
		char token[256];
		const char *p = pEvent->options;

		float flIntensity = 0.0f, flRange = 0.0f;
		int r = 0, g = 0, b = 0;

		p = nexttoken( token, p, ' ' );
		if ( token[0] )
			r = atoi( token );
		p = nexttoken( token, p, ' ' );
		if ( token[0] )
			g = atoi( token );
		p = nexttoken( token, p, ' ' );
		if ( token[0] )
			b = atoi( token );
		p = nexttoken( token, p, ' ' );
		if ( token[0] )
			flRange = atof( token );
		p = nexttoken( token, p, ' ' );
		if ( token[0] )
			flIntensity = atof( token );

		if ( m_pLightL )
		{
			m_pLightL->m_tColor.SetR( r );
			m_pLightL->m_tColor.SetG( g );
			m_pLightL->m_tColor.SetB( b );
			m_pLightL->m_tColor.SetA( 255 );
			m_pLightL->m_fRange = flRange;
			m_pLightL->m_fIntensity = flIntensity;
#ifdef _MSC_VER
			m_pLightL->m_bEnabled = true;
#else
			if ( !m_pLightL->m_bEnabled )
				m_pLightL->m_bEnabled.GetForModify() = true;
#endif
		}

		if ( m_pLightR )
		{
			m_pLightR->m_tColor.SetR( r );
			m_pLightR->m_tColor.SetG( g );
			m_pLightR->m_tColor.SetB( b );
			m_pLightR->m_tColor.SetA( 255 );
			m_pLightR->m_fRange = flRange;
			m_pLightR->m_fIntensity = flIntensity;
#ifdef _MSC_VER
			m_pLightR->m_bEnabled = true;
#else
			if ( !m_pLightR->m_bEnabled )
				m_pLightR->m_bEnabled.GetForModify() = true;
#endif
		}
		return;
	}
	if ( nEvent == AE_NIHILANTH_LIGHT_OFF )
	{
		if ( m_pLightL )
		{
			m_pLightL->m_bEnabled = false;
		}

		if ( m_pLightR )
		{
			m_pLightR->m_bEnabled = false;
		}
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_SHOCKWAVE_A )
	{
		DevMsg( " SHOCK WAVE\n" );
		LaunchShockwave();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_SHOCKWAVE_B )
	{
		DevMsg( " SHOCK WAVE\n" );
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_SHOCKWAVE_C )
	{
		DevMsg( " SHOCK WAVE\n" );
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_ZAP_START )
	{
		Zap1Start();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_ZAP_END )
	{
		Zap1End();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_ZAP_P2_START )
	{
		Zap2Start();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_ZAP_P2_END )
	{
		Zap2End();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_ZAP_P3_START )
	{
		Zap4Start();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_ZAP_P3_END )
	{
		Zap4End();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BEAM_SWIPE_START )
	{
		LaunchBeamSwipe();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BEAM_SWIPE_END )
	{
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BALLZ )
	{
		LaunchEnergyBall( m_arrBeamIndex[1], DETENATOR_ELECTRIC_BALL_LARGE_2 );
		LaunchEnergyBall( m_arrBeamIndex[1], DETENATOR_ELECTRIC_BALL_LARGE_2 );
		LaunchEnergyBall( m_arrBeamIndex[1], DETENATOR_ELECTRIC_BALL_LARGE_2 );
		LaunchEnergyBall( m_arrBeamIndex[0], DETENATOR_ELECTRIC_BALL_LARGE_2 );
		LaunchEnergyBall( m_arrBeamIndex[0], DETENATOR_ELECTRIC_BALL_LARGE_2 );
		LaunchEnergyBall( m_arrBeamIndex[0], DETENATOR_ELECTRIC_BALL_LARGE_2 );
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BALLZ_P2_0 )
	{
		LaunchEnergyBall( m_arrBeamIndex[3], DETENATOR_ELECTRIC_BALL_LARGE );
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BALLZ_P2_1 )
	{
		LaunchEnergyBall( m_arrBeamIndex[4], DETENATOR_ELECTRIC_BALL_LARGE );
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BALLZ_P2_2 )
	{
		LaunchEnergyBall( m_arrBeamIndex[5], DETENATOR_ELECTRIC_BALL_LARGE );
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BALLZ_P2_3 )
	{
		LaunchEnergyBall( m_arrBeamIndex[6], DETENATOR_ELECTRIC_BALL_LARGE );
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BALLZ_P2_4 )
	{
		LaunchEnergyBall( m_arrBeamIndex[7], DETENATOR_ELECTRIC_BALL_LARGE );
		return;
	}
	if ( nEvent == AE_NIHILANTH_BARRIER_REQUEST )
	{
		if ( m_tNHState == NH_STATE_PHASE2 )
		{
			LaunchBarriers();
		}
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BALLZ_P3 )
	{
		int iAttachment = LookupAttachment( pEvent->options );
		LaunchEnergyBallzPhase3( iAttachment, 0 );
		if ( m_tNHState == NH_STATE_PHASE2 )
		{
			LaunchEnergyBallzPhase3( iAttachment, 1 );
			LaunchEnergyBallzPhase3( iAttachment, 2 );
		}

		if ( m_tNHState == NH_STATE_PHASE3 || m_tNHState == NH_STATE_PHASE4 || m_tNHState == NH_STATE_BALLZ3 )
		{
			LaunchEnergyBallzPhase3( iAttachment, 1 );
			LaunchEnergyBallzPhase3( iAttachment, 2 );
			LaunchEnergyBallzPhase3( iAttachment, 3 );
			LaunchEnergyBallzPhase3( iAttachment, 4 );
		}
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BALLZ_P3_LAST )
	{
		int iAttachment = LookupAttachment( pEvent->options );
		LaunchEnergyBallzPhase3( iAttachment, 5 );
		if ( m_tNHState == NH_STATE_PHASE2 )
		{
			LaunchEnergyBallzPhase3( iAttachment, 1 );
			LaunchEnergyBallzPhase3( iAttachment, 2 );
		}

		if ( m_tNHState == NH_STATE_PHASE3 || m_tNHState == NH_STATE_PHASE4 || m_tNHState == NH_STATE_BALLZ3 )
		{
			LaunchEnergyBallzPhase3( iAttachment, 1 );
			LaunchEnergyBallzPhase3( iAttachment, 2 );
			LaunchEnergyBallzPhase3( iAttachment, 3 );
			LaunchEnergyBallzPhase3( iAttachment, 4 );
		}
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_BALLZ_OUT )
	{
		LaunchBallzOut();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_MORTAR_SIMPLE )
	{
		LaunchMortars();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_MORTAR_SIMPLE_2 )
	{
		LaunchMortars();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_SUMMON )
	{
		LaunchSummon();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_VORTEX_SHIELD )
	{
		return;
	}
	if ( nEvent == AE_NIHILANTH_DRAW_HEALTH )
	{
		if ( !HealingEnter() )
		{
			SetCondition( COND_NIHILANTH_PYLON_KILLED );
		}
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_DROP_MOON )
	{
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_TELEKENESIS_BEGIN )
	{
		LaunchTelekinesis();
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_TELE_PROP )
	{
		return;
	}
	if ( nEvent == AE_NIHILANTH_ATTACK_TELEKENESIS_END )
	{
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}
int CNPC_Nihilanth::OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo )
{
	if ( inputInfo.GetAttacker() == this )
		return 0;
	if ( inputInfo.GetInflictor() == this )
		return 0;
	if ( m_bGodMode )
		return 0;
	if ( m_pShield )
		return 0;

	if ( inputInfo.GetDamage() < FLT_EPSILON )
		return 0;

	CTakeDamageInfo info = inputInfo;
	if ( m_tNHState == NH_STATE_PHASE3 && ( m_bFirstShockwave || m_bCanMortar2 || m_bCanMortar3 || m_bCanMortar ) && !g_pGameRules->IsSkillLevel( SKILL_EASY ) )
	{
		info.ScaleDamage( 0.5f );
	}

	int nOldHealth = GetHealth();
	int nRet = BaseClass::OnTakeDamage_Alive( info );
	int nNewHealth = m_iHealth;

	if ( nRet > sk_nihi_hp_threshold_mini_flinch.GetInt() )
	{
		AddGesture( (Activity)ACT_NIHILANTH_FLINCH_LIGHT );
	}

	if ( m_tNHState == NH_STATE_PHASE1 && ( nOldHealth <= 200 || nNewHealth <= 200 ) )
	{
		SetHealth( 200 );
		return 0;
	}
	else if ( m_tNHState == NH_STATE_PHASE2 && ( nOldHealth <= 200 || nNewHealth <= 200 ) )
	{
		SetHealth( 200 );
		return 0;
	}
	else if ( m_tNHState == NH_STATE_PHASE3 && ( nOldHealth <= 200 || nNewHealth <= 200 ) )
	{
		SetHealth( 200 );
		OnPhaseEnd( (NIHILANT_STATE_T)m_tNHState );
		return 0;
	}

	if ( nRet > 0 )
	{
		DispatchParticleEffect( "blood_impact_nihilanth", info.GetDamagePosition(), vec3_angle );
	}

	if ( m_bNeedDamageThresholdEvent )
	{
		m_fDamageThreshold -= fabsf( (float)( nOldHealth - m_iHealth ) );
		if ( m_fDamageThreshold < 0 )
		{
			m_bNeedDamageThresholdEvent = false;
			DevMsg( "NIHILant - DMG Threshold Event Called \n" );
			m_OnDamageThreshold.FireOutput( this, this );
		}
	}

	if ( gpGlobals->curtime - myParams.lastHpLostTime < sk_nihi_hp_tracker_time.GetFloat() )
	{
		myParams.hpLostTracker += nOldHealth - m_iHealth;
	}
	else
	{
		myParams.hpLostTracker = nOldHealth - m_iHealth;
	}
	myParams.lastHpLostTime = gpGlobals->curtime;

	return nRet;
}

#define NIHI_ATK_AVAILABLE( atk ) ( gpGlobals->curtime > myParams.arrAtks[atk].fNextTime && ( myParams.arrAtks[atk].listTimes.Count() < myParams.arrAtks[atk].nCount || myParams.arrAtks[atk].nCount == 0 ) )

static inline int NihiCheckBarrierAvailable( const NIHIParams_t &params )
{
	if ( gpGlobals->curtime > params.arrAtks[NIHI_WT_BARRIERS].fNextTime &&
		( params.arrAtks[NIHI_WT_BARRIERS].listTimes.Count() < params.arrAtks[NIHI_WT_BARRIERS].nCount || params.arrAtks[NIHI_WT_BARRIERS].nCount == 0 ) )
	{
		return 0;
	}
	return -1;
}

void CNPC_Nihilanth::GatherConditions( void )
{
	BaseClass::GatherConditions();

	if ( GetSenses()->CanSeeEntity( UTIL_GetLocalPlayer() ) )
	{
		myParams.playerCampingMeter = 0;
	}
	else
	{
		myParams.playerCampingMeter += gpGlobals->frametime * 10.0f;
	}

	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
	{
		myParams.arrAtks[i].RemoveExpiredTimes( gpGlobals->curtime );
	}

	CBaseEntity *pEnemy = GetEnemy();
	int nOldZone = myParams.zone;
	myParams.distToEnemy = FLT_MAX;
	myParams.zone = 4;

	if ( pEnemy )
	{
		myParams.distToEnemy = EnemyDistance( pEnemy );
		myParams.zone = 3;
		if ( myParams.distToEnemy < sk_nihi_zone3.GetFloat() )
		{
			myParams.zone = 2;
			if ( myParams.distToEnemy < sk_nihi_zone2.GetFloat() )
			{
				myParams.zone = 1;
				if ( myParams.distToEnemy < sk_nihi_zone1.GetFloat() )
				{
					myParams.zone = 0;
				}
			}
		}

		if ( myParams.lastPlayerHP < 0 )
		{
			myParams.lastPlayerHP = GetEnemy()->m_iHealth;
			myParams.lastPlayerHPTime = 0;
		}

		float flDamage = myParams.lastPlayerHP - GetEnemy()->m_iHealth;
		if ( flDamage > 0 )
		{
			myParams.bPlayerDamaged = true;
			myParams.lastPlayerDmgTime = gpGlobals->curtime + sk_nihi_player_dmg_time_threshold.GetFloat();
			myParams.lastPlayerHP = GetEnemy()->m_iHealth;
			myParams.lastPlayerHPTime += flDamage;

			if ( m_tNHState == NH_STATE_PHASE3 && myParams.lastPlayerHPTime > sk_nihi_player_dmg_threshold.GetFloat() )
			{
				SetCondition( COND_NIHI_TAUNT );
				myParams.bPlayerDamaged = false;
				myParams.lastPlayerHPTime = 0;
			}
		}
		else if ( myParams.bPlayerDamaged && gpGlobals->curtime > myParams.lastPlayerDmgTime )
		{
			myParams.bPlayerDamaged = false;
			myParams.lastPlayerHP = GetEnemy()->m_iHealth;
			myParams.lastPlayerHPTime = 0;
		}
	}

	if ( myParams.zone != nOldZone )
	{
		SetCondition( COND_NIHI_ZONE_CHANGED );
	}

	if ( m_tNHState == NH_STATE_PHASE3 && ( IsCurSchedule( SCHED_NIHILANTH_SHOCKWAVE_ATTACK ) || IsCurSchedule( SCHED_NIHILANTH_SHOCKWAVE_ATTACK_WAIT ) ) && m_bFirstShockwave )
		return;

	ClearCondition( COND_NIHI_INTERRUPT_NEED_HEAL_URGENT );
	ClearCondition( COND_ATK_HEALING );

	if ( m_tNHState == NH_STATE_PHASE2 )
	{
		if ( m_bFirstHealInPhase2 || ( CanHeal() && NIHI_ATK_AVAILABLE( NIHI_WT_HEALING ) ) )
		{
			if ( GetHealth() < GetMaxHealth() * sk_nihi_hp_before_trying_to_heal_2.GetFloat() )
			{
				SetCondition( COND_NIHI_INTERRUPT_NEED_HEAL_URGENT );
			}
		}
	}

	if ( ( myParams.playerCampingMeter > sk_nihi_camp_hiding_threshold.GetFloat() || ( myParams.bPlayerInHealingPool && gpGlobals->curtime > myParams.playerHealingTime ) ) && NIHI_ATK_AVAILABLE( NIHI_WT_CAMP ) )
		SetCondition( COND_ATK_CAMPING_COUNTER );
	else
		ClearCondition( COND_ATK_CAMPING_COUNTER );

	if ( NIHI_ATK_AVAILABLE( NIHI_WT_BALLZ ) )
		SetCondition( COND_ATK_BALLZ );
	else
		ClearCondition( COND_ATK_BALLZ );

	if ( NIHI_ATK_AVAILABLE( NIHI_WT_ZAP ) )
		SetCondition( COND_ATK_ZAP );
	else
		ClearCondition( COND_ATK_ZAP );

	if ( NIHI_ATK_AVAILABLE( NIHI_WT_MORTAR ) )
		SetCondition( COND_ATK_MORTAR );
	else
		ClearCondition( COND_ATK_MORTAR );

	if ( NIHI_ATK_AVAILABLE( NIHI_WT_SUMMON ) && SummonCanDoNextAttack( gpGlobals->curtime ) )
		SetCondition( COND_ATK_SUMMON );
	else
		ClearCondition( COND_ATK_SUMMON );

	if ( NIHI_ATK_AVAILABLE( NIHI_WT_SHOCKWAVE ) )
		SetCondition( COND_ATK_SHOCKWAVE );
	else
		ClearCondition( COND_ATK_SHOCKWAVE );

	if ( NIHI_ATK_AVAILABLE( NIHI_WT_BEAMSWIPE ) )
		SetCondition( COND_ATK_BEAMSWIPE );
	else
		ClearCondition( COND_ATK_BEAMSWIPE );

	ClearCondition( COND_NIHI_INTERRUPT_HEAVY_DAMAGE );

	if ( !m_pShield )
	{
		if ( m_bCanUseVortexShield && m_tNHState == NH_STATE_PHASE3 && NIHI_ATK_AVAILABLE( NIHI_WT_VORTEXSHIELD ) )
		{
			if ( myParams.hpLostTracker > sk_nihi_hp_tracker_threshold_vortex.GetFloat() )
			{
				SetCondition( COND_ATK_VORTEX_SHIELD );
			}

			if ( myParams.hpLostTracker > sk_nihi_hp_tracker_threshold_vortex_urgent.GetFloat() )
			{
				SetCondition( COND_ATK_VORTEX_SHIELD_URGENT );
				SetCondition( COND_NIHI_INTERRUPT_HEAVY_DAMAGE );
				myParams.hpLostTracker = 0;
			}
		}

		if ( HasCondition( COND_HEAVY_DAMAGE ) || ( myParams.hpLostTracker > sk_nihi_hp_tracker_threshold.GetFloat() && RandomInt( 0, 100 ) < sk_nihi_hp_tracker_interrupt_chance.GetFloat() ) )
		{
			if ( gpGlobals->curtime > myParams.nextFlinchTime && m_tNHState != NH_STATE_PHASE4 )
			{
				SetCondition( COND_NIHI_INTERRUPT_HEAVY_DAMAGE );
				myParams.hpLostTracker = 0;
			}
		}
	}

	if ( NIHI_ATK_AVAILABLE( NIHI_WT_TELEKINESIS ) )
		SetCondition( COND_ATK_TELEKENESIS );
	else
		ClearCondition( COND_ATK_TELEKENESIS );

	if ( NIHI_ATK_AVAILABLE( NIHI_WT_TELEPROPS ) )
		SetCondition( COND_ATK_TELEPORT_PROPS );
	else
		ClearCondition( COND_ATK_TELEPORT_PROPS );

	ClearCondition( COND_NIHI_P3_READY_FOR_NEXT_ATTACK );
	if ( gpGlobals->curtime > myParams.nextAttackTime )
	{
		SetCondition( COND_NIHI_P3_READY_FOR_NEXT_ATTACK );
	}
}

#ifndef _MSC_VER
inline
#endif
void CNPC_Nihilanth::LaunchTeleProps( void )
{
	int nCount = RandomInt( m_TelePropData.nMin, m_TelePropData.nMax );
	TelePropGatherNodes();
	TelePropWave( nCount + 10, nCount, m_TelePropData.fRadius, m_TelePropData );
}

void CNPC_Nihilanth::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_NIHILANTH_ZAP_P1_START:
		Zap1Start();
		TaskComplete();
		break;

	case TASK_NIHILANTH_ZAP_P1_END:
		Zap1End();
		TaskComplete();
		break;

	case TASK_NIHILANTH_ZAP_P2_START:
		Zap2Start();
		TaskComplete();
		break;

	case TASK_NIHILANTH_ZAP_P2_END:
		Zap2End();
		TaskComplete();
		break;

	case TASK_NIHILANTH_ZAP_FF_END:
		TaskComplete();
		break;

	case TASK_NIHILANTH_BEAM_SWIPE_START:
		TaskComplete();
		break;

	case TASK_NIHILANTH_BEAM_SWIPE_END:
		TaskComplete();
		break;

	case TASK_NIHILANTH_HEALING_FIND_DICKS:
		if ( HealingEnter() )
		{
			TaskComplete();
		}
		else
		{
			TaskFail( FAIL_NO_GOAL );
		}
		break;

	case TASK_NIHILANTH_HEALING_EXECUTE:
		SetIdealActivity( (Activity)ACT_NIHILANTH_HEAL );
		ResetIdealActivity( (Activity)ACT_NIHILANTH_HEAL );
		break;

	case TASK_NIHILANTH_HEALING_END:
		HealingEnd();
		TaskComplete();
		break;

	case TASK_NIHILANTH_VORTEX_SHIELD_CREATE:
		if ( !m_bVortexSpawned )
		{
			LaunchVortexSheild();
		}
		TaskComplete();
		break;

	case TASK_NIHILANTH_ZAP_FF_START:
		LaunchFinalFlash();
		TaskComplete();
		break;

	case TASK_NIHILANTH_SUMMON:
		SetIdealActivity( (Activity)ACT_NIHILANTH_ATTACK_SUMMON_LOOP );
		ResetIdealActivity( (Activity)ACT_NIHILANTH_ATTACK_SUMMON_LOOP );
		LaunchSummon();
		break;

	case TASK_NIHILANTH_SUMMON_ONLY_GATHER:
		SetIdealActivity( (Activity)ACT_NIHILANTH_ATTACK_SUMMON_LOOP );
		ResetIdealActivity( (Activity)ACT_NIHILANTH_ATTACK_SUMMON_LOOP );
		LaunchSummon();
		TaskComplete();
		break;

	case TASK_NIHILANTH_TELE_PROP:
		SetIdealActivity( (Activity)ACT_NIHILANTH_ATTACK_TELE_PROP_LOOP );
		ResetIdealActivity( (Activity)ACT_NIHILANTH_ATTACK_TELE_PROP_LOOP );
		LaunchTeleProps();
		break;

	case TASK_NIHILANTH_WAIT_TILL_DEATHS_EMBRACE:
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}
int CNPC_Nihilanth::SelectCombatSchedule( void )
{
	switch ( m_tNHState )
	{
#ifndef _MSC_VER
	case NH_STATE_PHASE1:
		return SelectCombatSchedule_Phase1();

	case NH_STATE_PHASE2:
		return SelectCombatSchedule_Phase2();

	case NH_STATE_PHASE3:
		return SelectCombatSchedule_Phase3();

	case NH_STATE_PHASE4:
		return SelectCombatSchedule_Phase4();
#endif

	case NH_STATE_HEAL:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
			SetHealth( sk_nihi_hp_max.GetInt() / 2 );
			if ( m_pShield )
			{
				m_pShield->SetHealth( sk_nihi_hp_shield.GetInt() / 2 );
			}
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 5.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 5.0f;
#endif
			return SCHED_NIHILANTH_DRAW_HEALTH;
		}
		break;

	case NH_STATE_ZAP1:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 10.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 10.0f;
#endif
			return SCHED_NIHILANTH_ZAP;
		}
		break;

	case NH_STATE_ZAP2:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 10.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 10.0f;
#endif
			return SCHED_NIHILANTH_ZAP_P2;
		}
		break;

	case NH_STATE_FINALFLASH:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 1000.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 1000.0f;
#endif
			return SCHED_NIHILANTH_FINAL_FLASH;
		}
		break;

	case NH_STATE_BALLZ1:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 3.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 3.0f;
#endif
			return SCHED_NIHILANTH_ENERGY_BALL_ATTACK;
		}
		break;

	case NH_STATE_BALLZ2:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 30.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 30.0f;
#endif
			return SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P2;
		}
		break;

	case NH_STATE_BALLZ3:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 20.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 20.0f;
#endif
			return SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P3;
		}
		break;

	case NH_STATE_SHOCKWAVE:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 40.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 40.0f;
#endif
			return SCHED_NIHILANTH_SHOCKWAVE_ATTACK;
		}
		break;

	case NH_STATE_MORTAR:
	case NH_STATE_MORTAR_2:
	case NH_STATE_MORTAR_3:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 2500.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 2500.0f;
#endif
			return SCHED_NIHILANTH_MORTAR_SIMPLE;
		}
		break;

	case NH_STATE_SUMMON:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 500.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 500.0f;
#endif
			return SCHED_NIHILANTH_SUMMON;
		}
		break;

	case NH_STATE_VORTEXSHIELD:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 500.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 500.0f;
#endif
			return SCHED_NIHILANTH_VORTEX_SHIELD;
		}
		break;

	case NH_STATE_TELE_PROPS:
	case NH_STATE_TELEPROPS_2:
	case NH_STATE_TELEPROPS_3:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 600.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 600.0f;
#endif
			return SCHED_NIHILANTH_TELE_PROP;
		}
		break;

	case NH_STATE_BALLZOUT:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 600.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 600.0f;
#endif
			return SCHED_NIHILANTH_BALLZ_OUT;
		}
		break;

	case NH_STATE_DROPMOON:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 600.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 600.0f;
#endif
			return SCHED_NIHILANTH_DROP_MOON;
		}
		break;

	case NH_STATE_BEAMSWIPE:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 600.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 600.0f;
#endif
			return SCHED_NIHILANTH_BEAM_SWIPE;
		}
		break;

	case NH_STATE_TELEKENESIS:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 100.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 100.0f;
#endif
			return SCHED_NIHILANTH_TELEKINESIS;
		}
		break;

	case NH_STATE_SUMMON_2:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 500.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 500.0f;
#endif
			return SCHED_NIHILANTH_SUMMON;
		}
		break;

	case NH_STATE_SUMMON_3:
		myParams.Reset();
		if ( gpGlobals->curtime > GetNextAttack() )
		{
#ifdef _MSC_VER
			SetNextAttack( gpGlobals->curtime + 500.0f );
#else
			m_flNextAttack = gpGlobals->curtime + 500.0f;
#endif
			return SCHED_NIHILANTH_SUMMON;
		}
		break;

#ifdef _MSC_VER
	case NH_STATE_PHASE1:
		return SelectCombatSchedule_Phase1();

	case NH_STATE_PHASE2:
		return SelectCombatSchedule_Phase2();

	case NH_STATE_PHASE3:
		return SelectCombatSchedule_Phase3();

	case NH_STATE_PHASE4:
		return SelectCombatSchedule_Phase4();

	case NH_STATE_ROCKBARRIER1:
		if ( gpGlobals->curtime > GetNextAttack() )
		{
			LaunchRockBarrier1();
			SetNextAttack( gpGlobals->curtime + 500.0f );
			return SCHED_IDLE_STAND;
		}
		break;

	case NH_STATE_ROCKBARRIER2:
		if ( gpGlobals->curtime > GetNextAttack() )
		{
			LaunchRockBarrier2();
			SetNextAttack( gpGlobals->curtime + 500.0f );
			return SCHED_IDLE_STAND;
		}
		break;
#else
	case NH_STATE_ROCKBARRIER2:
		if ( gpGlobals->curtime > m_flNextAttack )
		{
			LaunchRockBarrier2();
			m_flNextAttack = gpGlobals->curtime + 500.0f;
			return SCHED_IDLE_STAND;
		}
		break;

	case NH_STATE_ROCKBARRIER1:
		if ( gpGlobals->curtime > m_flNextAttack )
		{
			LaunchRockBarrier1();
			m_flNextAttack = gpGlobals->curtime + 500.0f;
			return SCHED_IDLE_STAND;
		}
		break;
#endif
	}

	return SCHED_IDLE_STAND;
}
int CNPC_Nihilanth::SelectCombatSchedule_Default( void )
{
	return SelectCombatSchedule_Phase3();
}
int CNPC_Nihilanth::SelectCombatSchedule_Phase1( void )
{
	if ( myParams.bCanFlinch )
	{
		myParams.bCanFlinch = false;
		return SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P3;
	}

	if ( HasCondition( COND_NIHI_INTERRUPT_HEAVY_DAMAGE ) )
	{
		ClearCondition( COND_SHIELD_DAMAGED_LIGHT );
		ClearCondition( COND_SHIELD_DAMAGED_HEAVY );
		myParams.nextFlinchTime = gpGlobals->curtime + sk_nihi_flinch_time_p1.GetFloat();
		myParams.bLatScheduleWasRelief = true;
		return SCHED_NIHILANTH_RELIEF_FLINCH;
	}

	if ( !myParams.bLatScheduleWasRelief && RandomInt( 0, 100 ) < 50 )
	{
		myParams.bLatScheduleWasRelief = true;
		switch ( RandomInt( 0, 3 ) )
		{
		case 2:
			return SCHED_NIHILANTH_RELIEF_SCARED;
		default:
			return SCHED_NIHILANTH_RELIEF_ANGER;
		}
	}

	if ( HasCondition( COND_ATK_CAMPING_COUNTER ) )
	{
		myParams.playerHealingTime = gpGlobals->curtime + sk_nihi_camp_player_heal_threshold.GetFloat();
		return SCHED_NIHILANTH_BALLZ_OUT;
	}

	myParams.bLatScheduleWasRelief = false;

	int nTotal = 0;
	int arrWeights[NIHI_WT_COUNT];
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
		arrWeights[i] = 0;

	if ( HasCondition( COND_ATK_BALLZ ) )
		arrWeights[NIHI_WT_BALLZ] += sk_nihi_p1_ballz_wt.GetInt();
	if ( HasCondition( COND_ATK_ZAP ) )
		arrWeights[NIHI_WT_ZAP] += sk_nihi_p1_zap_wt.GetInt();
	if ( HasCondition( COND_ATK_MORTAR ) && myParams.lastsched != NIHI_WT_MORTAR )
		arrWeights[NIHI_WT_MORTAR] += sk_nihi_p1_mortar_wt.GetInt();
	if ( HasCondition( COND_ATK_SUMMON ) )
		arrWeights[NIHI_WT_SUMMON] += sk_nihi_p1_summon_wt.GetInt();
	if ( HasCondition( COND_ATK_SHOCKWAVE ) )
		arrWeights[NIHI_WT_SHOCKWAVE] += sk_nihi_p1_shockwave_wt.GetInt();
	if ( HasCondition( COND_ATK_TELEKENESIS ) && IsThereTelekinesisPropsInMap( MAKE_STRING( "phyxprop" ) ) > 0 && myParams.lastsched != NIHI_WT_TELEKINESIS )
		arrWeights[NIHI_WT_TELEKINESIS] += sk_nihi_p1_tk_wt.GetInt();
	if ( HasCondition( COND_ATK_TELEPORT_PROPS ) && myParams.lastsched != NIHI_WT_TELEPROPS )
		arrWeights[NIHI_WT_TELEPROPS] += sk_nihi_p1_tp_wt.GetInt();

	int arrRanges[NIHI_WT_COUNT];
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
	{
		nTotal += arrWeights[i];
		arrRanges[i] = nTotal;
	}

	int nRand = RandomInt( 0, nTotal );
	int nSelected = -1;
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
	{
		if ( nRand < arrRanges[i] )
		{
			nSelected = i;
			break;
		}
	}

	myParams.lastsched = nSelected;

	switch ( nSelected )
	{
	case NIHI_WT_BALLZ:
		return SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P3;
	case NIHI_WT_ZAP:
		return SCHED_NIHILANTH_ZAP;
	case NIHI_WT_MORTAR:
		return SCHED_NIHILANTH_MORTAR_SIMPLE;
	case NIHI_WT_SUMMON:
		return SCHED_NIHILANTH_SUMMON;
	case NIHI_WT_SHOCKWAVE:
		return SCHED_NIHILANTH_SHOCKWAVE_ATTACK;
	case NIHI_WT_TELEKINESIS:
		return SCHED_NIHILANTH_TELEKINESIS;
	case NIHI_WT_TELEPROPS:
		return SCHED_NIHILANTH_TELE_PROP;
	}

	myParams.lastsched = -1;
	return SCHED_NIHILANTH_BEAM_SWIPE;
}
int CNPC_Nihilanth::SelectCombatSchedule_Phase2( void )
{
	if ( m_bForceIdle )
		return SCHED_IDLE_STAND;

	if ( IsCurSchedule( SCHED_NIHILANTH_DRAW_HEALTH ) && HasCondition( COND_NIHILANTH_PYLON_KILLED ) )
	{
		myParams.bLatScheduleWasRelief = true;
		myParams.arrAtks[NIHI_WT_HEALING].DoAttack();
		ClearCondition( COND_NIHILANTH_PYLON_KILLED );
		return SCHED_NIHILANTH_DRAW_HEALTH_INTERRUPT;
	}

	if ( HasCondition( COND_NIHI_INTERRUPT_HEAVY_DAMAGE ) )
	{
		myParams.bLatScheduleWasRelief = true;
		myParams.nextFlinchTime = gpGlobals->curtime + sk_nihi_flinch_time_p2.GetFloat();
		return SCHED_NIHILANTH_RELIEF_FLINCH;
	}

	if ( myParams.bPlayerDamaged && !myParams.bLatScheduleWasRelief )
	{
		myParams.bLatScheduleWasRelief = true;
		switch ( RandomInt( 0, 3 ) )
		{
		case 2:
			return SCHED_NIHILANTH_RELIEF_SCARED;
		default:
			return SCHED_NIHILANTH_RELIEF_ANGER;
		}
	}

	if ( HasCondition( COND_ATK_CAMPING_COUNTER ) )
	{
		myParams.playerHealingTime = gpGlobals->curtime + sk_nihi_camp_player_heal_threshold.GetFloat();
		return SCHED_NIHILANTH_BALLZ_OUT;
	}

	if ( m_bFirstHealInPhase2 ||
		( ( HasCondition( COND_NIHI_INTERRUPT_NEED_HEAL_URGENT ) || HasCondition( COND_ATK_HEALING ) ) &&
		  !IsCurSchedule( SCHED_NIHILANTH_DRAW_HEALTH ) && !IsCurSchedule( SCHED_NIHILANTH_DRAW_HEALTH_INTERRUPT ) && !IsCurSchedule( SCHED_NIHILANTH_SUMMON_AND_HEAL ) ) )
	{
		myParams.bLatScheduleWasRelief = true;
		return SCHED_NIHILANTH_DRAW_HEALTH;
	}

	myParams.bLatScheduleWasRelief = false;

	int nTotal = 0;
	int arrWeights[NIHI_WT_COUNT];
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
		arrWeights[i] = 0;

	if ( HasCondition( COND_ATK_BALLZ ) && myParams.lastsched != NIHI_WT_BALLZ )
		arrWeights[NIHI_WT_BALLZ] += sk_nihi_p2_ballz_wt.GetInt();
	if ( HasCondition( COND_ATK_MORTAR ) && myParams.lastsched != NIHI_WT_MORTAR )
		arrWeights[NIHI_WT_MORTAR] += sk_nihi_p2_mortar_wt.GetInt();
	if ( HasCondition( COND_ATK_SHOCKWAVE ) )
		arrWeights[NIHI_WT_SHOCKWAVE] += sk_nihi_p2_shockwave_wt.GetInt();
	if ( HasCondition( COND_ATK_BEAMSWIPE ) && myParams.lastsched != NIHI_WT_BEAMSWIPE )
		arrWeights[NIHI_WT_BEAMSWIPE] += sk_nihi_p2_bswipe_wt.GetInt();
	if ( HasCondition( COND_ATK_TELEKENESIS ) && IsThereTelekinesisPropsInMap( MAKE_STRING( "phyxprop" ) ) > 0 && myParams.lastsched != NIHI_WT_TELEKINESIS )
	{
		if ( m_listPylons.Count() <= 0 && myParams.lastsched == NIHI_WT_SUMMON && RandomInt( 0, 100 ) < 60 )
			return SCHED_NIHILANTH_TELEKINESIS;

		arrWeights[NIHI_WT_TELEKINESIS] += sk_nihi_p2_tk_wt.GetInt();
	}
	if ( HasCondition( COND_ATK_TELEPORT_PROPS ) && myParams.lastsched != NIHI_WT_TELEPROPS )
		arrWeights[NIHI_WT_TELEPROPS] += sk_nihi_p2_tp_wt.GetInt();

	int arrRanges[NIHI_WT_COUNT];
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
	{
		nTotal += arrWeights[i];
		arrRanges[i] = nTotal;
	}

	int nRand = RandomInt( 0, nTotal );
	int nSelected = -1;
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
	{
		if ( nRand < arrRanges[i] )
		{
			nSelected = i;
			break;
		}
	}

	myParams.lastsched = nSelected;

	switch ( nSelected )
	{
	case NIHI_WT_BALLZ:
		return SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P3;
	case NIHI_WT_ZAP:
		return SCHED_NIHILANTH_ZAP_P2;
	case NIHI_WT_MORTAR:
		return SCHED_NIHILANTH_MORTAR_SIMPLE_NOWAIT;
	case NIHI_WT_SUMMON:
		return SCHED_NIHILANTH_SUMMON;
	case NIHI_WT_SHOCKWAVE:
		return SCHED_NIHILANTH_SHOCKWAVE_ATTACK;
	case NIHI_WT_TELEKINESIS:
		return SCHED_NIHILANTH_TELEKINESIS;
	case NIHI_WT_TELEPROPS:
		return SCHED_NIHILANTH_TELE_PROP;
	case NIHI_WT_BEAMSWIPE:
		return SCHED_NIHILANTH_BEAM_SWIPE;
	}

	myParams.lastsched = -1;
	return SCHED_NIHILANTH_BEAM_SWIPE;
}
int CNPC_Nihilanth::SelectCombatSchedule_Phase3( void )
{
	if ( m_bForceIdle )
		return SCHED_IDLE_STAND;

	if ( m_bFirstShockwave )
	{
		myParams.NotifyAttackInternal( NIHI_WT_SHOCKWAVE, true );
		return SCHED_NIHILANTH_SHOCKWAVE_ATTACK_WAIT;
	}

	if ( m_bCanMortar2 )
	{
		myParams.NotifyAttackInternal( NIHI_WT_ZAP, true );
		return SCHED_NIHILANTH_FINAL_FLASH_WAIT;
	}

	if ( m_bCanMortar3 )
	{
		myParams.NotifyAttackInternal( NIHI_WT_MORTAR, true );
		return SCHED_NIHILANTH_MORTAR_SIMPLE_WAIT;
	}

	if ( m_bCanMortar )
	{
		myParams.NotifyAttackInternal( NIHI_WT_BEAMSWIPE, true );
		return SCHED_NIHILANTH_BEAM_SWIPE_WAIT;
	}

	if ( HasCondition( COND_ATK_VORTEX_SHIELD_URGENT ) )
	{
		myParams.bLatScheduleWasRelief = true;
		myParams.nextFlinchTime = gpGlobals->curtime + sk_nihi_flinch_time_p3.GetFloat();
		ClearCondition( COND_ATK_VORTEX_SHIELD );
		ClearCondition( COND_ATK_VORTEX_SHIELD_URGENT );
		myParams.NotifyAttackInternal( NIHI_WT_VORTEXSHIELD, true );
		return SCHED_NIHILANTH_VORTEX_SHIELD;
	}

	if ( HasCondition( COND_NIHI_INTERRUPT_HEAVY_DAMAGE ) )
	{
		myParams.bLatScheduleWasRelief = true;
		myParams.nextFlinchTime = gpGlobals->curtime + sk_nihi_flinch_time_p3.GetFloat();
		if ( myParams.nextFlinchTime < gpGlobals->curtime && RandomInt( 0, 100 ) < 60 )
			return SCHED_NIHILANTH_RELIEF_FLINCH;
	}

	if ( HasCondition( COND_NIHI_TAUNT ) && !myParams.bLatScheduleWasRelief && RandomInt( 0, 100 ) < 70 )
	{
		ClearCondition( COND_NIHI_TAUNT );
		myParams.bLatScheduleWasRelief = true;
		int nR = RandomInt( 0, 10 );
		return ( nR >= 0 && nR < 5 ) ? SCHED_NIHILANTH_RELIEF_LAUGH : SCHED_NIHILANTH_RELIEF_TAUNT;
	}

	if ( HasCondition( COND_ATK_CAMPING_COUNTER ) )
	{
		myParams.NotifyAttackInternal( NIHI_WT_CAMP, true );
		myParams.playerHealingTime = gpGlobals->curtime + sk_nihi_camp_player_heal_threshold.GetFloat();
		return SCHED_NIHILANTH_BALLZ_OUT;
	}

	if ( myParams.nextAttackTime > gpGlobals->curtime )
	{
		myParams.bLatScheduleWasRelief = true;
		if ( IsCurSchedule( SCHED_NIHILANTH_RELIEF_QUICK_BREAK1 ) )
			return SCHED_NIHILANTH_RELIEF_QUICK_BREAK2;
		else if ( IsCurSchedule( SCHED_NIHILANTH_RELIEF_QUICK_BREAK2 ) )
			return SCHED_NIHILANTH_RELIEF_QUICK_BREAK1;
		else
			return RandomInt( 0, 100 ) > 60 ? SCHED_NIHILANTH_RELIEF_QUICK_BREAK1 : SCHED_NIHILANTH_RELIEF_QUICK_BREAK2;
	}

	myParams.bLatScheduleWasRelief = false;

	if ( IsCurSchedule( SCHED_NIHILANTH_BEAM_SWIPE ) && myParams.arrAtksBlocked[NIHI_WT_MORTAR] == 0 && RandomInt( 0, 100 ) < 40 && myParams.arrAtks[NIHI_WT_MORTAR].CanAttack( gpGlobals->curtime ) )
	{
		myParams.NotifyAttackInternal( NIHI_WT_MORTAR, true );
		return SCHED_NIHILANTH_MORTAR_SIMPLE_NOWAIT;
	}

	if ( IsCurSchedule( SCHED_NIHILANTH_MORTAR_SIMPLE_NOWAIT ) )
	{
		if ( myParams.arrAtksBlocked[NIHI_WT_BARRIERS] == 0 && RandomInt( 0, 100 ) < 50 && myParams.arrAtks[NIHI_WT_BARRIERS].CanAttack( gpGlobals->curtime ) )
		{
			LaunchBarriers();
		}
	}

	if ( IsCurSchedule( SCHED_NIHILANTH_MORTAR_SIMPLE_NOWAIT ) && myParams.arrAtksBlocked[NIHI_WT_BEAMSWIPE] == 0 && RandomInt( 0, 100 ) < 30 && myParams.arrAtks[NIHI_WT_BEAMSWIPE].CanAttack( gpGlobals->curtime ) )
	{
		myParams.NotifyAttackInternal( NIHI_WT_BEAMSWIPE, true );
		return SCHED_NIHILANTH_BEAM_SWIPE;
	}

	if ( IsCurSchedule( SCHED_NIHILANTH_MORTAR_SIMPLE_NOWAIT ) && myParams.arrAtksBlocked[NIHI_WT_ZAP] == 0 && RandomInt( 0, 100 ) < 30 && myParams.arrAtks[NIHI_WT_ZAP].CanAttack( gpGlobals->curtime ) )
	{
		myParams.NotifyAttackInternal( NIHI_WT_ZAP, true );
		return SCHED_NIHILANTH_FINAL_FLASH;
	}

	int nTotal = 0;
	int arrWeights[NIHI_WT_COUNT];
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
		arrWeights[i] = 0;

	if ( HasCondition( COND_ATK_BALLZ ) && myParams.arrAtksBlocked[NIHI_WT_BALLZ] == 0 )
		arrWeights[NIHI_WT_BALLZ] += sk_nihi_p3_ballz_wt.GetInt();
	if ( HasCondition( COND_ATK_ZAP ) && myParams.lastsched != NIHI_WT_ZAP && myParams.arrAtksBlocked[NIHI_WT_ZAP] == 0 )
		arrWeights[NIHI_WT_ZAP] += sk_nihi_p3_zap_wt.GetInt();
	if ( HasCondition( COND_ATK_MORTAR ) && myParams.lastsched != NIHI_WT_MORTAR && myParams.arrAtksBlocked[NIHI_WT_MORTAR] == 0 )
		arrWeights[NIHI_WT_MORTAR] += sk_nihi_p3_mortar_wt.GetInt();
	if ( HasCondition( COND_ATK_SHOCKWAVE ) && myParams.arrAtksBlocked[NIHI_WT_SHOCKWAVE] == 0 )
		arrWeights[NIHI_WT_SHOCKWAVE] += sk_nihi_p3_shockwave_wt.GetInt();
	if ( HasCondition( COND_ATK_VORTEX_SHIELD ) && myParams.lastsched != NIHI_WT_VORTEXSHIELD && myParams.arrAtksBlocked[NIHI_WT_VORTEXSHIELD] == 0 )
		arrWeights[NIHI_WT_VORTEXSHIELD] += sk_nihi_p3_vs_wt.GetInt();
	if ( HasCondition( COND_ATK_TELEKENESIS ) && myParams.arrAtksBlocked[NIHI_WT_TELEKINESIS] == 0 )
		arrWeights[NIHI_WT_TELEKINESIS] += sk_nihi_p3_tk_wt.GetInt();
	if ( HasCondition( COND_ATK_TELEPORT_PROPS ) && myParams.lastsched != NIHI_WT_TELEPROPS && myParams.arrAtksBlocked[NIHI_WT_TELEPROPS] == 0 )
		arrWeights[NIHI_WT_TELEPROPS] += sk_nihi_p3_tp_wt.GetInt();
	if ( HasCondition( COND_ATK_BEAMSWIPE ) && myParams.lastsched != NIHI_WT_BEAMSWIPE )
		arrWeights[NIHI_WT_BEAMSWIPE] += sk_nihi_p3_bswipe_wt.GetInt();

	int arrRanges[NIHI_WT_COUNT];
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
	{
		nTotal += arrWeights[i];
		arrRanges[i] = nTotal;
	}

	int nRand = RandomInt( 0, nTotal );
	int nSelected = -1;
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
	{
		if ( nRand < arrRanges[i] )
		{
			nSelected = i;
			break;
		}
	}

	myParams.lastsched = nSelected;
	ClearCondition( COND_ATK_VORTEX_SHIELD );

	switch ( nSelected )
	{
	case NIHI_WT_BALLZ:
		myParams.NotifyAttackInternal( NIHI_WT_BALLZ, true );
		return SCHED_NIHILANTH_ENERGY_BALL_ATTACK_P3;

	case NIHI_WT_ZAP:
		if ( RandomInt( 0, 100 ) < 40 && NIHI_ATK_AVAILABLE( NIHI_WT_BARRIERS ) )
		{
			LaunchBarriers();
		}
		myParams.NotifyAttackInternal( NIHI_WT_ZAP, true );
		return SCHED_NIHILANTH_FINAL_FLASH;

	case NIHI_WT_MORTAR:
		if ( RandomInt( 0, 100 ) < 80 && NIHI_ATK_AVAILABLE( NIHI_WT_BARRIERS ) )
		{
			LaunchBarriers();
		}
		myParams.NotifyAttackInternal( NIHI_WT_MORTAR, true );
		return SCHED_NIHILANTH_MORTAR_SIMPLE_NOWAIT;

	case NIHI_WT_SHOCKWAVE:
		myParams.NotifyAttackInternal( NIHI_WT_SHOCKWAVE, true );
		return SCHED_NIHILANTH_SHOCKWAVE_ATTACK;

	case NIHI_WT_VORTEXSHIELD:
		ClearCondition( COND_ATK_VORTEX_SHIELD );
		ClearCondition( COND_ATK_VORTEX_SHIELD_URGENT );
		myParams.NotifyAttackInternal( NIHI_WT_VORTEXSHIELD, true );
		return SCHED_NIHILANTH_VORTEX_SHIELD;

	case NIHI_WT_TELEKINESIS:
		myParams.NotifyAttackInternal( NIHI_WT_TELEKINESIS, true );
		return SCHED_NIHILANTH_TELEKINESIS;

	case NIHI_WT_TELEPROPS:
		if ( RandomInt( 0, 100 ) < 40 && NIHI_ATK_AVAILABLE( NIHI_WT_BARRIERS ) )
		{
			LaunchBarriers();
		}
		myParams.NotifyAttackInternal( NIHI_WT_TELEPROPS, true );
		return SCHED_NIHILANTH_TELE_PROP;

	case NIHI_WT_BEAMSWIPE:
		myParams.NotifyAttackInternal( NIHI_WT_BEAMSWIPE, true );
		return SCHED_NIHILANTH_BEAM_SWIPE;
	}

	myParams.lastsched = -1;
	myParams.NotifyAttackInternal( NIHI_WT_BEAMSWIPE, true );
	if ( RandomInt( 0, 100 ) < 30 )
		return SCHED_NIHILANTH_BEAM_SWIPE;
	return SCHED_NIHILANTH_RELIEF_ANGER;
}
void CNPC_Nihilanth::SelectCombatSchedule_Phase4_Think( void )
{
	if ( HasCondition( COND_ATK_CAMPING_COUNTER ) )
	{
		myParams.NotifyAttackInternal( NIHI_WT_CAMP, true );
		myParams.playerHealingTime = gpGlobals->curtime + sk_nihi_camp_player_heal_threshold.GetFloat();
		LaunchBallzOut();
		return;
	}

	myParams.bLatScheduleWasRelief = false;

	if ( IsCurSchedule( SCHED_NIHILANTH_MORTAR_SIMPLE ) && RandomInt( 0, 100 ) < 50 && NIHI_ATK_AVAILABLE( NIHI_WT_BARRIERS ) )
	{
		m_OnBarrierRequest.FireOutput( this, this );
		return;
	}

	int nTotal = 0;
	int arrWeights[NIHI_WT_COUNT];
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
		arrWeights[i] = 0;

	if ( HasCondition( COND_ATK_MORTAR ) && myParams.lastsched != NIHI_WT_MORTAR && myParams.arrAtksBlocked[NIHI_WT_MORTAR] == 0 )
		arrWeights[NIHI_WT_MORTAR] += sk_nihi_p4_mortar_wt.GetInt();
	if ( HasCondition( COND_ATK_SHOCKWAVE ) && myParams.arrAtksBlocked[NIHI_WT_SHOCKWAVE] == 0 )
		arrWeights[NIHI_WT_SHOCKWAVE] += sk_nihi_p4_shockwave_wt.GetInt();
	if ( HasCondition( COND_ATK_TELEKENESIS ) && myParams.arrAtksBlocked[NIHI_WT_TELEKINESIS] == 0 )
		arrWeights[NIHI_WT_TELEKINESIS] += sk_nihi_p4_tk_wt.GetInt();
	if ( HasCondition( COND_ATK_TELEPORT_PROPS ) && myParams.lastsched != NIHI_WT_TELEPROPS && myParams.arrAtksBlocked[NIHI_WT_TELEPROPS] == 0 )
		arrWeights[NIHI_WT_TELEPROPS] += sk_nihi_p4_tp_wt.GetInt();
	if ( HasCondition( COND_ATK_CAMPING_COUNTER ) && myParams.lastsched != NIHI_WT_CAMP && myParams.arrAtksBlocked[NIHI_WT_CAMP] == 0 )
		arrWeights[NIHI_WT_CAMP] += sk_nihi_p4_camp_wt.GetInt();

	int arrRanges[NIHI_WT_COUNT];
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
	{
		nTotal += arrWeights[i];
		arrRanges[i] = nTotal;
	}

	int nRand = RandomInt( 0, nTotal );
	int nSelected = -1;
	for ( int i = 0; i < NIHI_WT_COUNT; i++ )
	{
		if ( nRand < arrRanges[i] )
		{
			nSelected = i;
			break;
		}
	}

	myParams.lastsched = nSelected;

	switch ( nSelected )
	{
	case NIHI_WT_MORTAR:
		if ( RandomInt( 0, 100 ) < 80 && NIHI_ATK_AVAILABLE( NIHI_WT_BARRIERS ) )
		{
			m_OnBarrierRequest.FireOutput( this, this );
		}
		myParams.NotifyAttackInternal( NIHI_WT_MORTAR, true );
		myParams.nextAttackTime = gpGlobals->curtime;
		LaunchMortars();
		return;

	case NIHI_WT_SHOCKWAVE:
		myParams.NotifyAttackInternal( NIHI_WT_SHOCKWAVE, true );
		myParams.nextAttackTime = gpGlobals->curtime + 1.0f;
		LaunchShockwave();
		return;

	case NIHI_WT_TELEKINESIS:
		LaunchTelekinesis();
		return;

	case NIHI_WT_TELEPROPS:
		{
			if ( RandomInt( 0, 100 ) < 40 && NihiCheckBarrierAvailable( myParams ) == 0 )
			{
				m_OnBarrierRequest.FireOutput( this, this );
			}
			int nCount = RandomInt( m_TelePropData.nMin, m_TelePropData.nMax );
			TelePropGatherNodes();
			TelePropWave( nCount + 10, nCount, m_TelePropData.fRadius, m_TelePropData );
		}
		return;

	case NIHI_WT_CAMP:
		LaunchBallzOut();
		return;

	default:
		myParams.lastsched = -1;
		LaunchBallzOut();
		return;
	}
}
int CNPC_Nihilanth::ExecuteHealingFromPylons( void )
{
	int nResult = -1;
	float flHeal = 0;
	float flShieldHeal = 0;
	for ( int i = 0; i < m_listPylons.Count(); i++ )
	{
		CNPC_NihilanthPylon *pPylon = m_listPylons[i];
		if ( pPylon )
		{
#ifdef _MSC_VER
			nResult = 1;

			if ( pPylon->ShouldHealNihi() )
			{
				flHeal += gpGlobals->frametime * sk_nihi_single_pylon_healing_nihi.GetFloat();
			}
#else
			if ( pPylon->ShouldHealNihi() )
			{
				flHeal += gpGlobals->frametime * sk_nihi_single_pylon_healing_nihi.GetFloat();
			}

			nResult = 1;
#endif

			if ( pPylon->ShouldHealShield() )
			{
				flShieldHeal += gpGlobals->frametime * sk_nihi_single_pylon_healing_shield.GetFloat();
			}
		}
	}

#ifdef _MSC_VER
	bool bShieldHealing = true;
	if ( m_pShield )
	{
		if ( flShieldHeal > 0 )
		{
			if ( !( m_pShield->GetHealth() >= sk_nihi_hp_shield_phase2.GetFloat() ) )
			{
				bShieldHealing = true;
				RepairShield( flShieldHeal );
			}
			else
			{
				bShieldHealing = false;
			}
		}
	}
	else
	{
		bShieldHealing = false;
	}

	bool bHealing;
	if ( flHeal > 0 && !( GetHealth() >= sk_nihi_hp_max_phase2.GetFloat() ) )
	{
		bHealing = true;
		TakeHealth( flHeal, DMG_GENERIC );
	}
	else
	{
		bHealing = false;
	}

	if ( nResult >= 0 )
	{
		if ( bShieldHealing || bHealing )
			nResult = 1;
		else
			nResult = gpGlobals->curtime < m_fHealTime;
	}
#else
	bool bShieldHealing = false;
	if ( m_pShield )
	{
		if ( flShieldHeal > 0 )
		{
			if ( m_pShield->GetHealth() >= sk_nihi_hp_shield_phase2.GetFloat() )
			{
				bShieldHealing = false;
			}
			else
			{
				RepairShield( flShieldHeal );
				bShieldHealing = true;
			}
		}
		else
		{
			bShieldHealing = true;
		}
	}

	bool bHealing = false;
	if ( flHeal > 0 )
	{
		if ( m_iHealth >= sk_nihi_hp_max_phase2.GetFloat() )
		{
			bHealing = false;
		}
		else
		{
			TakeHealth( flHeal, DMG_GENERIC );
			bHealing = true;
		}
	}

	if ( nResult != -1 )
	{
		if ( bHealing || bShieldHealing )
			nResult = 1;
		else
			nResult = gpGlobals->curtime < m_fHealTime;
	}
#endif

	return nResult;
}
void CNPC_Nihilanth::LaunchEnergyBall( int iAttachment, BMDetenatorID iID )
{
	Vector vecSrc;
	if ( !GetAttachment( iAttachment, vecSrc ) )
	{
		vecSrc = GetAbsOrigin();
		DevMsg( "Attachment point %d missing for npc_nihilanth!\n", iAttachment );
	}

	float flAngularSpeed;
	if ( iID == DETENATOR_ELECTRIC_BALL_LARGE_2 || iID == DETENATOR_ELECTRIC_BALL_LARGE )
	{
		flAngularSpeed = 750.0f;
	}
	else
	{
		flAngularSpeed = 720.0f;
	}

	Vector vecPredicted, vecEnemyPredicted;
	UTIL_PredictedPosition( this, 0.35f, &vecPredicted );
	UTIL_PredictedPosition( GetEnemy(), 0.35f, &vecEnemyPredicted );

	if ( GetEnemy() )
	{
		Vector vecLead = vecEnemyPredicted - GetEnemy()->GetAbsOrigin();
		Vector vecDir = GetEnemy()->BodyTarget( vecPredicted, true ) + vecLead - vecSrc;
		VectorNormalize( vecDir );
		vecDir += RandomVector( -5.0625f, 5.0625f );

		QAngle angAngles;
		VectorAngles( vecDir, angAngles );
		angAngles = angAngles + RandomAngle( -5.0f, 5.0f );

		AngularImpulse angVelocity = RandomAngularImpulse( -flAngularSpeed, flAngularSpeed );

		float flSpeed = sk_detenator_energy_max_speed.GetFloat() * 0.125f;
		DevMsg( "initialispeed for a ball: %f\n", flSpeed );
		Vector vecVelocity = vecDir * flSpeed;
		DevMsg( "Initial velocity %f %f %f\n", vecVelocity.x, vecVelocity.y, vecVelocity.z );

		CBlackMesaBaseDetonator *pBall = CBlackMesaBaseDetonator::Create( iID, vecSrc, angAngles, vecVelocity, angVelocity, this );
		if ( pBall )
		{
			variant_t value;
			value.SetEntity( GetEnemy() );
			pBall->AcceptInput( "SetTarget", this, this, value, 0 );
			pBall->SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
#ifdef PLATFORM_64BITS
			pBall->m_flTrackDrag = 0.4f;
#else
			*(float *)( (byte *)pBall + 0x4dc ) = 0.4f;	// m_flTrackDrag, protected in CBlackMesaBaseDetonator
#endif
		}

		myParams.arrAtks[NIHI_WT_BALLZ].DoAttack( 3.0f );
	}
}
void CNPC_Nihilanth::LaunchEnergyBallzPhase3( int iAttachment, int iIndex )
{
	static NihiBallzParams_t tempParams;
	tempParams.ballType = 0;
	tempParams.m_fScale = 1.0f;
	tempParams.m_fActivationDelay = 0;
	tempParams.m_nActualExplosionType = 0;
	tempParams.m_fExplosionDmg = sk_nihi_ballz3_explosion_dmg.GetFloat();
	if ( m_tNHState == NH_STATE_PHASE1 )
	{
		tempParams.m_fExplosionDmg = sk_nihi_ballz3_explosion_dmg_p1.GetFloat();
	}
	else if ( m_tNHState == NH_STATE_PHASE2 )
	{
		tempParams.m_fExplosionDmg = sk_nihi_ballz3_explosion_dmg_p2.GetFloat();
	}
	tempParams.m_fExplosionDelay = 0;
	tempParams.m_fExplosionRadius = 0;
	tempParams.m_bDamageOverTime = false;
	tempParams.m_fDOTDamage = 0;
	tempParams.m_fDOTDamageRadius = 0;
	tempParams.m_pTarget = GetEnemy();
	tempParams.m_vecVelocity = vec3_origin;

	QAngle angDir;
	Vector vecDir = tempParams.m_pTarget->GetAbsOrigin() - GetAbsOrigin();
	VectorNormalize( vecDir );
	VectorAngles( vecDir, angDir );
	Vector vecUp, vecRight;
	AngleVectors( angDir, &vecDir, &vecRight, &vecUp );

	switch ( iIndex )
	{
	case 1:
		tempParams.m_vecVelocity = vecRight * sk_nihi_ballz3_extraballz_pushout_dist_side.GetFloat();
		break;

	case 2:
		tempParams.m_vecVelocity = -vecRight * sk_nihi_ballz3_extraballz_pushout_dist_side.GetFloat();
		break;

	case 3:
		tempParams.m_vecVelocity = vecUp * sk_nihi_ballz3_extraballz_pushout_dist_vert.GetFloat();
		break;

	case 4:
		tempParams.m_vecVelocity = -vecUp * sk_nihi_ballz3_extraballz_pushout_dist_vert.GetFloat();
		break;
	}

	switch ( m_tNHState )
	{
	case NH_STATE_PHASE1:
	case NH_STATE_BALLZ1:
		tempParams.m_fPredictionTime = sk_nihi_ballz3_prediction_time_p1.GetFloat();
		tempParams.m_fVelocityTime = sk_nihi_ballz3_velocity_time_p1.GetFloat();
		break;

	case NH_STATE_PHASE2:
	case NH_STATE_BALLZ2:
		tempParams.m_fPredictionTime = sk_nihi_ballz3_prediction_time_p2.GetFloat();
		tempParams.m_fVelocityTime = sk_nihi_ballz3_velocity_time_p2.GetFloat();
		break;

	default:
		tempParams.m_fPredictionTime = sk_nihi_ballz3_prediction_time.GetFloat();
		tempParams.m_fVelocityTime = sk_nihi_ballz3_velocity_time.GetFloat();
		break;
	}

	Vector vecSrc = GetAbsOrigin();
	QAngle angSrc = GetAbsAngles();
	if ( !GetAttachment( iAttachment, vecSrc, angSrc ) )
	{
		Warning( "Nihi::ShootEnergyBallzPhase3 Cant Fetch pos from Attachment - %d", iAttachment );
	}

	if ( iIndex == 5 )
	{
#ifdef _MSC_VER
		tempParams.m_bNotifyNihi = true;
		tempParams.m_nAttackType = NIHI_WT_BALLZ;
		myParams.nextAttackTime = 0;
		myParams.arrAtks[NIHI_WT_BALLZ].DoAttack( tempParams.m_fVelocityTime + tempParams.m_fActivationDelay );
#else
		float flDuration = tempParams.m_fActivationDelay + tempParams.m_fVelocityTime;
		myParams.nextAttackTime = 0;
		tempParams.m_bNotifyNihi = true;
		tempParams.m_nAttackType = NIHI_WT_BALLZ;
		myParams.arrAtks[NIHI_WT_BALLZ].fNextTime = gpGlobals->curtime + myParams.arrAtks[NIHI_WT_BALLZ].fCoolDownMin;
		myParams.arrAtks[NIHI_WT_BALLZ].listTimes.AddToTail( flDuration + gpGlobals->curtime + myParams.arrAtks[NIHI_WT_BALLZ].fCoolDown );
#endif
	}

	CNihiBallz::Shoot( this, vecSrc, tempParams );
}
void CNPC_Nihilanth::LaunchBallzOut( void )
{
	static NihiBallzParams_t tempParams;

	Vector vecDir = vec3_origin;
	float flYaw = 0;
	if ( GetEnemy() )
	{
		vecDir = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
		vecDir.z = 0;
		VectorNormalize( vecDir );

		QAngle angDir;
		VectorAngles( vecDir, angDir );
		flYaw = angDir.y;
	}

	for ( int i = 0; i < 24; i++ )
	{
		float flRad = DEG2RAD( (int)( i * 15.0f + flYaw ) );
		float flCos = cosf( flRad );
		float flSin = sinf( flRad );
		Vector vecPos( flCos, flSin, 0.0f );
		vecPos *= 600.0f;
		vecPos += GetAbsOrigin();
		if ( myParams.bPlayerInHealingPool )
			vecPos.z -= sk_nihi_ballzout_z_offset_healingpool.GetFloat();
		else
			vecPos.z -= sk_nihi_ballzout_z_offset.GetFloat();

		Vector vecVelocity = vecPos - GetAbsOrigin();
		vecVelocity.z = 0;
		VectorNormalize( vecVelocity );

		tempParams.ballType = 5;
		tempParams.m_fScale = 1.0f;
		tempParams.m_fActivationDelay = sk_nihi_ballzout_activation_delay.GetFloat();
		tempParams.m_nActualExplosionType = 0;
		tempParams.m_fExplosionDmg = 0;
		tempParams.m_fExplosionRadius = 0;
		tempParams.m_bDamageOverTime = true;
		if ( m_tNHState == NH_STATE_PHASE4 )
		{
			tempParams.m_fExplosionDelay = sk_nihi_ballzout_aoe_ttl_p4.GetFloat();
			tempParams.m_fDOTDamage = sk_nihi_ballzout_dmg_over_time_p4.GetFloat();
			tempParams.m_fDOTDamageRadius = sk_nihi_ballzout_dmg_radius_p4.GetFloat();
		}
		else
		{
			tempParams.m_fExplosionDelay = sk_nihi_ballzout_aoe_ttl.GetFloat();
			tempParams.m_fDOTDamage = sk_nihi_ballzout_dmg_over_time.GetFloat();
			tempParams.m_fDOTDamageRadius = sk_nihi_ballzout_dmg_radius.GetFloat();
		}
		tempParams.m_pTarget = GetEnemy();
		tempParams.m_fPredictionTime = sk_nihi_ballzout_prediction_time.GetFloat();
		tempParams.m_fVelocityTime = sk_nihi_ballzout_velocity_time.GetFloat();
		tempParams.m_vecVelocity = vecVelocity;
		CNihiBallz::Shoot( this, vecPos, tempParams );

		myParams.nextAttackTime = 0;
		myParams.arrAtks[NIHI_WT_CAMP].DoAttack( tempParams.m_fVelocityTime + tempParams.m_fActivationDelay + tempParams.m_fExplosionDelay );
	}
}
void CNPC_Nihilanth::DispelAttack( void )
{
	CBroadcastRecipientFilter filter;
	te->BeamRingPoint( filter, 0.0, GetAbsOrigin(), 64, 800, m_nLightningSprite, 0, 0, 2, 0.1f, 128, 0, 0, 255, 255, 225, 32, 0, FBEAM_FADEOUT );
	te->BeamRingPoint( filter, 0.0, GetAbsOrigin() + Vector( 0, 0, 16 ), 64, 800, m_nLightningSprite, 0, 0, 2, 0.2f, 64, 0, 0, 255, 255, 225, 200, 0, FBEAM_FADEOUT );

	CEffectData data;
	data.m_vOrigin = GetAbsOrigin();
	DispatchEffect( "NihilanthDispel", data );
}
void CNPC_Nihilanth::LaunchZapBeam( void )
{
	if ( !GetEnemy() )
		return;

	Vector vecSrc = GetAbsOrigin() + GetViewOffset();
	Vector vecEnd = GetEnemy()->GetAbsOrigin();

	trace_t tr;
	UTIL_TraceHull( vecSrc, vecEnd, -Vector( 4, 4, 4 ), Vector( 4, 4, 4 ), MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

	EntityMessageBegin( this, true );
		WRITE_BYTE( 0 );
		WRITE_LONG( entindex() );
		WRITE_VEC3COORD( vecEnd );
	MessageEnd();

	UTIL_ScreenShake( tr.endpos, 20.0f, 150.0f, 1.0f, 1250.0f, SHAKE_START );

	CTakeDamageInfo info( this, this, 50.0f, DMG_BLAST );
	g_pGameRules->RadiusDamage( info, tr.endpos, 100.0f, CLASS_NONE, NULL );

	DebugDrawLine( GetAbsOrigin(), tr.endpos, 0, 255, 0, false, 0.5f );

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
}
void CNPC_Nihilanth::LaunchZapBeamStorm( float flAccuracy )
{
	if ( !GetEnemy() )
		return;

	Vector vecSrc = GetAbsOrigin() + GetViewOffset();

	float flInaccuracy = Max( 0.0f, sk_nihi_zapstorm_initial_inaccuracy.GetFloat() - flAccuracy );
	Vector vecSpread;
	vecSpread.x = RandomFloat( -1.0f, 1.0f ) * flInaccuracy;
	vecSpread.y = RandomFloat( -1.0f, 1.0f ) * flInaccuracy;
	vecSpread.z = RandomFloat( -1.0f, 1.0f ) * flInaccuracy;
	Vector vecEnd = GetEnemy()->GetAbsOrigin() + vecSpread;

	trace_t tr;
	UTIL_TraceHull( vecSrc, vecEnd, -Vector( 4, 4, 4 ), Vector( 4, 4, 4 ), MASK_SHOT, this, BMSCOLLISION_GROUP_NIHILANTH, &tr );

	EntityMessageBegin( this, true );
		WRITE_BYTE( 0 );
		WRITE_LONG( entindex() );
		WRITE_VEC3COORD( vecEnd );
	MessageEnd();

	UTIL_ScreenShake( tr.endpos, 20.0f, 150.0f, 1.0f, 312.5f, SHAKE_START );

	CTakeDamageInfo info( this, this, sk_nihi_zapstorm_blast_damage.GetFloat(), DMG_BLAST );
	g_pGameRules->RadiusDamage( info, tr.endpos, sk_nihi_zapstorm_blast_radius.GetFloat(), CLASS_ALIEN_MONSTER, NULL );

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
}
void CNPC_Nihilanth::LaunchBeamSwipe( void )
{
	if ( !GetEnemy() )
		return;

	static NihiBallzParams_t tempParams;

	bool bReduced = false;
	if ( m_tNHState == NH_STATE_PHASE1 || m_tNHState == NH_STATE_PHASE2 )
	{
		for ( int i = 1; i >= 0; i-- )
		{
			Vector vecOrigin = GetAbsOrigin();
			QAngle angAttachment;
			GetAttachment( i == 0 ? m_arrBeamIndex[1] : m_arrBeamIndex[0], vecOrigin, angAttachment );

			Vector vecDir = ( GetEnemy()->GetAbsOrigin() + Vector( 0, 0, 10 ) ) - vecOrigin;
			VectorNormalize( vecDir );
			QAngle angDir;
			VectorAngles( vecDir, Vector( 0, 1, 0 ), angDir );

			int nSign = ( i == 0 ) ? 1.0f : -1.0f;
			float flScale = nSign;
			if ( !bReduced && ( RandomInt( 0, 100 ) < 50 || i == 0 ) )
			{
				bReduced = true;
				flScale = nSign * 0.3f;
			}

			float flPitchOffset = sk_nihi_bs_move_offset_pitch.GetFloat() * RandomFloat( 0.25f, 1.0f ) * flScale;
			float flYawOffset = nSign * sk_nihi_bs_move_offset_yaw.GetFloat();

			QAngle angBeam = angDir;
			angBeam.x -= flPitchOffset;
			angBeam.y -= flYawOffset * 0.75f;
			angBeam.x = AngleNormalizePositive( angBeam.x );
			angBeam.y = AngleNormalizePositive( angBeam.y );

			tempParams.m_bRightHand = !i;
			tempParams.ballType = 8;
			tempParams.m_fScale = 1.0f;
			tempParams.m_fActivationDelay = sk_nihi_bs_time_to_activate.GetFloat() + i * sk_nihi_bs_time_to_activate_diff.GetFloat();
			tempParams.m_nActualExplosionType = 0;
			tempParams.m_fExplosionDmg = 0;
			tempParams.m_fExplosionDelay = sk_nihi_bs_time_to_live.GetFloat();
			tempParams.m_fExplosionRadius = 0;
			tempParams.m_bDamageOverTime = true;
			tempParams.m_fDOTDamage = sk_nihi_bs_damage_over_time.GetFloat();
			tempParams.m_fDOTDamageRadius = 0;
			tempParams.m_pTarget = GetEnemy();
			tempParams.m_fPredictionTime = 0;
			tempParams.m_fVelocityTime = 0;
			tempParams.m_vecVelocity = Vector( ( flPitchOffset * 2 ) / tempParams.m_fExplosionDelay, ( flYawOffset * 2 ) / tempParams.m_fExplosionDelay, 0 );

			if ( i == 0 )
			{
				tempParams.m_bNotifyNihi = true;
				tempParams.m_nAttackType = NIHI_WT_BEAMSWIPE;
			}
			if ( i == 0 || i == 1 )
			{
				tempParams.m_bBeamSounds = true;
			}

			CNihiBallz *pBall = CNihiBallz::Shoot( this, vecOrigin, tempParams );
			pBall->SetAbsAngles( angBeam );
		}
	}
	else
	{
		for ( int i = 1; i >= 0; i-- )
		{
			Vector vecOrigin = GetAbsOrigin();
			QAngle angAttachment;
			GetAttachment( i == 0 ? m_arrBeamIndex[1] : m_arrBeamIndex[0], vecOrigin, angAttachment );

			Vector vecDir = ( GetEnemy()->GetAbsOrigin() + Vector( 0, 0, 10 ) ) - vecOrigin;
			VectorNormalize( vecDir );
			QAngle angDir;
			VectorAngles( vecDir, Vector( 0, 1, 0 ), angDir );

			int nSign = ( i == 0 ) ? 1.0f : -1.0f;
			float flScale = nSign;
			if ( !bReduced && ( RandomInt( 0, 100 ) < 50 || i == 0 ) )
			{
				bReduced = true;
				flScale = 0.0f;
			}

			float flPitchOffset = ( nSign * 0.5f ) * sk_nihi_bs_move_offset_pitch_p3.GetFloat() * flScale;
			float flYawOffset = sk_nihi_bs_move_offset_yaw.GetFloat() * nSign;

			QAngle angBeam = angDir;
			angBeam.x -= flPitchOffset;
			angBeam.y -= flYawOffset * 0.75f;
			angBeam.x = AngleNormalizePositive( angBeam.x );
			angBeam.y = AngleNormalizePositive( angBeam.y );

			tempParams.m_bRightHand = !i;
			tempParams.ballType = 8;
			tempParams.m_fScale = 1.0f;
			tempParams.m_fActivationDelay = sk_nihi_bs_time_to_activate.GetFloat() + i * sk_nihi_bs_time_to_activate_diff.GetFloat();
			tempParams.m_nActualExplosionType = 0;
			tempParams.m_fExplosionDmg = 0;
			tempParams.m_fExplosionDelay = sk_nihi_bs_time_to_live.GetFloat();
			tempParams.m_fExplosionRadius = 0;
			tempParams.m_bDamageOverTime = true;
			tempParams.m_fDOTDamage = sk_nihi_bs_damage_over_time.GetFloat();
			tempParams.m_fDOTDamageRadius = 0;
			tempParams.m_pTarget = GetEnemy();
			tempParams.m_fPredictionTime = 0;
			tempParams.m_fVelocityTime = 0;
			tempParams.m_vecVelocity = Vector( 0, ( flYawOffset * 2 ) / tempParams.m_fExplosionDelay, 0 );

			if ( i == 0 )
			{
				tempParams.m_bNotifyNihi = true;
				tempParams.m_nAttackType = NIHI_WT_BEAMSWIPE;
			}
			if ( i == 0 || i == 1 )
			{
				tempParams.m_bBeamSounds = true;
			}

			CNihiBallz *pBall = CNihiBallz::Shoot( this, vecOrigin, tempParams );
			if ( pBall )
			{
				pBall->SetAbsAngles( angBeam );
			}
			tempParams.m_bBeamSounds = false;

			int nCount = sk_nihi_bs_move_beam_count.GetInt();
			int nHalf = (int)ceil( (double)( nCount / 2 ) );
			int nBottom = std::min( sk_nihi_bs_move_beam_count_max_bottom.GetInt(), nHalf );
			int nTop = nCount - nBottom;

			QAngle angUp = angBeam;
			QAngle angDown = angBeam;
			for ( int j = 1; j <= nBottom; j++ )
			{
				angUp.x += j * sk_nihi_bs_move_offset_pitch_p3.GetFloat();
				angUp.x = AngleNormalizePositive( angUp.x );
				pBall = CNihiBallz::Shoot( this, vecOrigin, tempParams );
				if ( pBall )
				{
					pBall->SetAbsAngles( angUp );
				}
			}

			for ( int j = 1; j <= nTop; j++ )
			{
				angDown.x -= j * sk_nihi_bs_move_offset_pitch_p3.GetFloat();
				angDown.x = AngleNormalizePositive( angDown.x );
				pBall = CNihiBallz::Shoot( this, vecOrigin, tempParams );
				if ( pBall )
				{
					pBall->SetAbsAngles( angDown );
				}
			}
		}
	}

	m_bCanMortar = false;
}
void CNPC_Nihilanth::LaunchFinalFlash( void )
{
	Vector vecUp, vecForward, vecRight;
	GetVectors( &vecForward, &vecRight, &vecUp );
	Vector vecOffset = vecForward * 500.0f;
	Vector vecSrc = vecOffset + GetAbsOrigin();
	CNihiAnimeBeam::Shoot( this, vecSrc, GetEnemy() );

	myParams.nextAttackTime = gpGlobals->curtime + sk_nihi_ff_damagebeam_delay.GetFloat() + sk_nihi_ff_damagebeam_ttl.GetFloat() * 0.5f;
	float flAttackTime = sk_nihi_ff_damagebeam_delay.GetFloat() + sk_nihi_ff_damagebeam_ttl.GetFloat();
	myParams.arrAtks[NIHI_WT_ZAP].DoAttack( flAttackTime );
	m_bCanMortar2 = false;
}
void CNPC_Nihilanth::LaunchShockwave( void )
{
	static NihiBallzParams_t tempParams;

	Vector vecUp, vecForward, vecRight;
	GetVectors( &vecForward, &vecRight, &vecUp );
	if ( GetEnemy() )
	{
		vecForward = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
		vecForward.z = 0;
		VectorNormalize( vecForward );
	}

	tempParams.ballType = 9;
	tempParams.m_fScale = 1.0f;
	tempParams.m_fActivationDelay = 0;
	tempParams.m_nActualExplosionType = 0;
	tempParams.m_fExplosionDmg = sk_nihi_shockwave_dmg.GetFloat();
	tempParams.m_fExplosionDelay = sk_nihi_shockwave_die_delay.GetFloat();
	tempParams.m_fExplosionRadius = 0;
	tempParams.m_bDamageOverTime = false;
	tempParams.m_fDOTDamage = 0;
	tempParams.m_fDOTDamageRadius = sk_nihi_shockwave_dmg_rad_width.GetFloat();
	tempParams.m_pTarget = GetEnemy();
	tempParams.m_fPredictionTime = 0;
	tempParams.m_fVelocityTime = sk_nihi_shockwave_wave_delay.GetFloat();
	tempParams.m_vecVelocity = vec3_origin;

	Vector vecPos = GetAbsOrigin();
	float flBaseZ = vecPos.z;
	vecPos.z = GetAbsOrigin().z;
	tempParams.numShockwaves = sk_nihi_shockwave_wave_count.GetInt();
	float flOffset;
	if ( m_tNHState == NH_STATE_PHASE4 )
		flOffset = sk_nihi_shockwave_offset_p4.GetFloat();
	else
		flOffset = sk_nihi_shockwave_offset.GetFloat();
	vecPos.z = flOffset + flBaseZ;
	tempParams.m_bNotifyNihi = true;
	tempParams.m_nAttackType = NIHI_WT_SHOCKWAVE;
	CNihiBallz::Shoot( this, vecPos, tempParams );

	if ( m_tNHState == NH_STATE_PHASE3 && m_bFirstShockwave )
	{
		m_OnFirstShockWave.FireOutput( this, this );
		m_bFirstShockwave = false;
	}

#ifdef _MSC_VER
	myParams.arrAtks[NIHI_WT_SHOCKWAVE].DoAttack( tempParams.m_fVelocityTime + tempParams.m_fActivationDelay + tempParams.m_fExplosionDelay );
#else
	float flDuration = tempParams.m_fActivationDelay + tempParams.m_fVelocityTime + tempParams.m_fExplosionDelay;
	myParams.arrAtks[NIHI_WT_SHOCKWAVE].fNextTime = gpGlobals->curtime + myParams.arrAtks[NIHI_WT_SHOCKWAVE].fCoolDownMin;
	myParams.arrAtks[NIHI_WT_SHOCKWAVE].listTimes.AddToTail( flDuration + gpGlobals->curtime + myParams.arrAtks[NIHI_WT_SHOCKWAVE].fCoolDown );
#endif
}
bool CNPC_Nihilanth::LaunchVortexSheild( void )
{
	ConVarRef sk_nihi_vs_scale( "sk_nihi_vs_scale" );

	Vector vecUp, vecForward, vecRight;
	GetVectors( &vecForward, &vecRight, &vecUp );
	Vector vecOffset = vecForward * sk_nihi_vs_attach_offset_x.GetFloat();
	Vector vecPos = GetAbsOrigin() + Vector( 0, 0, sk_nihi_vs_attach_offset_z.GetFloat() ) + vecOffset;

	QAngle angles;
	VectorAngles( vecForward, vecUp, angles );

	CNihilanth_Shield_Front *pShield = CREATE_ENTITY( CNihilanth_Shield_Front, "prop_nihi_shield_front" );
	pShield->m_pEnemy = GetEnemy();
	pShield->m_fTimeToDie[0] = gpGlobals->curtime + sk_nihi_vs_time_gather.GetFloat();
	pShield->m_fTimeToDie[1] = sk_nihi_vs_time_prep_to_fire.GetFloat();
	pShield->m_fTimeToDie[2] = sk_nihi_vs_time_fire.GetFloat();
	pShield->m_fTimeToDie[3] = sk_nihi_vs_time_die.GetFloat();
	pShield->SetAbsOrigin( vecPos );
	pShield->SetAbsAngles( angles );
	pShield->SetGauradedEntity( this );
	pShield->Precache();
	DispatchSpawn( pShield );
	pShield->Activate();

	myParams.arrAtks[NIHI_WT_VORTEXSHIELD].DoAttack();
	m_bVortexSpawned = true;
	return true;
}
bool CNPC_Nihilanth::TelePropGatherNodes( void )
{
	if ( !m_TelePropData.bNodesGathered )
	{
		m_TelePropData.listNodes.RemoveAll();
		m_TelePropData.listNodesOnFace.RemoveAll();

		{
			CHintCriteria criteria;
			criteria.SetHintType( 1208 );
			criteria.SetFlag( 0 );

			CUtlVector<CAI_Hint *> hintList;
			int nCount = CAI_HintManager::FindAllHints( this, criteria, &hintList );
			for ( int i = 0; i < nCount; i++ )
			{
				m_TelePropData.listNodes.AddToTail( hintList[i]->GetAbsOrigin() );
			}

			int nLast = m_TelePropData.listNodes.Count() - 1;
			int nHalf = nLast / 2;
			for ( int i = 0; i < nHalf; i++ )
			{
				int j = RandomInt( nHalf, nLast );
				Vector vecTemp = m_TelePropData.listNodes[i];
				m_TelePropData.listNodes[i] = m_TelePropData.listNodes[j];
				m_TelePropData.listNodes[j] = vecTemp;
			}

			DevMsg( "CNPC_Nihilanth::TelePropGatherNodes - NO ENEMY ??? \n" );
		}

		{
			CHintCriteria criteria;
			criteria.SetHintType( 1203 );
			criteria.SetFlag( 0 );

			CUtlVector<CAI_Hint *> hintList;
			int nCount = CAI_HintManager::FindAllHints( this, criteria, &hintList );
			for ( int i = 0; i < nCount; i++ )
			{
				m_TelePropData.listNodesOnFace.AddToTail( hintList[i]->GetAbsOrigin() );
			}

			int nLast = m_TelePropData.listNodesOnFace.Count() - 1;
			int nHalf = nLast / 2;
			for ( int i = 0; i < nHalf; i++ )
			{
				int j = RandomInt( nHalf, nLast );
				Vector vecTemp = m_TelePropData.listNodesOnFace[i];
				m_TelePropData.listNodesOnFace[i] = m_TelePropData.listNodesOnFace[j];
				m_TelePropData.listNodesOnFace[j] = vecTemp;
			}
		}

		if ( m_TelePropData.listNodes.Count() > 0 )
		{
			m_TelePropData.bNodesGathered = true;
			return true;
		}
		return false;
	}

	return true;
}

bool CNPC_Nihilanth::TelePropGetNodesForCurrentAttack( Vector vecTarget, float flRadius, int nCount, CUtlVector<Vector> &list )
{
	static float s_flCosFov = cos( DEG2RAD( 60.0f ) );

	Vector vecOrigin = GetAbsOrigin();
	Vector vecDir = vecTarget - vecOrigin;
	vecDir.z = 0;
	vecDir.NormalizeInPlace();

	bool bCheckFOV = GetEnemy()->IsPlayer();
	if ( !sk_nihi_teleprop_fov_Check_for_easynodes.GetBool() )
	{
		bCheckFOV = false;
	}

	for ( int i = 0; i < m_TelePropData.listNodes.Count(); i++ )
	{
		Vector vecToNode = m_TelePropData.listNodes[i] - vecOrigin;
		float flDist = vecToNode.Length();
#ifdef BMS_WIN32_SERVER
		vecToNode = vecToNode.Normalized();
#else
		vecToNode.NormalizeInPlace();
#endif

		if ( bCheckFOV )
		{
			CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
			if ( DotProduct( vecToNode, vecDir ) >= s_flCosFov && pPlayer->IsInFieldOfView( m_TelePropData.listNodes[i] ) )
			{
				list.AddToTail( m_TelePropData.listNodes[i] );
			}
		}
		else if ( DotProduct( vecToNode, vecDir ) >= s_flCosFov && flDist < flRadius )
		{
			list.AddToTail( m_TelePropData.listNodes[i] );
		}
	}

	return list.Count() > 0;
}

bool CNPC_Nihilanth::TelePropGetNodesForCurrentAttackOnFace( Vector vecTarget, float flRadius, int nCount, CUtlVector<Vector> &list )
{
	static float s_flCosFov = cos( DEG2RAD( 60.0f ) );

	Vector vecOrigin = GetAbsOrigin();
	Vector vecDir = vecTarget - vecOrigin;
	vecDir.z = 0;
	vecDir.NormalizeInPlace();

	Vector vecPlayerForward = vec3_origin;
	bool bCheckFOV = false;
	if ( GetEnemy() == UTIL_GetLocalPlayer() )
	{
		QAngle angPlayer = UTIL_GetLocalPlayer()->GetAbsAngles();
		AngleVectors( angPlayer, &vecPlayerForward );
		bCheckFOV = true;
	}

	for ( int i = 0; i < m_TelePropData.listNodesOnFace.Count(); i++ )
	{
		Vector vecToNode = m_TelePropData.listNodesOnFace[i] - vecOrigin;
		float flDist = vecToNode.Length();
#ifdef BMS_WIN32_SERVER
		vecToNode = vecToNode.Normalized();
#else
		vecToNode.NormalizeInPlace();
#endif

		if ( bCheckFOV )
		{
			CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
			if ( DotProduct( vecToNode, vecDir ) >= s_flCosFov && pPlayer->IsInFieldOfView( m_TelePropData.listNodesOnFace[i] ) )
			{
				list.AddToTail( m_TelePropData.listNodesOnFace[i] );
			}
		}
		else if ( DotProduct( vecToNode, vecDir ) >= s_flCosFov && flDist < flRadius )
		{
			list.AddToTail( m_TelePropData.listNodesOnFace[i] );
		}
	}

	g_tempVectorRef = vecTarget;
	list.Sort( FunCompareVectors );
	return list.Count() > 0;
}

bool CNPC_Nihilanth::TelePropWave( int nCount, int nMax, float flRadius, NIHI_TELEPROP_DATA_t &data )
{
	CUtlVector<Vector> listNodes;
	CUtlVector<Vector> listNodesOnFace;
	bool bFound = TelePropGetNodesForCurrentAttack( GetEnemy()->GetAbsOrigin(), flRadius, nMax, listNodes );
	bool bFoundOnFace = TelePropGetNodesForCurrentAttackOnFace( GetEnemy()->GetAbsOrigin(), flRadius, nMax, listNodesOnFace );

	bool bResult = false;
	if ( !bFound )
	{
		Warning( "ERROR!! Nihilanth:TelePropWave -> Ccouldn't find any TeleProp points! \n" );
	}
	else
	{
		if ( !bFoundOnFace )
		{
			Warning( "ERROR!! Nihilanth:TelePropWave -> Ccouldn't find any TeleProp points in Close Range! \n" );
		}

		int nSpawn = MIN( nMax, listNodes.Count() );
		int nOnFace = ceil( nSpawn * m_TelePropData.fCountOnFaceRatio );
		if ( listNodesOnFace.Count() < nOnFace )
		{
			DevMsg( "\n NIHI Num of TeleSpawns for CloseRange (%d) is less than required (%d)", listNodesOnFace.Count(), nOnFace );
			nOnFace = listNodesOnFace.Count();
		}

		Vector vecEnemy = GetEnemy()->GetAbsOrigin();

		int iOnFace = 0;
		for ( int i = 0; i < nSpawn; i++ )
		{
			int nRand = RandomInt( 0, 100 );

			int iVariant;
			int nWeight = 0;
			for ( iVariant = 0; iVariant < data.listVariants.Count() - 1; iVariant++ )
			{
				nWeight += data.listVariants[iVariant].fWeight;
				if ( !( nRand < nWeight ) )
					continue;
				break;
			}
			const NIHI_TELEPROP_PROP_VARIANT_t &variant = data.listVariants[iVariant];

			Vector vecPos = listNodes[i];
			float flForceScale = 1.0f;
			if ( nOnFace > 0 )
			{
				nOnFace--;
				flForceScale = 0.75f;
				vecPos = listNodesOnFace[iOnFace];
				iOnFace++;
			}

			NIHI_TELEPROP_SPAWN_t spawn;
			spawn.vecPos = vecPos;
			spawn.variant = variant;
			spawn.fForceScale = flForceScale;
			data.listSpawnQueue.AddToTail( spawn );
		}

		bResult = true;
	}

	return bResult;
}
bool CNPC_Nihilanth::TelePropProcessSpawnQueue( bool bForce )
{
	if ( m_TelePropData.fNextSpawnTime > gpGlobals->curtime && !bForce )
		return true;

	int nSpawn = m_TelePropData.listSpawnQueue.Count();
	int nOne = ( nSpawn > 0 ) ? 1 : 0;
	if ( !bForce )
		nSpawn = nOne;

	float flTimeToActivate = m_TelePropData.fTimeToActivate;
	float flHalfTime = flTimeToActivate * 0.5f;
	float flTimeToLive = sk_nihi_teleprop_time_to_live.GetFloat() + flTimeToActivate;
	float flForceStart = sk_nihi_teloported_junk_launch_force_starting_p1.GetFloat();
	float flForceEnd = sk_nihi_teloported_junk_launch_force_ending_p1.GetFloat();

	switch ( m_tNHState )
	{
	case NH_STATE_PHASE2:
	case NH_STATE_TELEPROPS_2:
		flForceStart = sk_nihi_teloported_junk_launch_force_starting_p2.GetFloat();
		flForceEnd = sk_nihi_teloported_junk_launch_force_ending_p2.GetFloat();
		break;

	case NH_STATE_PHASE3:
	case NH_STATE_TELEPROPS_3:
		flForceStart = sk_nihi_teloported_junk_launch_force_starting_p3.GetFloat();
		flForceEnd = sk_nihi_teloported_junk_launch_force_ending_p3.GetFloat();
		break;

	case NH_STATE_PHASE4:
		flForceStart = sk_nihi_teloported_junk_launch_force_starting_p4.GetFloat();
		flForceEnd = sk_nihi_teloported_junk_launch_force_ending_p4.GetFloat();
		break;
	}

	for ( int i = 0; i < nSpawn; i++ )
	{
		NIHI_TELEPROP_SPAWN_t spawn = m_TelePropData.listSpawnQueue[i];
		CNihiPortalsTeleProp::Shoot( this, spawn.vecPos, GetEnemy(), spawn.variant, flHalfTime, flTimeToLive, flHalfTime, spawn.fForceScale * flForceStart, flForceEnd * spawn.fForceScale );
	}

	m_TelePropData.listSpawnQueue.RemoveMultipleFromHead( nSpawn );
	m_TelePropData.fNextSpawnTime = gpGlobals->curtime + m_TelePropData.fTimeBetweenSpawns;
	return m_TelePropData.listSpawnQueue.Count() > 0;
}
bool CNPC_Nihilanth::SummonGatherNodes( int nMin, float flRadius )
{
	m_SummonData.m_listSummonNodes.RemoveAll();

	Vector vecCenter = GetAbsOrigin();
	if ( GetEnemy() )
	{
		vecCenter = GetEnemy()->GetAbsOrigin();
	}

	CHintCriteria criteria;
	criteria.SetHintType( 1207 );
	criteria.SetFlag( 0 );
	criteria.AddIncludePosition( vecCenter, flRadius );

	CUtlVector<CAI_Hint *> hintList;
	int nCount = CAI_HintManager::FindAllHints( this, criteria, &hintList );
	for ( int i = 0; i < nCount; i++ )
	{
		if ( hintList[i]->GetAbsOrigin().z < -450.0f )
		{
			Vector vecPos = hintList[i]->GetAbsOrigin();
			DevMsg( "Nihi::SummonGatherNodes GatherNode (%d) - %f %f %f \n", i, vecPos.x, vecPos.y, vecPos.z );
			m_SummonData.m_listSummonNodes.AddToTail( hintList[i]->GetAbsOrigin() );
		}
	}

	if ( m_SummonData.m_listSummonNodes.Count() > nMin )
	{
		return true;
	}

	Warning( "CNPC_Nihilanth::SummonGatherNodes - FAILED Requested :( %d ) Found : ( %d ) \n", nMin, m_SummonData.m_listSummonNodes.Count() );
	return false;
}

bool CNPC_Nihilanth::SummonGatherNodesAir( int nMin, float flRadius )
{
	m_SummonData.m_listSummonNodesAir.RemoveAll();

	Vector vecCenter = GetAbsOrigin();
	if ( GetEnemy() )
	{
		vecCenter = GetEnemy()->GetAbsOrigin();
	}

	CHintCriteria criteria;
	criteria.SetHintType( 1208 );
	criteria.SetFlag( 0 );
	criteria.AddIncludePosition( vecCenter, flRadius );

	CUtlVector<CAI_Hint *> hintList;
	int nCount = CAI_HintManager::FindAllHints( this, criteria, &hintList );
	for ( int i = 0; i < nCount; i++ )
	{
		if ( hintList[i]->GetAbsOrigin().z > -300.0f )
		{
			Vector vecPos = hintList[i]->GetAbsOrigin();
			DevMsg( "Nihi::SummonGatherNodesAir GatherNode (%d) - %f %f %f \n", i, vecPos.x, vecPos.y, vecPos.z );
			m_SummonData.m_listSummonNodesAir.AddToTail( hintList[i]->GetAbsOrigin() );
		}
	}

	if ( m_SummonData.m_listSummonNodesAir.Count() > nMin )
	{
		return true;
	}

	Warning( "CNPC_Nihilanth::SummonGatherNodesAir - FAILED Requested :( %d ) Found : ( %d ) \n", nMin, m_SummonData.m_listSummonNodesAir.Count() );
	return false;
}

bool CNPC_Nihilanth::SummonGetNodesForCurrentAttack( Vector vecCenter, float flRadMin, float flRadMax, int nCount, CUtlVector<Vector> &list )
{
	for ( int i = 0; i < m_SummonData.m_listSummonNodes.Count(); i++ )
	{
		float flDist = ( m_SummonData.m_listSummonNodes[i] - vecCenter ).Length();
		if ( flDist > flRadMin && flDist < flRadMax )
		{
			list.AddToTail( m_SummonData.m_listSummonNodes[i] );
			if ( list.Count() >= nCount )
				break;
		}
	}

	int nLast = list.Count() - 1;
	int nHalf = nLast / 2;
	for ( int i = 0; i < nHalf; i++ )
	{
		int j = RandomInt( nHalf, nLast );
		Vector vecTemp = list[i];
		list[i] = list[j];
		list[j] = vecTemp;
	}

	return list.Count() > 0;
}

bool CNPC_Nihilanth::SummonGetNodesForCurrentAttackAir( Vector vecCenter, float flRadMin, float flRadMax, int nCount, CUtlVector<Vector> &list )
{
	for ( int i = 0; i < m_SummonData.m_listSummonNodesAir.Count(); i++ )
	{
		float flDist = ( m_SummonData.m_listSummonNodesAir[i] - vecCenter ).Length();
		if ( flDist > flRadMin && flDist < flRadMax )
		{
			list.AddToTail( m_SummonData.m_listSummonNodesAir[i] );
			if ( list.Count() >= nCount )
				break;
		}
	}

	int nLast = list.Count() - 1;
	int nHalf = nLast / 2;
	for ( int i = 0; i < nHalf; i++ )
	{
		int j = RandomInt( nHalf, nLast );
		Vector vecTemp = list[i];
		list[i] = list[j];
		list[j] = vecTemp;
	}

	return list.Count() > 0;
}
void CNPC_Nihilanth::SummonWaveNPC( int nType, int nNodes, int nCount, const NIHI_SUMMON_NPC_TYPE_t &type )
{
	CUtlVector<Vector> listNodes;
	DevMsg( "Nihi::SummonWaveNPC Type- %d Count- %d PerNode- %d \n", nType, nCount, type.nPerNode );

	bool bFound;
	if ( type.bAir )
	{
		bFound = SummonGetNodesForCurrentAttackAir( GetEnemy()->GetAbsOrigin(), type.fRadMin, type.fRadMax, nNodes, listNodes );
	}
	else
	{
		bFound = SummonGetNodesForCurrentAttack( GetEnemy()->GetAbsOrigin(), type.fRadMin, type.fRadMax, nNodes, listNodes );
	}

	if ( !bFound )
	{
		Warning( "ERROR!! Nihilanth:SummonWaveNPC -> Ccouldn't find any summon points! \n" );
		return;
	}

	if ( listNodes.Count() < nNodes )
	{
		Warning( "Nihilanth:SummonWaveNPC -> Insuffient Nodes Required : ( %d ) Needed : ( %d ) \n", listNodes.Count(), nNodes );
	}

	int nPerNode = std::min( type.nPerNode, 5 );
	int iNode = 0;
	int iLast = m_SummonData.m_listSummonSpawnQueue.Count() - 1;
	for ( int i = 0; i < nCount; i++ )
	{
		int nRand = RandomInt( 0, 100 );

		int iClass;
		int nWeight = 0;
		for ( iClass = 0; iClass < type.listClasses.Count() - 1; iClass++ )
		{
			nWeight += type.listClasses[iClass].fWeight;
			if ( nRand < nWeight )
				break;
		}
		const NIHI_SUMMON_NPC_CLASS_t &npc = type.listClasses[iClass];

		if ( i == 0 || iLast < 0 || m_SummonData.m_listSummonSpawnQueue[iLast].listTypes.Count() >= nPerNode )
		{
			NIHI_SUMMON_SPAWN_NODE_t node;
			node.vecPos = listNodes[iNode];
			node.fPushDist = type.fMultiPushDist;
			m_SummonData.m_listSummonSpawnQueue.AddToTail( node );
			iNode++;
			iLast = m_SummonData.m_listSummonSpawnQueue.Count() - 1;
		}

		Vector vecPos = m_SummonData.m_listSummonSpawnQueue[iLast].vecPos;
		DevMsg( "NIHI::SummonWaveNPC >> NPC Added to SpawnList type - %s at -  %f %f %f \n", STRING( npc.iszClassname ), vecPos.x, vecPos.y, vecPos.z );
		m_SummonData.m_listSummonSpawnQueue[iLast].listTypes.AddToTail( npc.iszClassname );
	}
}

void CNPC_Nihilanth::LaunchSummon( void )
{
	int nState = m_tNHState;
	if ( nState == NH_STATE_PHASE2 && m_listPylons.Count() > 0 )
	{
		nState = NH_STATE_PHASE1;
	}

	m_SummonData.Reset();

	switch ( nState )
	{
	case NH_STATE_PHASE1:
	case NH_STATE_SUMMON:
		{
			int arrCount[5];
			int arrNodes[5];
			int nTotalNodes = 5;
			float flMaxRad = 500.0f;
			int nTypes = m_SummonData.m_listSummonTypes.Count();
			for ( int i = 0; i < nTypes; i++ )
			{
				const NIHI_SUMMON_NPC_TYPE_t &type = m_SummonData.m_listSummonTypes[i];
				arrCount[i] = RandomInt( type.nMin, type.nMax ) * 1.0f;
				if ( m_listPylons.Count() >= 4 || m_listPylons.Count() == 1 )
				{
					arrCount[i] = std::max( arrCount[i], 2 );
				}

				arrNodes[i] = ceil( (float)arrCount[i] / (float)type.nPerNode );
				nTotalNodes += arrNodes[i];
				flMaxRad = std::max( flMaxRad, type.fRadMax );
			}

			SummonGatherNodes( nTotalNodes, flMaxRad );
			SummonGatherNodesAir( nTotalNodes, flMaxRad );
			DevMsg( "\n\n\n" );

			for ( int i = 0; i < nTypes; i++ )
			{
				DevMsg( "\n\n --------------------------------------------------------------- \n\n" );
				SummonWaveNPC( i, arrNodes[i], arrCount[i], m_SummonData.m_listSummonTypes[i] );
				DevMsg( "\n\n --------------------------------------------------------------- \n\n" );
			}

			float flTotal = sk_nihi_summon_time_total.GetFloat();
			float flTimeBetweenSpawns = sk_nihi_summon_time_between_spawns.GetFloat();
			int nSteps = ceil( flTotal / flTimeBetweenSpawns ) - 1.0;

			m_SummonData.m_fSummonNextSpawnTime = 0;
			m_SummonData.m_fSummonTimeBetweenSpawns = flTimeBetweenSpawns;
			m_SummonData.m_nSummonSpawnSteps = nSteps;
			m_SummonData.m_nSummonPerSpawn = ceil( m_SummonData.m_listSummonSpawnQueue.Count() / nSteps );
		}
		break;

	case NH_STATE_PHASE2:
	case NH_STATE_PHASE3:
	case NH_STATE_SUMMON_2:
	case NH_STATE_SUMMON_3:
		{
			int arrCount[5];
			int arrNodes[5];
			int nTotalNodes = 5;
			float flMaxRad = 500.0f;
			for ( int i = 0; i < m_SummonData.m_listSummonTypes.Count(); i++ )
			{
				const NIHI_SUMMON_NPC_TYPE_t &type = m_SummonData.m_listSummonTypes[i];
				arrCount[i] = RandomInt( type.nMin, type.nMax );
				arrNodes[i] = ceil( (float)arrCount[i] / (float)type.nPerNode );
				nTotalNodes += arrNodes[i];
				flMaxRad = std::max( flMaxRad, type.fRadMax );
			}

			SummonGatherNodes( nTotalNodes, flMaxRad );
			SummonGatherNodesAir( nTotalNodes, flMaxRad );
			DevMsg( "\n\n\n" );

			for ( int i = 0; i < m_SummonData.m_listSummonTypes.Count(); i++ )
			{
				DevMsg( "\n\n --------------------------------------------------------------- \n\n" );
				SummonWaveNPC( i, arrNodes[i], arrCount[i], m_SummonData.m_listSummonTypes[i] );
				DevMsg( "\n\n --------------------------------------------------------------- \n\n" );
			}

			float flTotal = sk_nihi_summon_time_total.GetFloat();
			float flTimeBetweenSpawns = sk_nihi_summon_time_between_spawns.GetFloat();
			int nSteps = ceil( flTotal / flTimeBetweenSpawns ) - 1.0;

			m_SummonData.m_fSummonNextSpawnTime = 0;
			m_SummonData.m_fSummonTimeBetweenSpawns = flTimeBetweenSpawns;
			m_SummonData.m_nSummonSpawnSteps = nSteps;
			m_SummonData.m_nSummonPerSpawn = ceil( m_SummonData.m_listSummonSpawnQueue.Count() / nSteps );
		}
		break;

	default:
		return;
	}

}

bool CNPC_Nihilanth::SummonProcessSpawnQueue( void )
{
	if ( gpGlobals->curtime < m_SummonData.m_fSummonNextSpawnTime )
		return true;

	int nSpawn = std::min( m_SummonData.m_listSummonSpawnQueue.Count(), m_SummonData.m_nSummonPerSpawn );
	if ( m_SummonData.m_nSummonSpawnSteps <= 1 )
	{
		nSpawn = m_SummonData.m_listSummonSpawnQueue.Count();
	}

	CUtlVectorFixed<Vector, 9> listOffsets;
	listOffsets.AddToTail( vec3_origin );
	listOffsets.AddToTail( Vector( 0.5f, 0.5f, 0 ) );
	listOffsets.AddToTail( Vector( -0.5f, 0.5f, 0 ) );
	listOffsets.AddToTail( Vector( 0.5f, -0.5f, 0 ) );
	listOffsets.AddToTail( Vector( -0.5f, -0.5f, 0 ) );

	for ( int i = 0; i < nSpawn; i++ )
	{
		for ( int j = 0; j < m_SummonData.m_listSummonSpawnQueue[i].listTypes.Count(); j++ )
		{
			Vector vecPos = listOffsets[j] * m_SummonData.m_listSummonSpawnQueue[i].fPushDist + m_SummonData.m_listSummonSpawnQueue[i].vecPos;

			if ( j == 0 )
			{
				SpawnAPortalEffect( vecPos + Vector( 0, 0, 10 ) );
			}

			CBaseEntity *pEntity = CreateEntityByName( STRING( m_SummonData.m_listSummonSpawnQueue[i].listTypes[j] ) );
			if ( pEntity->IsNPC() )
			{
				CAI_BaseNPC *pNPC = dynamic_cast<CAI_BaseNPC *>( pEntity );
				if ( pNPC )
				{
					pNPC->KeyValue( "OnDeath", UTIL_VarArgs( "%s,InputOnSpawnedMinionDead,,0,-1", STRING( GetEntityName() ) ) );
					m_SummonData.m_nSummonQueued++;
					if ( GetEnemy() )
					{
						pNPC->KeyValue( "m_bEnableMemoryUpdateEveryFrame", "1" );
					}
					pNPC->SetAbsOrigin( vecPos );
					pNPC->AddSpawnFlags( SF_NPC_FALL_TO_GROUND );
					pNPC->AddSpawnFlags( SF_NPC_FADE_CORPSE );
					pNPC->SetDistLook( 4096.0f );
					static_cast<CNPC_Nihilanth *>( static_cast<CBaseCombatCharacter *>( pNPC ) )->m_flFieldOfView = -1.0f;	// protected in CBaseCombatCharacter
					DispatchSpawn( pNPC );
					pNPC->Activate();

					if ( GetEnemy() )
					{
						pNPC->SetEnemy( GetEnemy() );
						pNPC->UpdateEnemyMemory( GetEnemy(), GetEnemy()->GetAbsOrigin() );
						pNPC->SetState( NPC_STATE_COMBAT );
					}

					DevMsg( "NIHI::SummonProcessSpawnQueue >> NPC Spawned type - %s at -  %f %f %f \n", STRING( m_SummonData.m_listSummonSpawnQueue[i].listTypes[j] ), vecPos.x, vecPos.y, vecPos.z );
				}
				else
				{
					Warning( "!!! NIHI::SummonProcessSpawnQueue >> NPC Spawned FAILED !!! type - %s at -  %f %f %f \n", STRING( m_SummonData.m_listSummonSpawnQueue[i].listTypes[j] ), vecPos.x, vecPos.y, vecPos.z );
				}
			}
			else
			{
				pEntity->KeyValue( "OnBreak", UTIL_VarArgs( "%s,InputOnSpawnedMinionDead,,0,-1", STRING( GetEntityName() ) ) );
				pEntity->KeyValue( "SpawnEntityName", "npc_alien_grunt_melee" );
				pEntity->KeyValue( "targetname", "phyxprop" );
				m_SummonData.m_nSummonQueued++;
				pEntity->SetAbsOrigin( vecPos );
				pEntity->AddSpawnFlags( SF_NPC_FALL_TO_GROUND );
				pEntity->AddSpawnFlags( SF_NPC_FADE_CORPSE );
				DispatchSpawn( pEntity );
				pEntity->Activate();
				DevMsg( "NIHI::SummonProcessSpawnQueue >> NON-NPC Spawned type - %s at -  %f %f %f \n", STRING( m_SummonData.m_listSummonSpawnQueue[i].listTypes[j] ), vecPos.x, vecPos.y, vecPos.z );
			}
		}
	}

	m_SummonData.m_listSummonSpawnQueue.RemoveMultipleFromHead( nSpawn );
	m_SummonData.m_nSummonSpawnSteps--;
	m_SummonData.m_fSummonNextSpawnTime = gpGlobals->curtime + m_SummonData.m_fSummonTimeBetweenSpawns;
	return m_SummonData.m_nSummonSpawnSteps > 0;
}
void CNPC_Nihilanth::LaunchMortars( void )
{
	switch ( m_tNHState )
	{
	case NH_STATE_PHASE1:
	case NH_STATE_MORTAR:
		{
			BlastRainAttackConfiguration config;
			config.m_vecOrigin = GetEnemy() ? GetEnemy()->GetAbsOrigin() : GetAbsOrigin();
			config.m_flDelayMin = sk_nihi_mortar_time_sleep_min.GetFloat();
			config.m_flDelayMax = sk_nihi_mortar_time_sleep_max.GetFloat();
			config.m_flChargeTimeMin = sk_nihi_mortar_time_warning_min.GetFloat();
			config.m_flChargeTimeMax = sk_nihi_mortar_time_warning_max.GetFloat();
			config.m_flDamage = sk_nihi_mortar_dmg_explode.GetFloat();
			config.m_flDamageRadius = sk_nihi_mortar_dmg_radius.GetFloat();
			float flRadius = sk_nihi_mortar_p1_spawn_radius.GetFloat();
			config.m_flSpacing = flRadius * ( 1.0f - RandomFloat( 0.0f, 1.0f ) * sk_nihi_mortar_p1_spawn_radius_inner_variance.GetFloat() );
			config.m_flAttackRadius = config.m_flSpacing * 3.0f + RandomFloat( -1.0f, 1.0f ) * sk_nihi_mortar_p1_spawn_radius_outer_variance.GetFloat();
			m_AttackBlastRain.LaunchBlastRain( config, NULL );
		}
		break;

	case NH_STATE_PHASE2:
	case NH_STATE_MORTAR_2:
		{
			static CUtlVector<Vector> listMortarOffsets( 1024, 1024 );
			static CUtlVector<Vector> listMortarOffsetsFinal( 1024, 1024 );
			listMortarOffsets.RemoveAll();
			listMortarOffsetsFinal.RemoveAll();

			float flOuter2 = sk_nihi_mortar_p2_spawn_radius_outer2.GetFloat();
			float flOuter2Variance = sk_nihi_mortar_p2_spawn_radius_outer2_variance.GetFloat();
			bool bOk = CalculateRandomPointsInSphereFractal3( flOuter2, flOuter2Variance, listMortarOffsets );
			float flRadius = sk_nihi_mortar_p2_spawn_radius.GetFloat();
			float flOuter = sk_nihi_mortar_p2_spawn_radius.GetFloat() * 2;
			listMortarOffsetsFinal.AddToTail( vec3_origin );

			if ( bOk )
			{
				for ( int i = 0; i < listMortarOffsets.Count(); i++ )
				{
					LaunchMortarsInternal( listMortarOffsets[i], flOuter, sk_nihi_mortar_p2_spawn_radius_outer_variance.GetFloat(), flRadius, sk_nihi_mortar_p2_spawn_radius_inner_variance.GetFloat(), 0, listMortarOffsetsFinal );
				}
			}
			else
			{
				Warning( "NIHI-LaunchMortars - Cannot calculate positions for mortars. \n" );
			}

			BlastRainAttackConfiguration config;
			config.m_vecOrigin = GetEnemy() ? GetEnemy()->GetAbsOrigin() : GetAbsOrigin();
			config.m_flDelayMin = sk_nihi_mortar_time_sleep_min.GetFloat();
			config.m_flDelayMax = sk_nihi_mortar_time_sleep_max.GetFloat();
			config.m_flChargeTimeMin = sk_nihi_mortar_time_warning_min.GetFloat();
			config.m_flChargeTimeMax = sk_nihi_mortar_time_warning_max.GetFloat();
			config.m_flDamage = sk_nihi_mortar_dmg_explode.GetFloat();
			config.m_flDamageRadius = sk_nihi_mortar_dmg_radius.GetFloat();
			config.m_flSpacing = 0;
			config.m_flAttackRadius = 0;
			m_AttackBlastRain.LaunchBlastRainOnPoints( listMortarOffsetsFinal, config, 1, vec3_origin, NULL, false );
		}
		break;

	case NH_STATE_PHASE3:
	case NH_STATE_PHASE4:
	case NH_STATE_MORTAR_3:
		{
			static CUtlVector<Vector> listMortarOffsets( 1024, 1024 );
			static CUtlVector<Vector> listMortarOffsetsFinal( 1024, 1024 );
			listMortarOffsets.RemoveAll();
			listMortarOffsetsFinal.RemoveAll();

			m_OnMortarPhasee3.FireOutput( this, this );

			float flOuter2 = sk_nihi_mortar_p3_spawn_radius_outer2.GetFloat();
			float flOuter2Variance = sk_nihi_mortar_p3_spawn_radius_outer2_variance.GetFloat();
			bool bOk = CalculateRandomPointsInSphereFractal4( flOuter2, flOuter2Variance, listMortarOffsets );
			float flRadius = sk_nihi_mortar_p3_spawn_radius.GetFloat();
			float flOuter = sk_nihi_mortar_p3_spawn_radius_outer.GetFloat();

			BlastRainAttackConfiguration config;
			LaunchMortarsInternal( Vector( 0, 0, 0 ), flOuter, sk_nihi_mortar_p3_spawn_radius_outer_variance.GetFloat(), flRadius, sk_nihi_mortar_p3_spawn_radius_inner_variance.GetFloat(), 2, listMortarOffsetsFinal );

			if ( bOk )
			{
				for ( int i = 0; i < listMortarOffsets.Count(); i++ )
				{
					LaunchMortarsInternal( listMortarOffsets[i], flOuter, sk_nihi_mortar_p3_spawn_radius_outer_variance.GetFloat(), flRadius, sk_nihi_mortar_p3_spawn_radius_inner_variance.GetFloat(), 2, listMortarOffsetsFinal );
				}
			}
			else
			{
				Warning( "NIHI-LaunchMortars - Cannot calculate positions for mortars. \n" );
			}

			config.m_vecOrigin = GetAbsOrigin();

			Vector vecDir;
			int nMode = sk_nihi_mortar_spawn_pos_mode.GetInt();
			switch ( nMode )
			{
			case 0:
				config.m_vecOrigin = GetEnemy() ? GetEnemy()->GetAbsOrigin() : GetAbsOrigin();
				vecDir = ( config.m_vecOrigin - GetAbsOrigin() ).Normalized();
				break;

			case 1:
			{
				Vector vecPredicted = GetAbsOrigin();
				UTIL_PredictedPosition( GetEnemy(), sk_nihi_mortar_spawn_pos_prediction.GetFloat(), &vecPredicted );
				config.m_vecOrigin = vecPredicted;
				vecDir = config.m_vecOrigin - GetAbsOrigin();
#ifdef BMS_WIN32_SERVER
				VectorNormalize( vecDir );
#else
				vecDir = vecDir.Normalized();
#endif
			}
				break;

			case 2:
			{
				vecDir = GetEnemy() ? GetEnemy()->GetAbsOrigin() : GetAbsOrigin();
				vecDir -= GetAbsOrigin();
				VectorNormalize( vecDir );
				config.m_vecOrigin = GetAbsOrigin() + vecDir * sk_nihi_mortar_spawn_pos_push_dist.GetFloat();
				float flPushDist = sk_nihi_mortar_spawn_pos_push_dist.GetFloat();
			}
				break;

			default:
			{
				Vector vecPredicted = GetAbsOrigin();
				UTIL_PredictedPosition( GetEnemy(), sk_nihi_mortar_spawn_pos_prediction.GetFloat(), &vecPredicted );
				vecDir = vecPredicted;
				vecDir -= GetAbsOrigin();
#ifdef BMS_WIN32_SERVER
				VectorNormalize( vecDir );
#else
				vecDir = vecDir.Normalized();
#endif
				float flPushDist = sk_nihi_mortar_spawn_pos_push_dist.GetFloat();
				config.m_vecOrigin = GetAbsOrigin() + vecDir * sk_nihi_mortar_spawn_pos_push_dist.GetFloat();
			}
				break;
			}

			config.m_flDelayMin = sk_nihi_mortar_time_sleep_min_p3.GetFloat();
			config.m_flDelayMax = sk_nihi_mortar_time_sleep_max_p3.GetFloat();
			config.m_flChargeTimeMin = sk_nihi_mortar_time_warning_min.GetFloat();
			config.m_flChargeTimeMax = sk_nihi_mortar_time_warning_min.GetFloat();
			config.m_flDamage = sk_nihi_mortar_dmg_explode.GetFloat();
			config.m_flDamageRadius = sk_nihi_mortar_dmg_radius.GetFloat();
			config.m_flSpacing = 0;
			config.m_flAttackRadius = 0;

			DevMsg( "Number of nihi mortars Requested - %d \n", listMortarOffsetsFinal.Count() );
			m_AttackBlastRain.LaunchBlastRainOnPoints( listMortarOffsetsFinal, config, 1, vec3_origin, ( m_tNHState == NH_STATE_PHASE3 || m_tNHState == NH_STATE_PHASE4 ) ? this : NULL, true );

			if ( sk_nihi_mortar_p3_spawn_3x.GetBool() )
			{
				Vector vecSide( 1, 1, 0 );
				VectorNormalize( vecSide );
				Vector vecLeftDir = vecDir - vecSide;
				Vector vecLeft = GetAbsOrigin() + vecLeftDir * sk_nihi_mortar_spawn_pos_push_dist.GetFloat();
				Vector vecRightDir = vecDir + vecSide;
				Vector vecRight = GetAbsOrigin() + vecRightDir * sk_nihi_mortar_spawn_pos_push_dist.GetFloat();

				config.m_vecOrigin = vecLeft;
				m_AttackBlastRain.LaunchBlastRainOnPoints( listMortarOffsetsFinal, config, 1, vec3_origin, ( m_tNHState == NH_STATE_PHASE3 || m_tNHState == NH_STATE_PHASE4 ) ? this : NULL, true );
				config.m_vecOrigin = vecRight;
				m_AttackBlastRain.LaunchBlastRainOnPoints( listMortarOffsetsFinal, config, 1, vec3_origin, ( m_tNHState == NH_STATE_PHASE3 || m_tNHState == NH_STATE_PHASE4 ) ? this : NULL, true );
			}
		}
		break;
	}

	float flSleep = sk_nihi_mortar_time_sleep_max.GetFloat();
	float flWarning = sk_nihi_mortar_time_warning_max.GetFloat();
#ifdef _MSC_VER
	myParams.arrAtks[NIHI_WT_MORTAR].DoAttack( flSleep + flWarning );
#else
	myParams.arrAtks[NIHI_WT_MORTAR].fNextTime = gpGlobals->curtime + myParams.arrAtks[NIHI_WT_MORTAR].fCoolDownMin;
	myParams.arrAtks[NIHI_WT_MORTAR].listTimes.AddToTail( gpGlobals->curtime + myParams.arrAtks[NIHI_WT_MORTAR].fCoolDown + flSleep + flWarning );
#endif
	myParams.nextAttackTime = gpGlobals->curtime + 1.0f;
	m_bCanMortar3 = false;
}
void CNPC_Nihilanth::LaunchMortarsInternal( Vector vecCenter, float flRadius, float flInnerVariance, float flOuterVariance, float flDamageRadius, int nType, CUtlVector<Vector> &list )
{
	CUtlVector<Vector> listPoints( 0, 16 );

	bool bOk;
	if ( nType == 1 )
	{
		bOk = CalculateRandomPointsInSphereFractal12( flRadius, flInnerVariance, flOuterVariance, flDamageRadius, listPoints );
	}
	else if ( nType == 2 )
	{
		bOk = CalculateRandomPointsInSphereFractal16( flRadius, flInnerVariance, flOuterVariance, flDamageRadius, listPoints );
	}
	else
	{
		bOk = CalculateRandomPointsInSphereFractal9( flRadius, flInnerVariance, flOuterVariance, flDamageRadius, listPoints );
	}

	if ( bOk )
	{
		for ( int i = 0; i < listPoints.Count(); i++ )
		{
			list.AddToTail( vecCenter + listPoints[i] );
		}
		list.AddToTail( vecCenter );
	}
	else
	{
		Warning( "NIHI-LaunchMortarsInternal - Cannot calculate positions for mortars. \n" );
	}
}

void CNPC_Nihilanth::MortarsInternalSpawnSimple( Vector vecOrigin )
{
	static NihiBallzParams_t tempParams;
	tempParams.ballType = 1;
	tempParams.m_fScale = 1.0f;
	tempParams.m_fActivationDelay = sk_nihi_mortar_time_sleep_max.GetFloat() * RandomFloat( 0.85f, 1.15f );
	tempParams.m_nActualExplosionType = 0;
	tempParams.m_fExplosionDmg = sk_nihi_mortar_dmg_explode.GetFloat();
	tempParams.m_fExplosionDelay = sk_nihi_mortar_time_warning_max.GetFloat() * RandomFloat( 0.85f, 1.15f );
	tempParams.m_fExplosionRadius = sk_nihi_mortar_dmg_radius.GetFloat();
	tempParams.m_bDamageOverTime = false;
	tempParams.m_fDOTDamageRadius = sk_nihi_mortar_dmg_radius.GetFloat();
	tempParams.m_pTarget = NULL;
	tempParams.m_fPredictionTime = 0;
	tempParams.m_fVelocityTime = 0;
	tempParams.m_vecVelocity = vec3_origin;
	Vector vecSpawn = vecOrigin;
	CNihiBallz::Shoot( this, vecSpawn, tempParams );
}
void CNPC_Nihilanth::LaunchTelekinesis( void )
{
	switch ( m_tNHState )
	{
	case NH_STATE_PHASE1:
		{
			PsychokinesisAttackConfiguration config;
			config.m_flDelayTime = 0.125f;
			config.m_flDelayTimeIncrement = 0.125f;
			config.m_flLiftTime = 2.0f;
			config.m_vecLiftDirection = Vector( 0.0f, 0.0f, 1.0f );
			config.m_flLiftForceStarting = 128.0f;
			config.m_flLiftForceEnding = 256.0f;
			config.m_flHoldTime = 0.375f;
			config.m_flHoldTimeIncrement = 0.375f;
			config.m_flLaunchTime = 8.0f;
			config.m_flLaunchForceStarting = 256.0f;
			config.m_flLaunchForceEnding = 4096.0f;
			config.m_pLaunchTargetEntity = GetEnemy();
			config.m_pPossiblePsychokinesisEventListener = this;
			m_AttackPsychokinesis.FindAndSelectPsychokinesisObjectsByName( "phyxprop", 2, 1.0f, 1048576.0f, GetAbsOrigin(), 1048576.0f, false );
			m_AttackPsychokinesis.LaunchSelectedObjects( config );
			myParams.arrAtks[NIHI_WT_TELEKINESIS].DoAttack( 4.0f );
		}
		break;

	case NH_STATE_PHASE2:
		{
			PsychokinesisAttackConfiguration config;
			config.m_flDelayTime = 0.125f;
			config.m_flDelayTimeIncrement = 0.125f;
			config.m_flLiftTime = 1.0f;
			config.m_vecLiftDirection = Vector( 0.0f, 0.0f, 1.0f );
			config.m_flLiftForceStarting = 128.0f;
			config.m_flLiftForceEnding = 256.0f;
			config.m_flHoldTime = 0.375f;
			config.m_flHoldTimeIncrement = 0.375f;
			config.m_flLaunchTime = 8.0f;
			config.m_flLaunchForceStarting = 512.0f;
			config.m_flLaunchForceEnding = 4096.0f;
			config.m_pLaunchTargetEntity = GetEnemy();
			config.m_pPossiblePsychokinesisEventListener = this;
			m_AttackPsychokinesis.FindAndSelectPsychokinesisObjectsByName( "phyxprop", 4, 1.0f, 1048576.0f, GetAbsOrigin(), 1048576.0f, false );
			m_AttackPsychokinesis.LaunchSelectedObjects( config );
			myParams.arrAtks[NIHI_WT_TELEKINESIS].DoAttack( 4.0f );
		}
		break;

	case NH_STATE_PHASE3:
	case NH_STATE_PHASE4:
	case NH_STATE_TELEKENESIS:
		{
			PsychokinesisAttackConfiguration config;
			config.m_flDelayTime = 0.125f;
			config.m_flDelayTimeIncrement = 0.125f;
			config.m_flLiftTime = 2.0f;
			config.m_vecLiftDirection = Vector( 0.0f, 0.0f, 1.0f );
			config.m_flLiftForceStarting = 128.0f;
			config.m_flLiftForceEnding = 256.0f;
			config.m_flHoldTime = 0.375f;
			config.m_flHoldTimeIncrement = 0.375f;
			config.m_flLaunchTime = 8.0f;
			config.m_flLaunchForceStarting = 1024.0f;
			config.m_flLaunchForceEnding = 8192.0f;
			config.m_pLaunchTargetEntity = GetEnemy();
			config.m_pPossiblePsychokinesisEventListener = this;
			m_AttackPsychokinesis.FindAndSelectPsychokinesisObjectsByName( "phyxprop", 4, 1.0f, 1048576.0f, GetAbsOrigin(), 1048576.0f, false );
			m_AttackPsychokinesis.LaunchSelectedObjects( config );
			myParams.arrAtks[NIHI_WT_TELEKINESIS].DoAttack( 2.0f );
		}
		break;
	}

	myParams.NotifyAttackInternal( NIHI_WT_TELEKINESIS, false );
}
bool CNPC_Nihilanth::IsMassCenterOfPhysicsObjectVisibleAtOffset( const CBaseEntity *pViewer, const CBaseEntity *pObject, Vector vecOffset ) const
{
	if ( !pViewer )
		return false;
	if ( !pObject )
		return false;

	IPhysicsObject *pPhysics = pObject->VPhysicsGetObject();
	if ( !pPhysics )
		return false;

	Vector vecEye = pViewer->GetAbsOrigin() + pViewer->GetViewOffset();

	Vector vecMassCenter;
	pPhysics->LocalToWorld( &vecMassCenter, pPhysics->GetMassCenterLocalSpace() );

	Vector vecDir = vecMassCenter - vecEye;
	VectorNormalize( vecDir );

	trace_t tr;
	UTIL_TraceLine( vecEye, vecEye + vecDir * 65536.0f, MASK_VISIBLE_AND_NPCS, pViewer, COLLISION_GROUP_NONE, &tr );
	if ( tr.m_pEnt == pObject )
	{
		tr.endpos += vecOffset;
		trace_t trBack;
		UTIL_TraceLine( tr.endpos, tr.startpos, MASK_VISIBLE_AND_NPCS, pObject, COLLISION_GROUP_NONE, &trBack );
		return trBack.m_pEnt == pViewer;
	}

	return false;
}
bool CNPC_Nihilanth::IsPhysicsObjectAvailableToBeSelected( const CBaseEntity *pObject, float flMaxDist ) const
{
	if ( pObject && pObject->VPhysicsGetObject() )
	{
		bool bAvailable = true;
		for ( int i = 0; i < m_selectedTelekinesisObjectsList.Count() && bAvailable; i++ )
		{
			if ( m_selectedTelekinesisObjectsList[i] == pObject )
				bAvailable = false;
		}

		if ( bAvailable )
		{
			CBaseEntity *pEntity;
			for ( CEntitySphereQuery sphere( GetAbsOrigin(), flMaxDist ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
			{
				CNPC_Xontroller *pXontroller = dynamic_cast<CNPC_Xontroller *>( pEntity );
				if ( !pXontroller )
					continue;

				for ( int i = 0; i < pXontroller->m_selectedTelekinesisObjectsList.Count(); i++ )
				{
					if ( pXontroller->m_selectedTelekinesisObjectsList[i] == pObject )
						return false;
				}
			}
			return true;
		}
	}
	return false;
}
bool CNPC_Nihilanth::TelekinesisSelectObjects( int nCount, float flMinimumWeight, float flMaximumWeight, float flRadius, bool bVisibleToEnemy )
{
	CHandle<CBaseEntity> objects[512];
	int nObjects = 0;

	CBaseEntity *pObject;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), flRadius ); ( pObject = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		if ( pObject->GetMoveType() != MOVETYPE_VPHYSICS )
			continue;

		IPhysicsObject *pPhysics = pObject->VPhysicsGetObject();
		if ( !pPhysics )
			continue;

		float flMass = pPhysics->GetMass();
		if ( flMass >= flMinimumWeight && flMass <= flMaximumWeight )
		{
			if ( IsMassCenterOfPhysicsObjectVisibleAtOffset( this, pObject, Vector( 0.0f, 0.0f, 0.0f ) ) )
			{
				if ( !bVisibleToEnemy || IsMassCenterOfPhysicsObjectVisibleAtOffset( GetEnemy(), pObject, Vector( 0.0f, 0.0f, 256.0f ) ) )
				{
					if ( IsPhysicsObjectAvailableToBeSelected( pObject, flRadius * 1.5f ) )
					{
						objects[nObjects] = pObject;
						nObjects++;
					}
				}
			}
		}
	}

	m_selectedTelekinesisObjectsList.RemoveAll();
	if ( nObjects > 0 )
	{
		std::random_shuffle( objects, objects + nObjects );
		m_selectedTelekinesisObjectsList.AddMultipleToTail( MIN( nCount, nObjects ), objects );
		return true;
	}

	return false;
}
void CNPC_Nihilanth::TelekinesisThrowSelectedObjects( bool bSmash )
{
	Vector vecEye = GetAbsOrigin() + GetViewOffset();
	Vector vecTarget = GetTelekinesisTargetPosition();

	for ( int i = m_selectedTelekinesisObjectsList.Count() - 1; i >= 0; i-- )
	{
		CBaseEntity *pObject = m_selectedTelekinesisObjectsList[i];
		if ( !pObject )
			continue;

		if ( bSmash )
		{
			vecTarget = pObject->CollisionProp()->WorldSpaceCenter();
			vecTarget.z -= 65536.0f;
		}

		float flImpulse = m_flTelekinesisThrowImpulse * 0.6f + RandomFloat( 0.0f, m_flTelekinesisThrowImpulse ) * 0.4f;
		Vector vecVelocity = vecTarget - pObject->CollisionProp()->WorldSpaceCenter();
		VectorNormalize( vecVelocity );
		vecVelocity *= flImpulse;

		CBreakableProp *pProp = dynamic_cast<CBreakableProp *>( pObject );
		if ( pProp )
		{
			pProp->OnPhysGunDrop( NULL, LAUNCHED_BY_CANNON );
			pProp->SetInteraction( PROPINTER_PHYSGUN_FIRST_BREAK );
		}

		CPhysicsProp *pPhysicsProp = dynamic_cast<CPhysicsProp *>( pObject );
		if ( pPhysicsProp )
		{
			// CPhysicsProp's m_flPhysicsDamageScale / m_flPhysicsDamageLimit; 32-bit builds write them at the retail offsets
#ifdef PLATFORM_64BITS
			pPhysicsProp->m_flPhysicsDamageScale = m_flTelekinesisPhysicsDamageScale;
			pPhysicsProp->m_flPhysicsDamageLimit = m_flTelekinesisPhysicsDamageLimit;
#else
			*(float *)( (byte *)pPhysicsProp + 0x700 ) = m_flTelekinesisPhysicsDamageScale;
			*(float *)( (byte *)pPhysicsProp + 0x704 ) = m_flTelekinesisPhysicsDamageLimit;
#endif
		}

		IPhysicsObject *pPhysics = pObject->VPhysicsGetObject();
		if ( pPhysics )
		{
			pPhysics->EnableDrag( false );
			pPhysics->SetVelocityInstantaneous( &vecVelocity, NULL );
			pPhysics->ApplyTorqueCenter( vecVelocity * ( 500.0f / ( pPhysics->GetMass() + 0.00012207031f ) ) );
		}
	}
}

#ifdef _MSC_VER
void NIHI_ATTACK_WT_t::RemoveExpiredTimes( float flTime )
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

bool NIHI_ATTACK_WT_t::CanAttack( float flTime ) const
{
	return flTime > fNextTime && ( listTimes.Count() < nCount || nCount == 0 );
}
#endif

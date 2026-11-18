//========= Copyright Crowbar Collective, All rights reserved. ============//

#include "cbase.h"
#include "ai_basemarine.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar npc_marines_melee_dmg( "npc_marines_melee_dmg", "0", 0 );
ConVar npc_marines_melee_viewpunch( "npc_marines_melee_viewpunch", "0", 0 );
ConVar npc_marines_crouch( "npc_marines_crouch", "1", 0 );
ConVar npc_marines_crouch_delay( "npc_marines_crouch_delay", "5", 0 );
ConVar npc_marines_crouch_min_dist( "npc_marines_crouch_min_dist", "360", 0 );
ConVar npc_marines_crouch_min_health( "npc_marines_crouch_min_health", "15", 0 );
ConVar npc_marines_movement_speed( "npc_marines_movement_speed", "1.0", 0 );
ConVar npc_marines_grenade_throw_speed( "npc_marines_grenade_throw_speed", "650", 0 );
ConVar npc_marines_grenade_throw_timer( "npc_marines_grenade_throw_timer", "3.5", 0 );
ConVar npc_marines_grenade_flush_time( "npc_marines_grenade_flush_time", "3.0", 0 );
ConVar npc_marines_grenade_throw_dist( "npc_marines_grenade_throw_dist", "256", 0 );
ConVar npc_marines_min_grenade_clear_dist( "npc_marines_min_grenade_clear_dist", "250", 0 );
ConVar npc_marines_detenator_mp5_airspeed( "npc_marines_detenator_mp5_airspeed", "650", 0 );
ConVar npc_marines_limp_health( "npc_marines_limp_health", "20", 0 );
ConVar npc_marines_max_concurrent_charges( "npc_marines_max_concurrent_charges", "2", 0 );
ConVar npc_marines_time_between_charges( "npc_marines_time_between_charges", "5", 0 );


void CAI_BaseMarine::Spawn()
{
	BaseClass::Spawn();
}

void CAI_BaseMarine::Precache()
{
	BaseClass::Precache();
}

void CAI_BaseMarine::Activate()
{
	BaseClass::Activate();
}

void CAI_BaseMarine::OnRestore()
{
	BaseClass::OnRestore();
}

Class_T CAI_BaseMarine::Classify()
{
	return BaseClass::Classify();
}

void CAI_BaseMarine::TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 )
{
	BaseClass::TraceAttack( a0, a1, a2, a3 );
}

void CAI_BaseMarine::Event_Killed( CTakeDamageInfo const& a0 )
{
	BaseClass::Event_Killed( a0 );
}

void CAI_BaseMarine::ModifyOrAppendCriteria( AI_CriteriaSet& a0 )
{
	BaseClass::ModifyOrAppendCriteria( a0 );
}

Vector CAI_BaseMarine::EyePosition()
{
	return BaseClass::EyePosition();
}

Vector CAI_BaseMarine::BodyTarget( Vector const& a0, bool a1 )
{
	return BaseClass::BodyTarget( a0, a1 );
}

bool CAI_BaseMarine::FVisible( CBaseEntity* a0, int a1, CBaseEntity** a2 )
{
	return BaseClass::FVisible( a0, a1, a2 );
}

float CAI_BaseMarine::GetIdealSpeed() const
{
	return BaseClass::GetIdealSpeed();
}

float CAI_BaseMarine::GetIdealAccel() const
{
	return BaseClass::GetIdealAccel();
}

void CAI_BaseMarine::StudioFrameAdvance()
{
	BaseClass::StudioFrameAdvance();
}

void CAI_BaseMarine::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

bool CAI_BaseMarine::HandleInteraction( int a0, void* a1, CBaseCombatCharacter* a2 )
{
	return BaseClass::HandleInteraction( a0, a1, a2 );
}

Activity CAI_BaseMarine::NPC_TranslateActivity( Activity a0 )
{
	return BaseClass::NPC_TranslateActivity( a0 );
}

Vector CAI_BaseMarine::Weapon_ShootPosition()
{
	return BaseClass::Weapon_ShootPosition();
}

int CAI_BaseMarine::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Alive( a0 );
}

bool CAI_BaseMarine::BecomeRagdoll( CTakeDamageInfo const& a0, Vector const& a1 )
{
	return BaseClass::BecomeRagdoll( a0, a1 );
}

WeaponProficiency_t CAI_BaseMarine::CalcWeaponProficiency( CBaseCombatWeapon* a0 )
{
	return BaseClass::CalcWeaponProficiency( a0 );
}

Vector CAI_BaseMarine::GetSuppressionPoint()
{
	return BaseClass::GetSuppressionPoint();
}

bool CAI_BaseMarine::AllowPathSimplification()
{
	return BaseClass::AllowPathSimplification();
}

void CAI_BaseMarine::PostNPCInit()
{
	BaseClass::PostNPCInit();
}

bool CAI_BaseMarine::CreateComponents()
{
	return BaseClass::CreateComponents();
}

void CAI_BaseMarine::GatherConditions()
{
	BaseClass::GatherConditions();
}

void CAI_BaseMarine::PrescheduleThink()
{
	BaseClass::PrescheduleThink();
}

void CAI_BaseMarine::OnStartSchedule( int a0 )
{
	BaseClass::OnStartSchedule( a0 );
}

int CAI_BaseMarine::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

int CAI_BaseMarine::SelectFailSchedule( int a0, int a1, int a2 )
{
	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

int CAI_BaseMarine::TranslateSchedule( int a0 )
{
	return BaseClass::TranslateSchedule( a0 );
}

void CAI_BaseMarine::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CAI_BaseMarine::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

void CAI_BaseMarine::TaskFail( int a0 )
{
	BaseClass::TaskFail( a0 );
}

void CAI_BaseMarine::TaskFail( char const* a0 )
{
	BaseClass::TaskFail( a0 );
}

void CAI_BaseMarine::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();
}

void CAI_BaseMarine::PlayFlinchGesture()
{
	BaseClass::PlayFlinchGesture();
}

int CAI_BaseMarine::SelectFlinchSchedule()
{
	return BaseClass::SelectFlinchSchedule();
}

void CAI_BaseMarine::SetCondition( int a0 )
{
	BaseClass::SetCondition( a0 );
}

NPC_STATE CAI_BaseMarine::SelectIdealState()
{
	return BaseClass::SelectIdealState();
}

void CAI_BaseMarine::SetActivity( Activity a0 )
{
	BaseClass::SetActivity( a0 );
}

bool CAI_BaseMarine::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

int CAI_BaseMarine::GetSoundInterests()
{
	return BaseClass::GetSoundInterests();
}

float CAI_BaseMarine::HearingSensitivity()
{
	return BaseClass::HearingSensitivity();
}

bool CAI_BaseMarine::ShouldPickADeathPose()
{
	return BaseClass::ShouldPickADeathPose();
}

bool CAI_BaseMarine::IsMedic()
{
	return BaseClass::IsMedic();
}

void CAI_BaseMarine::DeathSound( CTakeDamageInfo const& a0 )
{
	BaseClass::DeathSound( a0 );
}

void CAI_BaseMarine::AlertSound()
{
	BaseClass::AlertSound();
}

void CAI_BaseMarine::IdleSound()
{
	BaseClass::IdleSound();
}

void CAI_BaseMarine::PainSound( CTakeDamageInfo const& a0 )
{
	BaseClass::PainSound( a0 );
}

void CAI_BaseMarine::LostEnemySound()
{
	BaseClass::LostEnemySound();
}

void CAI_BaseMarine::FoundEnemySound()
{
	BaseClass::FoundEnemySound();
}

void CAI_BaseMarine::SpeakSentence( int a0 )
{
	BaseClass::SpeakSentence( a0 );
}

bool CAI_BaseMarine::MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 )
{
	return BaseClass::MovementCost( a0, a1, a2, a3, a4, a5 );
}

float CAI_BaseMarine::MaxYawSpeed()
{
	return BaseClass::MaxYawSpeed();
}

float CAI_BaseMarine::GetJumpGravity() const
{
	return BaseClass::GetJumpGravity();
}

bool CAI_BaseMarine::OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 )
{
	return BaseClass::OverrideMoveFacing( a0, a1 );
}

bool CAI_BaseMarine::IsCurTaskContinuousMove()
{
	return BaseClass::IsCurTaskContinuousMove();
}

Vector CAI_BaseMarine::EyeOffset( Activity a0 )
{
	return BaseClass::EyeOffset( a0 );
}

bool CAI_BaseMarine::UpdateEnemyMemory( CBaseEntity* a0, Vector const& a1, CBaseEntity* a2 )
{
	return BaseClass::UpdateEnemyMemory( a0, a1, a2 );
}

float CAI_BaseMarine::GetReactionDelay( CBaseEntity* a0 )
{
	return BaseClass::GetReactionDelay( a0 );
}

int CAI_BaseMarine::RangeAttack2Conditions( float a0, float a1 )
{
	return BaseClass::RangeAttack2Conditions( a0, a1 );
}

int CAI_BaseMarine::MeleeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack1Conditions( a0, a1 );
}

bool CAI_BaseMarine::OnBeginMoveAndShoot()
{
	return BaseClass::OnBeginMoveAndShoot();
}

void CAI_BaseMarine::OnEndMoveAndShoot()
{
	BaseClass::OnEndMoveAndShoot();
}

bool CAI_BaseMarine::WeaponLOSCondition( Vector const& a0, Vector const& a1, bool a2 )
{
	return BaseClass::WeaponLOSCondition( a0, a1, a2 );
}

bool CAI_BaseMarine::IsWaitingToRappel()
{
	return BaseClass::IsWaitingToRappel();
}

void CAI_BaseMarine::BeginRappel()
{
	BaseClass::BeginRappel();
}

bool CAI_BaseMarine::IsSquadmateInSpread( Vector const& a0, Vector const& a1, float a2, float a3 )
{
	return BaseClass::IsSquadmateInSpread( a0, a1, a2, a3 );
}

Vector CAI_BaseMarine::GetActualShootPosition( Vector const& a0 )
{
	return BaseClass::GetActualShootPosition( a0 );
}

bool CAI_BaseMarine::ShouldMoveAndShoot()
{
	return BaseClass::ShouldMoveAndShoot();
}

void CAI_BaseMarine::NotifyDeadFriend( CBaseEntity* a0 )
{
	BaseClass::NotifyDeadFriend( a0 );
}

const char* CAI_BaseMarine::GetSquadSlotDebugName( int a0 )
{
	return BaseClass::GetSquadSlotDebugName( a0 );
}

Vector CAI_BaseMarine::GetCrouchEyeOffset()
{
	return BaseClass::GetCrouchEyeOffset();
}

bool CAI_BaseMarine::CreateBehaviors()
{
	return BaseClass::CreateBehaviors();
}

bool CAI_BaseMarine::PickTacticalLookTarget( AILookTargetArgs_t* a0 )
{
	return BaseClass::PickTacticalLookTarget( a0 );
}

const char * CAI_BaseMarine::SelectRandomExpressionForState( NPC_STATE a0 )
{
	return BaseClass::SelectRandomExpressionForState( a0 );
}

bool CAI_BaseMarine::IsCommander()
{
	return false;
}

bool CAI_BaseMarine::IsGrenadier()
{
	return false;
}

bool CAI_BaseMarine::CanThrowGrenade( Vector const& a0 )
{
	return false;
}

void CAI_BaseMarine::ChooseWeapon()
{
	;
}

void CAI_BaseMarine::SelectModel()
{
	;
}

void CAI_BaseMarine::SelectWeapon()
{
	;
}

void CAI_BaseMarine::InputLookOff( inputdata_t &inputdata )
{
}

void CAI_BaseMarine::InputLookOn( inputdata_t &inputdata )
{
}

void CAI_BaseMarine::InputStartPatrolling( inputdata_t &inputdata )
{
}

void CAI_BaseMarine::InputStopPatrolling( inputdata_t &inputdata )
{
}

void CAI_BaseMarine::InputAssault( inputdata_t &inputdata )
{
}

void CAI_BaseMarine::InputHitByBugbait( inputdata_t &inputdata )
{
}

void CAI_BaseMarine::InputThrowGrenadeAtTarget( inputdata_t &inputdata )
{
}

void CAI_BaseMarine::InputRopeLength( inputdata_t &inputdata )
{
}

void CAI_BaseMarine::InputRappelAttachment( inputdata_t &inputdata )
{
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CAI_BaseMarine )	// base CAI_PlayerAlly
	DEFINE_FIELD( m_vecTossVelocity, FIELD_VECTOR ),	// +0x1148
	DEFINE_FIELD( m_hForcedGrenadeTarget, FIELD_EHANDLE ),	// +0x1154
	DEFINE_FIELD( m_bShouldPatrol, FIELD_BOOLEAN ),	// +0x1158
	DEFINE_FIELD( m_bFirstEncounter, FIELD_BOOLEAN ),	// +0x1159
	DEFINE_FIELD( m_flNextPainSoundTime, FIELD_TIME ),	// +0x115c
	DEFINE_FIELD( m_flNextAlertSoundTime, FIELD_TIME ),	// +0x1160
	DEFINE_FIELD( m_flNextGrenadeCheck, FIELD_TIME ),	// +0x1164
	DEFINE_FIELD( m_flNextLostSoundTime, FIELD_TIME ),	// +0x1168
	DEFINE_FIELD( m_flAlertPatrolTime, FIELD_TIME ),	// +0x116c
	DEFINE_FIELD( m_flNextAltFireTime, FIELD_TIME ),	// +0x1170
	DEFINE_FIELD( m_nShots, FIELD_INTEGER ),	// +0x1174
	DEFINE_FIELD( m_flShotDelay, FIELD_FLOAT ),	// +0x1178
	DEFINE_FIELD( m_flStopMoveShootTime, FIELD_TIME ),	// +0x117c
	DEFINE_FIELD( m_flStopAttackingTime, FIELD_TIME ),	// +0x1184
	DEFINE_KEYFIELD( m_iNumGrenades, FIELD_INTEGER, "NumGrenades" ),	// +0x1180
	DEFINE_FIELD( m_iLastAnimEventHandled, FIELD_INTEGER ),	// +0x1488
	DEFINE_FIELD( m_vecAlternativeFireTarget, FIELD_VECTOR ),	// +0x148c
	DEFINE_KEYFIELD( m_iTacticalVariant, FIELD_INTEGER, "tacticalvariant" ),	// +0x1498
	DEFINE_KEYFIELD( m_iPathfindingVariant, FIELD_INTEGER, "pathfindingvariant" ),	// +0x149c
	DEFINE_FIELD( m_flLastMovementTagTime, FIELD_TIME ),	// +0x1484
//	DEFINE_INPUTFUNC( FIELD_VOID, "LookOff", InputLookOff ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "LookOn", InputLookOn ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "StartPatrolling", InputStartPatrolling ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "StopPatrolling", InputStopPatrolling ),
//	DEFINE_INPUTFUNC( FIELD_STRING, "Assault", InputAssault ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "HitByBugbait", InputHitByBugbait ),
//	DEFINE_INPUTFUNC( FIELD_STRING, "ThrowGrenadeAtTarget", InputThrowGrenadeAtTarget ),
//	DEFINE_INPUTFUNC( FIELD_FLOAT, "RopeLength", InputRopeLength ),
//	DEFINE_INPUTFUNC( FIELD_INTEGER, "RappelAttachment", InputRappelAttachment ),
	DEFINE_FIELD( m_vecSuppressionPoint, FIELD_VECTOR ),	// +0x1444
	DEFINE_FIELD( m_vecLastReasonableSuppressionPoint, FIELD_VECTOR ),	// +0x1450
	DEFINE_FIELD( m_flNextSuppressionPointUpdate, FIELD_TIME ),	// +0x145c
	DEFINE_FIELD( m_iSuppressionLastResortFailedExecutionsCount, FIELD_INTEGER ),	// +0x1460
	DEFINE_FIELD( m_flNextCowardiceActTime, FIELD_TIME ),	// +0x1464
	DEFINE_FIELD( m_flNextCareAboutIncomingDangerTime, FIELD_TIME ),	// +0x1468
	DEFINE_FIELD( m_bScaredButWillShoot, FIELD_BOOLEAN ),	// +0x146c
	DEFINE_FIELD( m_bShouldRunWhileAdvancing, FIELD_BOOLEAN ),	// +0x146d
	DEFINE_FIELD( m_flRestrainedAdvancePeriod, FIELD_FLOAT ),	// +0x1470
	DEFINE_FIELD( m_bSavedIsVisibleByEnemyWhileHiding, FIELD_BOOLEAN ),	// +0x1474
	DEFINE_FIELD( m_flLastTimeVisibleByEnemyWhileHiding, FIELD_TIME ),	// +0x1478
END_DATADESC()

AI_BEGIN_CUSTOM_NPC( npc_cai_basemarine, CAI_BaseMarine )
AI_END_CUSTOM_NPC()


int CAI_BaseMarine::CMarineStandoffBehavior::SelectScheduleAttack()
{
	return BaseClass::SelectScheduleAttack();
}

int CAI_MarineAssaultBehavior::TranslateSchedule( int scheduleType )
{
	return BaseClass::TranslateSchedule( scheduleType );
}

bool CAI_MarineAssaultBehavior::ShouldTakeCoverFromSound( CSound *pSound )
{
	return false;
}

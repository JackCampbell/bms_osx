//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "npcevent.h"
#include "ai_baseactor.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_force_leap.h"
#include "ai_squadslot.h"
#include "ai_squad.h"
#include "bms_basedetenator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


// npc_alien_grunt: armoured alien grunt. 120 health; shoots hornets at 60-4096 units, claws within 128.
// All "0" defaults below are replaced by skill.cfg. npc_alien_grunt_elite reads the same sk_alien_grunt_* cvars,
// npc_alien_grunt_melee uses sk_mgrunt_* and npc_xen_grunt uses sk_xen_grunt_*.
// In a squad one grunt runs at the enemy and up to two others shoot (SelectCombatSchedule). A grunt without a
// squad always runs at an enemy it can see and reach.

ConVar sk_alien_grunt_health( "sk_alien_grunt_health", "0", 0 );
ConVar sk_alien_grunt_hornet_min_range( "sk_alien_grunt_hornet_min_range", "0", 0 );
ConVar sk_alien_grunt_hornet_max_range( "sk_alien_grunt_hornet_max_range", "0", 0 );
ConVar sk_alien_grunt_melee_range( "sk_alien_grunt_melee_range", "0", 0 );
ConVar sk_alien_grunt_melee_jump_range( "sk_alien_grunt_melee_jump_range", "0", 0 );	// 166 shipped
ConVar sk_alien_grunt_melee_dmg( "sk_alien_grunt_melee_dmg", "0", 0 );	// 30 shipped, both claws
ConVar sk_alien_grunt_melee_viewpunch( "sk_alien_grunt_melee_viewpunch", "0", 0 );
ConVar sk_alien_grunt_melee_viewpunch_lowattack( "sk_alien_grunt_melee_viewpunch_lowattack", "0", 0 );
ConVar sk_alien_grunt_front_dmg_scale( "sk_alien_grunt_front_dmg_scale", "0", 0 );	// Never read: armour does nothing
ConVar sk_alien_grunt_turn_speed( "sk_alien_grunt_turn_speed", "50", 0 );	// Degrees per 0.1 s
// Nothing reads the two rage cvars.
ConVar sk_alien_grunt_rage_threshold( "sk_alien_grunt_rage_threshold", "0", 0 );
ConVar sk_alien_grunt_rage_reset_delay( "sk_alien_grunt_rage_reset_delay", "0", 0 );
// Seconds between hornets (RangeAttack).
ConVar sk_alien_grunt_burst_interval_min( "sk_alien_grunt_burst_interval_min", "0.0625", 0 );
ConVar sk_alien_grunt_burst_interval_max( "sk_alien_grunt_burst_interval_max", "0.25", 0 );
// Number of attack animations before a rest, not number of hornets.
ConVar sk_alien_grunt_burst_shot_count_min( "sk_alien_grunt_burst_shot_count_min", "8", 0 );
ConVar sk_alien_grunt_burst_shot_count_max( "sk_alien_grunt_burst_shot_count_max", "12", 0 );
// Rest between bursts in seconds: 0.5 to 1.25 shipped (skill.cfg).
ConVar sk_alien_grunt_shot_rest_interval_min( "sk_alien_grunt_shot_rest_interval_min", "0.25", 0 );
ConVar sk_alien_grunt_shot_rest_interval_max( "sk_alien_grunt_shot_rest_interval_max", "0.75", 0 );

extern ConVar sk_detenator_hornet_intial_speed;

bool BreakOrDropPlayerHeldItem( CBaseEntity *pAttacker, CBaseEntity *pHitEntity, CTakeDamageInfo *pInfo, float flDamage );

// Animation events: RANGE_ATTACK1 fires one hornet, MELEE_ATTACK_HIGH hits with the left claw,
// MELEE_ATTACK_LOW with the right one.
int AE_AGRUNT_RANGE_ATTACK1;
int AE_AGRUNT_MELEE_ATTACK_HIGH;
int AE_AGRUNT_MELEE_ATTACK_LOW;

enum
{
	SCHED_AGRUNT_ADVANCE = LAST_SHARED_SCHEDULE,	// 88
	SCHED_AGRUNT_PATROL,	// 89
	SCHED_AGRUNT_ESTABLISH_LINE_OF_FIRE,	// 90
};

class CNPC_AlienGrunt : public CAI_BaseActor
{
public:
	static const float RANGE_ATTACK_DOT;
	static const float MELEE1_ATTACK_DOT;
	static const float MELEE2_ATTACK_DOT;

	static const char *LEFT_CLAW_ATTACHMENT_NAME;
	static const char *RIGHT_CLAW_ATTACHMENT_NAME;
	static const char *MUZZLE_ATTACHMENT_NAME;
	static const char *AGRUNT_ARMORED_MDL;

	DECLARE_CLASS( CNPC_AlienGrunt, CAI_BaseActor );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual int SelectSchedule();
	int SelectCombatSchedule();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
	virtual bool OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 );
	virtual void OnUpdateShotRegulator();
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual float InnateRange1MinRange();
	virtual float InnateRange1MaxRange();

	enum
	{
		SQUAD_SLOT_CHARGE = LAST_SHARED_SQUADSLOT,
	};

	float InnateMelee1MaxRange() const;
	float InnateMelee2MaxRange() const;
	void MeleeAttack( bool bLow );
	void RangeAttack();
	void ThrowSnark();
	void AnnounceAttack();
	void ShoveHitWorldSound();
	void ShoveHitEntitySound();
	void RangeAttackSound();
	virtual const char* GetSquadSlotDebugName( int a0 );
	virtual bool CreateBehaviors();

	DEFINE_CUSTOM_AI;

private:
	CAI_ActBusyBehavior		m_ActBusyBehavior;	// 0x1064
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x10dc
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x1110
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;	// 0x11dc
	// m_Timer1200: next shot at a hidden enemy. m_Timer120c: would delay the jump claw, but is never started.
	// m_Timer1218: next hornet.
	CountdownTimer	m_Timer1200;	// 0x1200
	CountdownTimer	m_Timer120c;	// 0x120c
	CountdownTimer	m_Timer1218;	// 0x1218
	// sizeof 4644 (0x1224)
};

// Cosines: 30 degrees to either side for hornets and claw, 37.5 for the jump claw.
const float CNPC_AlienGrunt::RANGE_ATTACK_DOT = 0.8660254f;
const float CNPC_AlienGrunt::MELEE1_ATTACK_DOT = 0.8660254f;
const float CNPC_AlienGrunt::MELEE2_ATTACK_DOT = 0.79335334f;

const char *CNPC_AlienGrunt::LEFT_CLAW_ATTACHMENT_NAME = "leftclaw";
const char *CNPC_AlienGrunt::RIGHT_CLAW_ATTACHMENT_NAME = "rightclaw";
const char *CNPC_AlienGrunt::MUZZLE_ATTACHMENT_NAME = "muzzle";
const char *CNPC_AlienGrunt::AGRUNT_ARMORED_MDL = "models/xenians/agrunt.mdl";

void CNPC_AlienGrunt::Spawn()
{
	Precache();

	SetModel( STRING( GetModelName() ) );

	BaseClass::Spawn();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetHullType( HULL_AGRUNT );
	SetHullSizeNormal();
	SetMoveType( MOVETYPE_STEP );
	SetNavType( NAV_GROUND );

	SetDefaultEyeOffset();
	m_flFieldOfView = -0.7f;							// Sees all but the 90 degrees behind it
	SetBloodColor( BLOOD_COLOR_YELLOW );
	m_iHealth = sk_alien_grunt_health.GetInt();
	m_flNextAttack = 0;

	AddSpawnFlags( SF_NPC_LONG_RANGE );

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND );
	CapabilitiesAdd( bits_CAP_USE | bits_CAP_AUTO_DOORS | bits_CAP_OPEN_DOORS );
	CapabilitiesAdd( bits_CAP_SQUAD | bits_CAP_FRIENDLY_DMG_IMMUNE | bits_CAP_NO_HIT_SQUADMATES );
	CapabilitiesAdd( bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_USE_SHOT_REGULATOR | bits_CAP_AIM_GUN );
	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK2 );
	CapabilitiesAdd( bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE );

	m_HackedGunPos = Vector( 0, 0, 48 );

	OnUpdateShotRegulator();
	GetShotRegulator()->Reset( true );

	NPCInit();

	SetDistLook( 4096 );								// NPCInit sets 6000 for long range NPCs, so this must come after it
}

void CNPC_AlienGrunt::Precache()
{
	PrecacheModel( AGRUNT_ARMORED_MDL );
	SetModelName( MAKE_STRING( AGRUNT_ARMORED_MDL ) );

	UTIL_PrecacheOther( "grenade_hornet" );
	UTIL_PrecacheOther( "npc_snark" );

	PrecacheScriptSound( "npc_sounds_alien_grunt.Idle" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Alert" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Pain" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Die" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.MeleeAttack" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.ShoveHit" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Jump" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Land" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.MeleeHigh" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.MeleeLow" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Step" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.AnnounceAttack" );
	PrecacheScriptSound( "weapon_hivehand.Single_NPC" );

	PrecacheParticleSystem( "agrunt_spineglow" );

	PropBreakablePrecacheAll( GetModelName() );

	BaseClass::Precache();
}

Class_T CNPC_AlienGrunt::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

void CNPC_AlienGrunt::HandleAnimEvent( animevent_t* pEvent )
{
	int nEvent = pEvent->Event();
	if ( nEvent == AE_AGRUNT_RANGE_ATTACK1 )
	{
		RangeAttack();
	}
	else if ( nEvent == AE_AGRUNT_MELEE_ATTACK_HIGH )
	{
		MeleeAttack( false );
	}
	else if ( nEvent == AE_AGRUNT_MELEE_ATTACK_LOW )
	{
		MeleeAttack( true );
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

Vector CNPC_AlienGrunt::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return VECTOR_CONE_5DEGREES;
}

// Runs for every schedule choice in combat. OccupyStrategySlot always succeeds for an NPC without a squad, so a
// lone grunt takes the charge branch whenever it sees its enemy and only shoots when it can't reach it.
int CNPC_AlienGrunt::SelectCombatSchedule()
{
	int nSched = BaseClass::SelectSchedule();

	if ( !GetEnemy() )
		return SCHED_AGRUNT_PATROL;

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) || HasCondition( COND_CAN_MELEE_ATTACK2 ) )
		return nSched;

	if ( OccupyStrategySlot( SQUAD_SLOT_CHARGE ) )
	{
		if ( HasStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
			VacateStrategySlot();

		if ( HasCondition( COND_HAVE_ENEMY_LOS ) && HasCondition( COND_SEE_ENEMY ) )
		{
			if ( HasCondition( COND_ENEMY_UNREACHABLE ) )
				return SCHED_RANGE_ATTACK1;

			return SCHED_CHASE_ENEMY;
		}
	}

	if ( !OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
		return nSched;

	if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
		return SCHED_RANGE_ATTACK1;

	if ( HasCondition( COND_ENEMY_OCCLUDED ) )
	{
		// Enemy behind cover: shoot in its direction anyway, once every 5 s
		if ( m_Timer1200.IsElapsed() )
		{
			m_Timer1200.Start( 5.0f );
			return SCHED_RANGE_ATTACK1;
		}
	}

	return SCHED_AGRUNT_ESTABLISH_LINE_OF_FIRE;
}
int CNPC_AlienGrunt::SelectSchedule()
{
	if ( !BehaviorSelectSchedule() )
	{
		if ( m_NPCState == NPC_STATE_COMBAT )
			return SelectCombatSchedule();
	}

	return BaseClass::SelectSchedule();
}

void CNPC_AlienGrunt::StartTask( Task_t const* a0 )
{
	if ( IsCurSchedule( SCHED_MOVE_AWAY_FROM_ENEMY ) )
	{
		if ( a0->iTask == TASK_MOVE_AWAY_PATH )
		{
			Task_t task = { TASK_MOVE_AWAY_PATH, 128.0f };
			BaseClass::StartTask( &task );
			return;
		}
	}

	BaseClass::StartTask( a0 );
}

void CNPC_AlienGrunt::RunTask( Task_t const* a0 )
{
	switch ( a0->iTask )
	{
	case TASK_MELEE_ATTACK2:
		AutoMovement();
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;
	}

	BaseClass::RunTask( a0 );
}

bool CNPC_AlienGrunt::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

void CNPC_AlienGrunt::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

void CNPC_AlienGrunt::AlertSound()
{
	EmitSound( "npc_sounds_alien_grunt.Alert" );
}

void CNPC_AlienGrunt::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

void CNPC_AlienGrunt::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

float CNPC_AlienGrunt::MaxYawSpeed()
{
	return sk_alien_grunt_turn_speed.GetFloat();
}

bool CNPC_AlienGrunt::OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval )
{
	CBaseCombatCharacter *pEnemy = GetEnemyCombatCharacterPointer();
	if ( pEnemy && pEnemy->FVisible( this ) )
	{
		Vector vecEnemyLKP = GetEnemyLKP();
		Vector vecMoveDir = move.dir;
		Vector vecToEnemy = ( vecEnemyLKP - EyePosition() ).Normalized();

		float flDot = DotProduct( vecMoveDir, vecToEnemy );
		// Keep facing the enemy while running, unless the run direction is more than 112.5 degrees away from it
		float flMinDot = -0.38268343f;
		if ( flDot > flMinDot )
		{
			AddFacingTarget( pEnemy, pEnemy->WorldSpaceCenter(), 1.0f, ( flDot - flMinDot ) * 0.25f );
		}
	}

	return BaseClass::OverrideMoveFacing( move, flInterval );
}

void CNPC_AlienGrunt::OnUpdateShotRegulator()
{
	BaseClass::OnUpdateShotRegulator();

	CAI_ShotRegulator *pRegulator = GetShotRegulator();

	float flBurstMin = sk_alien_grunt_burst_interval_min.GetFloat();
	float flBurstMax = sk_alien_grunt_burst_interval_max.GetFloat();
	pRegulator->SetBurstInterval( flBurstMin, flBurstMax );

	float flShotsMin = sk_alien_grunt_burst_shot_count_min.GetFloat();
	float flShotsMax = sk_alien_grunt_burst_shot_count_max.GetFloat();
	pRegulator->SetBurstShotCountRange( flShotsMin, flShotsMax );

	float flRestMin = sk_alien_grunt_shot_rest_interval_min.GetFloat();
	float flRestMax = sk_alien_grunt_shot_rest_interval_max.GetFloat();
	pRegulator->SetRestInterval( flRestMin, flRestMax );
}

int CNPC_AlienGrunt::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( !GetEnemy() )
		return COND_NONE;

	float flMinRange = InnateRange1MinRange();
	float flMaxRange = InnateRange1MaxRange();

	if ( flDist < flMinRange )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > flMaxRange )
		return COND_TOO_FAR_TO_ATTACK;

	if ( flDot < RANGE_ATTACK_DOT )
		return COND_NOT_FACING_ATTACK;

	if ( GetShotRegulator() && GetShotRegulator()->IsInRestInterval() )
		return COND_NONE;

	return COND_CAN_RANGE_ATTACK1;
}

int CNPC_AlienGrunt::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( flDot < MELEE1_ATTACK_DOT )
		return COND_NONE;

	if ( flDist > sk_alien_grunt_melee_range.GetFloat() )
		return COND_NONE;

	if ( GetEnemy() )
	{
#ifdef _MSC_VER
		CBaseEntity *pEnemy = GetEnemy();
		const Vector &vecMine = WorldSpaceCenter();
		const Vector &vecEnemy = pEnemy->WorldSpaceCenter();
#else
		const Vector &vecMine = WorldSpaceCenter();
		const Vector &vecEnemy = GetEnemy()->WorldSpaceCenter();
#endif
		if ( fabs( vecEnemy.z - vecMine.z ) > 80.0f )
			return COND_NONE;
	}

	return COND_CAN_MELEE_ATTACK1;
}

int CNPC_AlienGrunt::MeleeAttack2Conditions( float flDot, float flDist )
{
	if ( flDist < sk_alien_grunt_melee_range.GetFloat() || flDist > sk_alien_grunt_melee_jump_range.GetFloat() || flDot < MELEE2_ATTACK_DOT || !m_Timer120c.IsElapsed() )
		return COND_NONE;

	if ( GetSquad() && GetEnemy() )
	{
		float flMyDistSqr = ( GetAbsOrigin() - GetEnemy()->GetAbsOrigin() ).LengthSqr();

		AISquadIter_t iter;
		for ( CAI_BaseNPC *pSquadMember = GetSquad()->GetFirstMember( &iter ); pSquadMember; pSquadMember = GetSquad()->GetNextMember( &iter ) )
		{
			if ( pSquadMember->IsAlive() && pSquadMember != this )
			{
				// Only the squad member closest to the enemy may use the jump claw
				if ( ( pSquadMember->GetAbsOrigin() - GetEnemy()->GetAbsOrigin() ).LengthSqr() < flMyDistSqr )
					return COND_NONE;
			}
		}
	}

	if ( GetEnemy() )
	{
		Vector vecDir = GetEnemy()->WorldSpaceCenter() - WorldSpaceCenter();
		if ( fabs( vecDir.z ) > 80.0f )
			return COND_NONE;

		trace_t tr;
		float flRange = sk_alien_grunt_melee_jump_range.GetFloat();
		UTIL_TraceHull( WorldSpaceCenter(), WorldSpaceCenter() + vecDir * flRange, Vector( -8, -8, -8 ), Vector( 8, 8, 8 ), MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

		if ( tr.m_pEnt != GetEnemy() )
			return COND_NONE;
	}

	return COND_CAN_MELEE_ATTACK2;
}

float CNPC_AlienGrunt::InnateRange1MinRange()
{
	return sk_alien_grunt_hornet_min_range.GetFloat();
}

float CNPC_AlienGrunt::InnateRange1MaxRange()
{
	return sk_alien_grunt_hornet_max_range.GetFloat();
}

void CNPC_AlienGrunt::RangeAttack()
{
	if ( !GetEnemy() )
		return;

	Vector vecSrc;
	QAngle angAngles;
	if ( !GetAttachment( MUZZLE_ATTACHMENT_NAME, vecSrc, angAngles ) )
		return;

	if ( !m_Timer1218.IsElapsed() )
		return;

	float flMinInterval, flMaxInterval;
	GetShotRegulator()->GetBurstInterval( &flMinInterval, &flMaxInterval );
	m_Timer1218.Start( RandomFloat( flMinInterval, flMaxInterval ) );

	AngularImpulse angImpulse = RandomAngularImpulse( -720, 720 );
	Vector vecTarget = GetEnemy()->BodyTarget( vecSrc ) - Vector( 0, 0, 8 );

	CBlackMesaBaseDetonator *pHornet = CBlackMesaBaseDetonator::Create( DETENATOR_HORNET, vecTarget, vecSrc, sk_detenator_hornet_intial_speed.GetFloat(), this, NULL );
	// Unlike the hornets of the player and the elite grunt, these don't home in: they fly straight to where the
	// enemy was when they were fired. 9 damage to NPCs, 10 to players (skill.cfg).
	pHornet->SetTargetPos( vecTarget );

	pHornet->AcceptInput( "DisableSeeking", this, this, variant_t(), 0 );

	RangeAttackSound();
}

void CNPC_AlienGrunt::MeleeAttack( bool bLow )
{
	Vector vecAttachment;
	const char *pszAttachment = bLow ? RIGHT_CLAW_ATTACHMENT_NAME : LEFT_CLAW_ATTACHMENT_NAME;
	if ( GetAttachment( pszAttachment, vecAttachment ) )
	{
		Vector vecForward, vecRight;
		AngleVectors( GetLocalAngles(), &vecForward, &vecRight, NULL );

		// A player who is hit is thrown 600 units/s forward and 100 to the side
		vecRight *= bLow ? 100 : -100;
		vecForward *= 600.0f;

		static Vector vMins( GetHullMins().x, GetHullMins().y, GetHullMins().x );
		static Vector vMaxs( GetHullMaxs().x, GetHullMaxs().y, GetHullMaxs().x );

		CBaseEntity *pHurt = CheckTraceHullAttack( sk_alien_grunt_melee_range.GetFloat(), vMins, vMaxs, sk_alien_grunt_melee_dmg.GetFloat(), DMG_CLUB );
		if ( pHurt && pHurt->m_takedamage == DAMAGE_YES )
		{
			if ( UTIL_ShouldShowBlood( pHurt->BloodColor() ) )
			{
				SpawnBlood( vecAttachment, g_vecAttackDir, pHurt->BloodColor(), sk_alien_grunt_melee_dmg.GetFloat() );
			}

			CBasePlayer *pPlayer = ToBasePlayer( pHurt );
			if ( pPlayer )
			{
				pPlayer->ViewPunch( UTIL_QAngleFromConVar( bLow ? sk_alien_grunt_melee_viewpunch_lowattack : sk_alien_grunt_melee_viewpunch ) );
				pPlayer->VelocityPunch( vecForward + vecRight );
				UTIL_ScreenShake( pPlayer->GetAbsOrigin(), 100.0f, 1.5f, 1.0f, 2.0f, SHAKE_START );
			}
			else if ( pHurt->GetMoveType() == MOVETYPE_VPHYSICS && pHurt->VPhysicsGetObject() )
			{
				// Any breakable prop the claw touches is destroyed, whatever its health
				if ( !BreakOrDropPlayerHeldItem( this, pHurt, NULL, pHurt->GetHealth() ) )
				{
					CBreakableProp *pProp = dynamic_cast<CBreakableProp *>( pHurt );
					if ( pProp )
					{
						pProp->Break( this, CTakeDamageInfo( this, this, pProp->GetHealth(), DMG_CLUB ) );
					}
				}
			}

			if ( pHurt->IsPlayer() )
			{
				ShoveHitEntitySound();
			}

			// Never true: the world's m_takedamage is not DAMAGE_YES
			if ( pHurt->IsWorld() )
			{
				ShoveHitWorldSound();
			}
		}
	}
}

const char* CNPC_AlienGrunt::GetSquadSlotDebugName( int a0 )
{
	switch ( a0 )
	{
	case SQUAD_SLOT_CHARGE:
		return "SQUAD_SLOT_CHARGE";
	}

	return BaseClass::GetSquadSlotDebugName( a0 );
}

bool CNPC_AlienGrunt::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliengrunt, CNPC_AlienGrunt )

	DECLARE_ANIMEVENT( AE_AGRUNT_RANGE_ATTACK1 )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_HIGH )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_LOW )

	DECLARE_SQUADSLOT( SQUAD_SLOT_CHARGE )

	DEFINE_SCHEDULE
	(
		SCHED_AGRUNT_ADVANCE,

		"	Tasks"
		"		TASK_SET_ACTIVITY					ACTIVITY:ACT_IDLE_ANGRY"
		"		TASK_FACE_ENEMY						0"
		"		TASK_GET_PATH_TO_ENEMY			    0"
		"		TASK_RUN_PATH						0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_WAIT						    3"
		"		TASK_SET_SCHEDULE				    SCHEDULE:SCHED_AGRUNT_PATROL"
		"	Interrupts"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_ENEMY_DEAD       COND_ENEMY_UNREACHABLE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_AGRUNT_PATROL,

		"	Tasks"
		// (TASK_WANDER data is min * 10000 + max: walk 90 to 540 units)
		"		TASK_WANDER						900540"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_REASONABLE			0"
		"		TASK_WAIT						3"
		"		TASK_WAIT_RANDOM				3"
		"		TASK_SET_SCHEDULE				SCHEDULE:SCHED_AGRUNT_PATROL"
		"	Interrupts"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_HEAR_DANGER       COND_HEAR_PLAYER"
		"		COND_HEAR_MOVE_AWAY"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
	)


	DEFINE_SCHEDULE
	(
		SCHED_AGRUNT_ESTABLISH_LINE_OF_FIRE,

		"	Tasks "
		"		TASK_SET_TOLERANCE_DISTANCE		48"
		"		TASK_GET_PATH_TO_ENEMY_LKP_LOS	0"
		"		TASK_RUN_PATH					0"
		"		TASK_SET_SCHEDULE				SCHEDULE:SCHED_AGRUNT_ADVANCE	"
		"	Interrupts "
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
	)

AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_AlienGrunt )	// base CAI_BaseActor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_grunt, CNPC_AlienGrunt );	// sizeof 4644



float CNPC_AlienGrunt::InnateMelee1MaxRange() const
{
	return sk_alien_grunt_melee_range.GetFloat();
}

float CNPC_AlienGrunt::InnateMelee2MaxRange() const
{
	return sk_alien_grunt_melee_jump_range.GetFloat();
}

// Empty and never called. Only the elite grunt throws snarks.
void CNPC_AlienGrunt::ThrowSnark()
{
}

// Nothing calls this.
void CNPC_AlienGrunt::AnnounceAttack()
{
	EmitSound( "npc_sounds_alien_grunt.AnnounceAttack" );
}

void CNPC_AlienGrunt::ShoveHitWorldSound()
{
	EmitSound( "npc_sounds_alien_grunt.ShoveHit" );
}

void CNPC_AlienGrunt::ShoveHitEntitySound()
{
	EmitSound( "Player.FallGib" );
}

void CNPC_AlienGrunt::RangeAttackSound()
{
	EmitSound( "weapon_hivehand.Single_NPC" );
}

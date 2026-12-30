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


// npc_alien_grunt_elite: npc_alien_grunt with 1.25 times its health (150), homing hornets, a wider firing angle
// and snark nests that it throws. Uses the sk_alien_grunt_* cvars defined in npc_alien_grunt.cpp.
// It can shoot while moving (bits_CAP_MOVE_SHOOT). Charging and squad roles are the same.

extern ConVar sk_alien_grunt_turn_speed;
extern ConVar sk_alien_grunt_hornet_min_range;
extern ConVar sk_alien_grunt_hornet_max_range;
extern ConVar sk_alien_grunt_melee_range;
extern ConVar sk_alien_grunt_melee_jump_range;
extern ConVar sk_alien_grunt_burst_interval_min;
extern ConVar sk_alien_grunt_burst_interval_max;
extern ConVar sk_alien_grunt_burst_shot_count_min;
extern ConVar sk_alien_grunt_burst_shot_count_max;
extern ConVar sk_alien_grunt_shot_rest_interval_min;
extern ConVar sk_alien_grunt_shot_rest_interval_max;
extern ConVar sk_alien_grunt_health;
extern ConVar sk_alien_grunt_melee_dmg;
extern ConVar sk_alien_grunt_melee_viewpunch;
extern ConVar sk_alien_grunt_melee_viewpunch_lowattack;

bool BreakOrDropPlayerHeldItem( CBaseEntity *pAttacker, CBaseEntity *pHitEntity, CTakeDamageInfo *pInfo, float flDamage );


enum
{
	SCHED_AGRUNT_ADVANCE = LAST_SHARED_SCHEDULE,	// 88
	SCHED_AGRUNT_PATROL,	// 89
	SCHED_AGRUNT_ESTABLISH_LINE_OF_FIRE,	// 90
};

class CNPC_AlienGruntElite : public CAI_BaseActor
{
public:
	static const float RANGE_ATTACK_DOT;
	static const float MELEE1_ATTACK_DOT;
	static const float MELEE2_ATTACK_DOT;

	static const char *LEFT_CLAW_ATTACHMENT_NAME;
	static const char *RIGHT_CLAW_ATTACHMENT_NAME;
	static const char *MUZZLE_ATTACHMENT_NAME;
	static const char *AGRUNT_ARMORED_MDL;

	DECLARE_CLASS( CNPC_AlienGruntElite, CAI_BaseActor );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual float GetIdealAccel() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual int SelectSchedule();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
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

	int SelectCombatSchedule();
	float InnateMelee1MaxRange() const;
	float InnateMelee2MaxRange() const;
	void AnnounceAttack();
	void ShoveHitWorldSound();
	void ShoveHitEntitySound();
	void RangeAttackSound();
	void LightAttack( Vector vecSrc, QAngle angAngles );
	void HeavyAttack( Vector vecSrc );
	void MeleeAttack( bool bLow );
	void ThrowSnark();
	void RangeAttack();
	virtual const char* GetSquadSlotDebugName( int a0 );
	virtual bool CreateBehaviors();

	static int AE_AGRUNT_RANGE_ATTACK1;
	static int AE_AGRUNT_MELEE_ATTACK_HIGH;
	static int AE_AGRUNT_MELEE_ATTACK_LOW;

	DEFINE_CUSTOM_AI;

private:
	CAI_ActBusyBehavior		m_ActBusyBehavior;	// 0x1064
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x10dc
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x1110
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;	// 0x11dc
	// m_Timer1200: next shot at a hidden enemy. m_Timer120c: never started. m_Timer1218: next hornet or snark nest.
	CountdownTimer	m_Timer1200;	// 0x1200
	CountdownTimer	m_Timer120c;	// 0x120c
	CountdownTimer	m_Timer1218;	// 0x1218
	// sizeof 4644 (0x1224)
};

// Cosines: 49 degrees to either side for hornets, 60 for both claw attacks.
const float CNPC_AlienGruntElite::RANGE_ATTACK_DOT = 0.65f;
const float CNPC_AlienGruntElite::MELEE1_ATTACK_DOT = 0.5f;
const float CNPC_AlienGruntElite::MELEE2_ATTACK_DOT = 0.5f;

const char *CNPC_AlienGruntElite::LEFT_CLAW_ATTACHMENT_NAME = "leftclaw";
const char *CNPC_AlienGruntElite::RIGHT_CLAW_ATTACHMENT_NAME = "rightclaw";
const char *CNPC_AlienGruntElite::MUZZLE_ATTACHMENT_NAME = "muzzle";
const char *CNPC_AlienGruntElite::AGRUNT_ARMORED_MDL = "models/xenians/agrunt.mdl";

void CNPC_AlienGruntElite::Spawn()
{
	Precache();

	SetModel( "models/xenians/agrunt_02.mdl" );

	m_iHealth = sk_alien_grunt_health.GetFloat() * 1.25;

	SetDefaultEyeOffset();
	SetBloodColor( BLOOD_COLOR_YELLOW );
	m_flFieldOfView = -0.7f;

	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_SQUAD | bits_CAP_NO_HIT_SQUADMATES );
	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK2 );
	CapabilitiesAdd( bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_USE_SHOT_REGULATOR );
	CapabilitiesAdd( bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE | bits_CAP_AIM_GUN );
	CapabilitiesAdd( bits_CAP_MOVE_SHOOT );

	SetHullType( HULL_AGRUNT );
	SetHullSizeNormal();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_STEP );
	SetNavType( NAV_GROUND );

	m_flGroundSpeed = 500.0f;

	OnUpdateShotRegulator();

	// NPCInit sets the look distance to 2048 (6000 with the long range spawnflag), less than the hornets' 4096 range
	NPCInit();
}

void CNPC_AlienGruntElite::Precache()
{
	PrecacheModel( AGRUNT_ARMORED_MDL );
	PrecacheModel( "models/xenians/agrunt_02.mdl" );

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
	UTIL_PrecacheOther( "item_snark_grenade" );

	BaseClass::Precache();
}

Class_T CNPC_AlienGruntElite::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

float CNPC_AlienGruntElite::GetIdealAccel() const
{
	return GetIdealSpeed() * 2.0f;
}

void CNPC_AlienGruntElite::HandleAnimEvent( animevent_t* pEvent )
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
Vector CNPC_AlienGruntElite::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return VECTOR_CONE_5DEGREES;
}

// Same rules as CNPC_AlienGrunt::SelectCombatSchedule: without a squad it always runs at a visible enemy.
int CNPC_AlienGruntElite::SelectCombatSchedule()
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
		if ( m_Timer1200.IsElapsed() )
		{
			m_Timer1200.Start( 5.0f );
			return SCHED_RANGE_ATTACK1;
		}
	}

	return SCHED_AGRUNT_ESTABLISH_LINE_OF_FIRE;
}

int CNPC_AlienGruntElite::SelectSchedule()
{
	if ( !BehaviorSelectSchedule() )
	{
		if ( m_NPCState == NPC_STATE_COMBAT )
			return SelectCombatSchedule();
	}

	return BaseClass::SelectSchedule();
}

void CNPC_AlienGruntElite::StartTask( Task_t const* a0 )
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

void CNPC_AlienGruntElite::RunTask( Task_t const* a0 )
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
bool CNPC_AlienGruntElite::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

void CNPC_AlienGruntElite::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

void CNPC_AlienGruntElite::AlertSound()
{
	EmitSound( "npc_sounds_alien_grunt.Alert" );
}

void CNPC_AlienGruntElite::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

void CNPC_AlienGruntElite::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

float CNPC_AlienGruntElite::MaxYawSpeed()
{
	return sk_alien_grunt_turn_speed.GetFloat();
}

void CNPC_AlienGruntElite::OnUpdateShotRegulator()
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
int CNPC_AlienGruntElite::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( flDot < RANGE_ATTACK_DOT )
		return COND_NOT_FACING_ATTACK;

	if ( flDist > sk_alien_grunt_hornet_max_range.GetFloat() )
		return COND_ENEMY_TOO_FAR;

	if ( flDist < sk_alien_grunt_hornet_min_range.GetFloat() )
		return COND_NONE;

	if ( GetShotRegulator()->IsInRestInterval() )
		return COND_NONE;

	return COND_CAN_RANGE_ATTACK1;
}

int CNPC_AlienGruntElite::MeleeAttack1Conditions( float flDot, float flDist )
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

void CNPC_AlienGruntElite::LightAttack( Vector vecSrc, QAngle angAngles )
{
	AngularImpulse angImpulse = RandomAngularImpulse( -720, 720 );
	// Starts with only the grunt's own velocity. Seeking stays on, so the hornet homes in on its target.
	CBlackMesaBaseDetonator::Create( DETENATOR_HORNET, vecSrc, angAngles, GetAbsVelocity(), angImpulse, this );
}

// Four hornets at once. Nothing calls this.
void CNPC_AlienGruntElite::HeavyAttack( Vector vecSrc )
{
	for ( int i = 0; i < 4; i++ )
	{
		AngularImpulse angImpulse = RandomAngularImpulse( -720, 720 );
		Vector vecOffset( RandomFloat( -27, 27 ), RandomFloat( -27, 27 ), RandomFloat( -27, 27 ) );

		CBlackMesaBaseDetonator *pHornet = CBlackMesaBaseDetonator::Create( DETENATOR_HORNET, vecOffset + Vector( 0, 0, 70 ) + GetEnemy()->GetAbsOrigin(), 400.0f, this, NULL );
		pHornet->SetAbsOrigin( vecSrc );

		pHornet->AcceptInput( "DisableSeeking", this, this, variant_t(), 0 );
	}
}

int CNPC_AlienGruntElite::MeleeAttack2Conditions( float flDot, float flDist )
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

float CNPC_AlienGruntElite::InnateRange1MinRange()
{
	return sk_alien_grunt_hornet_min_range.GetFloat();
}

float CNPC_AlienGruntElite::InnateRange1MaxRange()
{
	return sk_alien_grunt_hornet_max_range.GetFloat();
}

void CNPC_AlienGruntElite::MeleeAttack( bool bLow )
{
	Vector vecAttachment;
	const char *pszAttachment = bLow ? RIGHT_CLAW_ATTACHMENT_NAME : LEFT_CLAW_ATTACHMENT_NAME;
	if ( GetAttachment( pszAttachment, vecAttachment ) )
	{
		Vector vecForward, vecRight;
		AngleVectors( GetLocalAngles(), &vecForward, &vecRight, NULL );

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
				// 650 up: the normal grunt doesn't throw the player up
				pPlayer->VelocityPunch( vecForward + vecRight + Vector( 0, 0, 650 ) );
				UTIL_ScreenShake( pPlayer->GetAbsOrigin(), 100.0f, 1.5f, 1.0f, 2.0f, SHAKE_START );
			}
			else if ( pHurt->GetMoveType() == MOVETYPE_VPHYSICS && pHurt->VPhysicsGetObject() )
			{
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

			if ( pHurt->IsWorld() )
			{
				ShoveHitWorldSound();
			}
		}
	}
}

void CNPC_AlienGruntElite::ThrowSnark()
{
	Vector vecToss( 0, 0, 0 );
	if ( !GetEnemy() )
		return;

	vecToss = GetEnemy()->GetAbsOrigin() + Vector( 0, 0, 75 ) - GetAbsOrigin();
	vecToss = vecToss.Normalized() * 2000.0f;

	// A snark nest (npc_grunt_snark_grenade.cpp), thrown at 2000 units/s
	CBaseAnimating *pSnark = CreateWeaponTracedBoneMergeEntity( "item_snark_grenade", this );
	if ( pSnark )
	{
		pSnark->ApplyAbsVelocityImpulse( vecToss );
		pSnark->SetOwnerEntity( this );
		PhysDisableEntityCollisions( this, pSnark );
	}
}

void CNPC_AlienGruntElite::RangeAttack()
{
	if ( !GetEnemy() )
		return;

	Vector vecSrc;
	QAngle angAngles;
	if ( GetAttachment( MUZZLE_ATTACHMENT_NAME, vecSrc, angAngles ) )
	{
		if ( !m_Timer1218.IsElapsed() )
			return;

		// 20%: snark nest, then 1 s pause. 80%: one hornet, next after 0.25 s. The burst_interval cvars don't apply here.
		if ( RandomFloat( 0, 1 ) > 0.8f )
		{
			ThrowSnark();
			m_Timer1218.Start( 1.0f );
		}
		else
		{
			m_Timer1218.Start( 0.25f );
			LightAttack( vecSrc, angAngles );
		}

		RangeAttackSound();
	}
}

const char* CNPC_AlienGruntElite::GetSquadSlotDebugName( int a0 )
{
	switch ( a0 )
	{
	case SQUAD_SLOT_CHARGE:
		return "SQUAD_SLOT_CHARGE";
	}

	return BaseClass::GetSquadSlotDebugName( a0 );
}

bool CNPC_AlienGruntElite::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliengruntelite, CNPC_AlienGruntElite )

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

BEGIN_DATADESC( CNPC_AlienGruntElite )	// base CAI_BaseActor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_grunt_elite, CNPC_AlienGruntElite );	// sizeof 4644

int CNPC_AlienGruntElite::AE_AGRUNT_RANGE_ATTACK1;
int CNPC_AlienGruntElite::AE_AGRUNT_MELEE_ATTACK_HIGH;
int CNPC_AlienGruntElite::AE_AGRUNT_MELEE_ATTACK_LOW;


float CNPC_AlienGruntElite::InnateMelee1MaxRange() const
{
	return sk_alien_grunt_melee_range.GetFloat();
}

float CNPC_AlienGruntElite::InnateMelee2MaxRange() const
{
	return sk_alien_grunt_melee_jump_range.GetFloat();
}

// Nothing calls this.
void CNPC_AlienGruntElite::AnnounceAttack()
{
	EmitSound( "npc_sounds_alien_grunt.AnnounceAttack" );
}

void CNPC_AlienGruntElite::ShoveHitWorldSound()
{
	EmitSound( "npc_sounds_alien_grunt.ShoveHit" );
}

void CNPC_AlienGruntElite::ShoveHitEntitySound()
{
	EmitSound( "Player.FallGib" );
}

void CNPC_AlienGruntElite::RangeAttackSound()
{
	EmitSound( "weapon_hivehand.Single_NPC" );
}

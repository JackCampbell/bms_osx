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
#include "ai_default.h"
#include "ai_moveprobe.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


// npc_alien_grunt_melee: unarmoured grunt without a gun. Claws within 192 units and runs down enemies that are
// 256-4096 units away in a straight line, like an antlion guard.
// skill.cfg sets no sk_mgrunt_* cvar (its sk_alien_grunt_melee_* lines are commented out and no such cvars exist),
// so the defaults here are the real values.
// It has no bits_CAP_SQUAD, so it never joins a squad and its squad slot checks always succeed.

ConVar sk_mgrunt_health( "sk_mgrunt_health", "120", 0 );
ConVar sk_mgrunt_melee_range( "sk_mgrunt_melee_range", "128", 0 );
ConVar sk_mgrunt_melee_jump_range( "sk_mgrunt_melee_jump_range", "192", 0 );
ConVar sk_mgrunt_melee_dmg( "sk_mgrunt_melee_dmg", "30", 0 );
// Nothing reads front_dmg_scale or the two rage cvars.
ConVar sk_mgrunt_front_dmg_scale( "sk_mgrunt_front_dmg_scale", "0.8", 0 );
ConVar sk_mgrunt_turn_speed( "sk_mgrunt_turn_speed", "30", 0 );	// Degrees per 0.1 s
ConVar sk_mgrunt_rage_threshold( "sk_mgrunt_rage_threshold", "0", 0 );
ConVar sk_mgrunt_rage_reset_delay( "sk_mgrunt_rage_reset_delay", "0", 0 );
ConVar g_debug_mgrunt_charge( "g_debug_mgrunt_charge", "0", 0 );	// 1 = draw the charge traces
ConVar sk_mgrunt_charge_dmg( "sk_mgrunt_charge_dmg", "50", 0 );	// To players. Others take 250 (ChargeDamage)
ConVar sk_mgrunt_charge_cooldown( "sk_mgrunt_charge_cooldown", "5", 0 );	// Seconds
ConVar sk_mgrunt_charge_chance( "sk_mgrunt_charge_chance", "90", FCVAR_CHEAT, "Percentage 0-100" );
ConVar sk_mgrunt_charge_push_vel( "sk_mgrunt_charge_push_vel", "100", 0 );
ConVar sk_mgrunt_charge_push_vel_vert( "sk_mgrunt_charge_push_vel_vert", "50", 0 );

// Deals the damage of AE_MGRUNT_CHARGE_HIT while it traces: 25 to players, 250 to NPCs it hates and to objects.
class CTraceFilterCharge : public CTraceFilterEntitiesOnly
{
public:
	// It does have a base, but we'll never network anything below here..
	DECLARE_CLASS_NOBASE( CTraceFilterCharge );
	
	CTraceFilterCharge( const IHandleEntity *passentity, int collisionGroup, CAI_BaseNPC *pAttacker )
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

			Vector	attackDir = pEntity->WorldSpaceCenter() - m_pAttacker->WorldSpaceCenter();
			VectorNormalize( attackDir );

			float	flDamage = ( pEntity->IsPlayer() ) ? 25 : 250;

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
	CAI_BaseNPC			*m_pAttacker;
};

void ApplyChargeDamageMGrunt( CBaseEntity *pAttacker, CBaseEntity *pTarget, float flDamage );
bool BreakOrDropPlayerHeldItem( CBaseEntity *pAttacker, CBaseEntity *pHitEntity, CTakeDamageInfo *pInfo, float flDamage );
extern ConVar sk_alien_grunt_melee_viewpunch;
extern ConVar sk_alien_grunt_melee_viewpunch_lowattack;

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

			// If we hit a baby headcrab, don't stop, but kill it
			if ( pEntity->Classify() == CLASS_BABYCRAB )
			{
				CBaseEntity *pGrunt = (CBaseEntity*)EntityFromEntityHandle( m_pPassEnt );
				ApplyChargeDamageMGrunt( pGrunt, pEntity, pEntity->GetHealth() );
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

static int ACT_MGRUNT_CHARGE_START;
static int ACT_MGRUNT_CHARGE_CANCEL;
static int ACT_MGRUNT_CHARGE_RUN;
static int ACT_MGRUNT_CHARGE_CRASH;
static int ACT_MGRUNT_CHARGE_STOP;
static int ACT_MGRUNT_CHARGE_HIT;
static int ACT_MGRUNT_CHARGE_ANTICIPATION;
static int ACT_MGRUNT_SEARCH;
static int ACT_MGRUNT_ROAR;

enum
{
	TASK_MGRUNT_CHARGE = LAST_SHARED_TASK,	// 150
	TASK_MGRUNT_GET_PATH_TO_CHARGE_POSITION,	// 151
};

enum
{
	// HAS_CHARGE_TARGET is never set. CAN_CHARGE: see ShouldCharge.
	COND_MGRUNT_HAS_CHARGE_TARGET = LAST_SHARED_CONDITION,	// 72
	COND_MGRUNT_CAN_CHARGE,	// 73
};

class CNPC_AlienGrunt_Melee : public CAI_BaseActor
{
public:
	static const float RANGE_ATTACK_DOT;
	static const float MELEE1_ATTACK_DOT;
	static const float MELEE2_ATTACK_DOT;

	static const char *AGRUNT_UNARMORED_MDL;
#ifdef BMS_SCOUT_GAME_SERVER
	static const char *MUZZLE_ATTACHMENT_NAME;
#endif
	static const char *LEFT_CLAW_ATTACHMENT_NAME;
	static const char *RIGHT_CLAW_ATTACHMENT_NAME;

	DECLARE_CLASS( CNPC_AlienGrunt_Melee, CAI_BaseActor );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual float GetIdealAccel() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual void GatherConditions();
	virtual int SelectSchedule();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
	virtual bool OverrideMove( float a0 );
	virtual void OnUpdateShotRegulator();
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual float InnateRange1MinRange();
	virtual float InnateRange1MaxRange();
	virtual const char* GetSquadSlotDebugName( int a0 );
	virtual bool CreateBehaviors();

	enum
	{
		SQUAD_SLOT_CHARGE = LAST_SHARED_SQUADSLOT,
		// The four NAUGHTY slots are never used
		SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_1,
		SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_2,
		SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_3,
		SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_4,
	};

	enum
	{
		SCHED_MGRUNT_ADVANCE = LAST_SHARED_SCHEDULE,
		SCHED_MGRUNT_PATROL,
		SCHED_MGRUNT_ESTABLISH_LINE_OF_FIRE,
		// Only CHARGE, PATROL and ESTABLISH_LINE_OF_FIRE are ever picked. CHARGE_TARGET and FIND_CHARGE_POSITION need
		// m_hChargeTarget, which nothing sets.
		SCHED_MGRUNT_CHARGE_TARGET,
		SCHED_MGRUNT_FIND_CHARGE_POSITION,
		SCHED_MGRUNT_CHARGE,
		SCHED_MGRUNT_CHARGE_CRASH,
		SCHED_MGRUNT_CHARGE_CANCEL,
		SCHED_MGRUNT_TAKE_COVER_FROM_ENEMY,
		SCHED_MGRUNT_ROAR,
	};

	int SelectCombatSchedule();
	void RangeAttack();
	void MeleeAttack( bool bLow );
	float InnateMelee1MaxRange() const;
	float InnateMelee2MaxRange() const;
	void ThrowSnark();
	void AnnounceAttack();
	void ShoveHitWorldSound();
	void ShoveHitEntitySound();
	void RangeAttackSound();

	void	ImpactShock( const Vector &origin, float radius, float magnitude, CBaseEntity *pIgnored = NULL );
	bool	EnemyIsRightInFrontOfMe( CBaseEntity **pEntity );
	void	ChargeLookAhead( void );
	void	ChargeDamage( CBaseEntity *pTarget );
	bool	HandleChargeImpact( Vector vecImpact, CBaseEntity *pEntity );
	float	ChargeSteer( void );
	bool	ShouldCharge( const Vector &startPos, const Vector &endPos, bool bUseCooldown, bool bCheckForCancel );

	static int AE_AGRUNT_RANGE_ATTACK1;
	static int AE_AGRUNT_MELEE_ATTACK_HIGH;
	static int AE_AGRUNT_MELEE_ATTACK_LOW;
	// EARLYOUT does nothing. CHARGE_HIT: damage and a shock wave in front of the grunt.
	static int AE_MGRUNT_CHARGE_EARLYOUT;
	static int AE_MGRUNT_CHARGE_HIT;

	DEFINE_CUSTOM_AI;

private:
	int		m_iChargeMisses;	// 0x1064				// Counted, but nothing reads it
	float	m_flChargeCooldownTime;	// 0x1068
	int		m_nUnknown106c;	// 0x106c
	bool	m_bDecidedNotToStop;	// 0x1070
	EHANDLE	m_hOldTarget;	// 0x1074
	// Only ever NULL, so the code for charging a chosen target never runs
	EHANDLE	m_hChargeTarget;	// 0x1078
	EHANDLE	m_hChargeTargetPosition;	// 0x107c
	CAI_ActBusyBehavior		m_ActBusyBehavior;	// 0x1080
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x10f8
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x112c
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;	// 0x11f8
	// No timer has an effect: both branches after m_Timer121c do the same, the other two are never started
	CountdownTimer	m_Timer121c;	// 0x121c
	CountdownTimer	m_Timer1228;	// 0x1228
	CountdownTimer	m_Timer1234;	// 0x1234
	// sizeof 4672 (0x1240)
};

// 0.5 = 60 degrees to either side for both claw attacks. RANGE_ATTACK_DOT is unused.
const float CNPC_AlienGrunt_Melee::RANGE_ATTACK_DOT = 0.65f;
const float CNPC_AlienGrunt_Melee::MELEE1_ATTACK_DOT = 0.5f;
const float CNPC_AlienGrunt_Melee::MELEE2_ATTACK_DOT = 0.5f;

const char *CNPC_AlienGrunt_Melee::AGRUNT_UNARMORED_MDL = "models/xenians/agrunt_unarmored.mdl";
#ifdef BMS_SCOUT_GAME_SERVER
const char *CNPC_AlienGrunt_Melee::MUZZLE_ATTACHMENT_NAME = "muzzle";
const char *CNPC_AlienGrunt_Melee::RIGHT_CLAW_ATTACHMENT_NAME = "rightclaw";
const char *CNPC_AlienGrunt_Melee::LEFT_CLAW_ATTACHMENT_NAME = "leftclaw";
#else
const char *CNPC_AlienGrunt_Melee::LEFT_CLAW_ATTACHMENT_NAME = "leftclaw";
const char *CNPC_AlienGrunt_Melee::RIGHT_CLAW_ATTACHMENT_NAME = "rightclaw";
#endif

void CNPC_AlienGrunt_Melee::Spawn()
{
	Precache();

	SetModel( STRING( GetModelName() ) );

	m_iHealth = sk_mgrunt_health.GetFloat();

	SetDefaultEyeOffset();
	SetBloodColor( BLOOD_COLOR_YELLOW );
	m_flFieldOfView = -0.7f;

	CapabilitiesAdd( bits_CAP_MOVE_GROUND );
	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK2 );
	CapabilitiesAdd( bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE );

	SetHullType( HULL_LARGE );
	SetHullSizeNormal();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_STEP );
	SetNavType( NAV_GROUND );

	OnUpdateShotRegulator();

	NPCInit();
}

void CNPC_AlienGrunt_Melee::Precache()
{
	if ( !GetModelName() )
	{
		SetModelName( MAKE_STRING( AGRUNT_UNARMORED_MDL ) );
	}
	PrecacheModel( STRING( GetModelName() ) );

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

Class_T CNPC_AlienGrunt_Melee::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

float CNPC_AlienGrunt_Melee::GetIdealAccel() const
{
	return GetIdealSpeed() * 2;
}

void CNPC_AlienGrunt_Melee::HandleAnimEvent( animevent_t* pEvent )
{
	int nEvent = pEvent->Event();
	if ( m_NPCState == NPC_STATE_DEAD )
	{
		BaseClass::HandleAnimEvent( pEvent );
		return;
	}

	if ( nEvent == AE_MGRUNT_CHARGE_EARLYOUT )
	{
	}
	else if ( nEvent == AE_MGRUNT_CHARGE_HIT )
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

		if ( g_debug_mgrunt_charge.GetInt() == 1 )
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
		ImpactShock( tr.endpos, 200, 500 );
	}
	else if ( nEvent == AE_AGRUNT_RANGE_ATTACK1 )
	{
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

Vector CNPC_AlienGrunt_Melee::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return VECTOR_CONE_5DEGREES;
}

void CNPC_AlienGrunt_Melee::GatherConditions()
{
	// See if we can charge the target
	if ( GetEnemy() && ShouldCharge( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), true, false ) )
	{
		SetCondition( COND_MGRUNT_CAN_CHARGE );
	}
	else
	{
		ClearCondition( COND_MGRUNT_CAN_CHARGE );
	}

	BaseClass::GatherConditions();
}

int CNPC_AlienGrunt_Melee::SelectCombatSchedule()
{
	int nSched = BaseClass::SelectSchedule();

	if ( !GetEnemy() )
		return SCHED_MGRUNT_PATROL;

	// Rolled again at every schedule choice. The Msg() lines in this file always print to the console.
	if ( HasCondition( COND_MGRUNT_CAN_CHARGE ) && random->RandomInt( 0, 100 ) < sk_mgrunt_charge_chance.GetFloat() )
	{
		Msg( "MGrunt->(%s): %s - HP - %d \n", "MGRUNT SelectCombatSchedule", "SCHED_MGRUNT_CHARGE", m_iHealth.Get() );
		return SCHED_MGRUNT_CHARGE;
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) || HasCondition( COND_CAN_MELEE_ATTACK2 ) )
		return nSched;

	if ( OccupyStrategySlot( SQUAD_SLOT_CHARGE ) )
	{
		if ( HasStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
			VacateStrategySlot();

		if ( HasCondition( COND_HAVE_ENEMY_LOS ) && HasCondition( COND_SEE_ENEMY ) )
			return SCHED_CHASE_ENEMY;
	}

	if ( !OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
		return nSched;

	if ( HasCondition( COND_ENEMY_OCCLUDED ) )
	{
		if ( m_Timer121c.IsElapsed() )
		{
			m_Timer121c.Start( 5.0f );
			return SCHED_MGRUNT_ESTABLISH_LINE_OF_FIRE;
		}
	}

	return SCHED_MGRUNT_ESTABLISH_LINE_OF_FIRE;
}

int CNPC_AlienGrunt_Melee::SelectSchedule()
{
	// Charge after a target if it's set
	if ( m_hChargeTarget && m_hChargeTargetPosition )
	{
		ClearCondition( COND_MGRUNT_HAS_CHARGE_TARGET );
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
			if ( ShouldCharge( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), false, false ) == false )
			{
				Msg( "MGrunt->(%s): %s - HP - %d \n", "CNPC_AlienGrunt_Melee->SelectScheduleDefault", "SCHED_MGRUNT_FIND_CHARGE_POSITION \n", m_iHealth.Get() );
				return SCHED_MGRUNT_FIND_CHARGE_POSITION;
			}

			Msg( "MGrunt->(%s): %s - HP - %d \n", "CNPC_AlienGrunt_Melee->SelectScheduleDefault", "SCHED_MGRUNT_CHARGE_TARGET \n", m_iHealth.Get() );
			return SCHED_MGRUNT_CHARGE_TARGET;
		}
	}

	if ( IsCurSchedule( SCHED_MGRUNT_CHARGE ) || IsCurSchedule( SCHED_MGRUNT_CHARGE_CANCEL ) || IsCurSchedule( SCHED_MGRUNT_CHARGE_CRASH ) )
	{
		m_flChargeCooldownTime = gpGlobals->curtime + sk_mgrunt_charge_cooldown.GetFloat();
	}

	if ( !BehaviorSelectSchedule() )
	{
		switch ( m_NPCState )
		{
		case NPC_STATE_COMBAT:
			return SelectCombatSchedule();
		}
	}

	return BaseClass::SelectSchedule();
}

void CNPC_AlienGrunt_Melee::StartTask( Task_t const* pTask )
{
	if ( IsCurSchedule( SCHED_MOVE_AWAY_FROM_ENEMY ) )
	{
		if ( pTask->iTask == TASK_MOVE_AWAY_PATH )
		{
			Task_t task = { TASK_MOVE_AWAY_PATH, 128.0f };
			BaseClass::StartTask( &task );
			return;
		}
	}

	switch ( pTask->iTask )
	{
	case TASK_MGRUNT_CHARGE:
		{
			Msg( "MGrunt->(%s): %s - HP - %d \n", "StartTask", "TASK_MGRUNT_CHARGE", m_iHealth.Get() );

			// HACK: Because the guard stops running his normal blended movement 
			//		 here, he also needs to remove his blended movement layers!
			GetMotor()->MoveStop();

			SetActivity( (Activity) ACT_MGRUNT_CHARGE_START );
			m_bDecidedNotToStop = false;
		}
		break;

	case TASK_MGRUNT_GET_PATH_TO_CHARGE_POSITION:
		{
			Msg( "MGrunt->(%s): %s - HP - %d \n", "StartTask", "TASK_MGRUNT_GET_PATH_TO_CHARGE_POSITION", m_iHealth.Get() );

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

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

void CNPC_AlienGrunt_Melee::RunTask( Task_t const* pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_MELEE_ATTACK2:

		AutoMovement( );

		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;

	case TASK_MGRUNT_CHARGE:
		{
			Activity eActivity = GetActivity();

			// See if we're trying to stop after hitting/missing our target
			if ( eActivity == ACT_MGRUNT_CHARGE_STOP || eActivity == ACT_MGRUNT_CHARGE_CRASH ) 
			{
				if ( IsActivityFinished() )
				{
					TaskComplete();
					return;
				}

				// Still in the process of slowing down. Run movement until it's done.
				AutoMovement();
				return;
			}

			// Check for manual transition
			if ( ( eActivity == ACT_MGRUNT_CHARGE_START ) && ( IsActivityFinished() ) )
			{
				SetActivity( (Activity) ACT_MGRUNT_CHARGE_RUN );
			}

			// See if we're still running
			if ( eActivity == ACT_MGRUNT_CHARGE_RUN || eActivity == ACT_MGRUNT_CHARGE_START ) 
			{
				if ( HasCondition( COND_NEW_ENEMY ) || HasCondition( COND_LOST_ENEMY ) || HasCondition( COND_ENEMY_DEAD ) )
				{
					SetActivity( (Activity) ACT_MGRUNT_CHARGE_STOP );
					return;
				}
				else 
				{
					if ( GetEnemy() != NULL )
					{
						Vector	goalDir = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() );
						VectorNormalize( goalDir );

						// The enemy is more than 78 degrees off to the side: missed, slow down
						if ( DotProduct( BodyDirection2D(), goalDir ) < 0.2f )
						{
							m_bDecidedNotToStop = false;
							m_iChargeMisses++;
							SetActivity( (Activity) ACT_MGRUNT_CHARGE_STOP );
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
					if ( eActivity == ACT_MGRUNT_CHARGE_START )
					{
						TaskFail( "Unable to make initial movement of charge\n" );
						return;
					}

					// Crash unless we're trying to stop already
					if ( eActivity != ACT_MGRUNT_CHARGE_STOP )
					{
						if ( ( moveTrace.fStatus == AIMR_BLOCKED_WORLD && moveTrace.vHitNormal == vec3_origin ) || RandomInt( 0, 100 ) < 10 )
						{
							SetActivity( (Activity) ACT_MGRUNT_CHARGE_STOP );
						}
						else
						{
							SetActivity( (Activity) ACT_MGRUNT_CHARGE_CRASH );
						}
					}
				}
				else if ( moveTrace.pObstruction )
				{
					// If we hit a baby headcrab, don't stop, but kill it
					if ( moveTrace.pObstruction->Classify() == CLASS_BABYCRAB )
					{
						ApplyChargeDamageMGrunt( this, moveTrace.pObstruction, moveTrace.pObstruction->GetHealth() );
					}
				}
			}
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

bool CNPC_AlienGrunt_Melee::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

void CNPC_AlienGrunt_Melee::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

void CNPC_AlienGrunt_Melee::AlertSound()
{
	EmitSound( "npc_sounds_alien_grunt.Alert" );
}

void CNPC_AlienGrunt_Melee::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

void CNPC_AlienGrunt_Melee::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

float CNPC_AlienGrunt_Melee::MaxYawSpeed()
{
	Activity eActivity = GetActivity();

	CBaseEntity *pEnemy = GetEnemy();

	// Turn slowly when you're charging
	if ( eActivity == ACT_MGRUNT_CHARGE_START )
		return 4.0f;

	// Allow a better turning rate when moving quickly but not charging the player
	if ( ( eActivity == ACT_MGRUNT_CHARGE_RUN ) && IsCurSchedule( SCHED_MGRUNT_CHARGE ) == false )
		return 16.0f;

	// 8 = 80 degrees/s beyond 512 units, but only 10 to 20 closer in: stepping aside late makes it miss.
	// Turn more slowly as we close in on our target
	if ( eActivity == ACT_MGRUNT_CHARGE_RUN )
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

	if ( eActivity == ACT_MGRUNT_CHARGE_STOP )
		return 8.0f;

	return sk_mgrunt_turn_speed.GetFloat();
}

bool CNPC_AlienGrunt_Melee::OverrideMove( float a0 )
{
	// If the grunt's charging, we're handling the movement
	if ( IsCurSchedule( SCHED_MGRUNT_CHARGE ) )
		return true;

	return BaseClass::OverrideMove( a0 );
}

void CNPC_AlienGrunt_Melee::OnUpdateShotRegulator()
{
}

int CNPC_AlienGrunt_Melee::RangeAttack1Conditions( float a0, float a1 )
{
	return COND_NONE;
}

int CNPC_AlienGrunt_Melee::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( flDot < MELEE1_ATTACK_DOT )
		return COND_NONE;

	if ( flDist > sk_mgrunt_melee_range.GetFloat() )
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

int CNPC_AlienGrunt_Melee::MeleeAttack2Conditions( float flDot, float flDist )
{
	if ( flDist < sk_mgrunt_melee_range.GetFloat() || flDist > sk_mgrunt_melee_jump_range.GetFloat() || flDot < MELEE2_ATTACK_DOT || !m_Timer1228.IsElapsed() )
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
		float flRange = sk_mgrunt_melee_jump_range.GetFloat();
		UTIL_TraceHull( WorldSpaceCenter(), WorldSpaceCenter() + vecDir * flRange, Vector( -8, -8, -8 ), Vector( 8, 8, 8 ), MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

		if ( tr.m_pEnt != GetEnemy() )
			return COND_NONE;
	}

	return COND_CAN_MELEE_ATTACK2;
}

float CNPC_AlienGrunt_Melee::InnateRange1MinRange()
{
	return FLT_MAX;
}

float CNPC_AlienGrunt_Melee::InnateRange1MaxRange()
{
	return BaseClass::InnateRange1MaxRange();
}

const char* CNPC_AlienGrunt_Melee::GetSquadSlotDebugName( int a0 )
{
	switch ( a0 )
	{
	case SQUAD_SLOT_CHARGE:
		return "SQUAD_SLOT_CHARGE";
	}

	return BaseClass::GetSquadSlotDebugName( a0 );
}

bool CNPC_AlienGrunt_Melee::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliengrunt_melee, CNPC_AlienGrunt_Melee )

	DECLARE_ANIMEVENT( AE_AGRUNT_RANGE_ATTACK1 )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_HIGH )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_LOW )
	DECLARE_ANIMEVENT( AE_MGRUNT_CHARGE_EARLYOUT )
	DECLARE_ANIMEVENT( AE_MGRUNT_CHARGE_HIT )

	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_START )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_CANCEL )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_RUN )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_CRASH )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_STOP )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_HIT )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_ANTICIPATION )
	DECLARE_ACTIVITY( ACT_MGRUNT_SEARCH )
	DECLARE_ACTIVITY( ACT_MGRUNT_ROAR )

	DECLARE_SQUADSLOT( SQUAD_SLOT_CHARGE )
	DECLARE_SQUADSLOT( SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_1 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_2 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_3 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_4 )

	DECLARE_TASK( TASK_MGRUNT_CHARGE )
	DECLARE_TASK( TASK_MGRUNT_GET_PATH_TO_CHARGE_POSITION )

	DECLARE_CONDITION( COND_MGRUNT_HAS_CHARGE_TARGET )
	DECLARE_CONDITION( COND_MGRUNT_CAN_CHARGE )

	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_CHARGE,

		"	Tasks"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_MGRUNT_CHARGE			0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_CHARGE_TARGET,

		"	Tasks"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_MGRUNT_CHARGE					0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_CHARGE_CRASH,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_MGRUNT_CHARGE_CRASH"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_CHARGE_CANCEL,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_MGRUNT_CHARGE_CANCEL"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_FIND_CHARGE_POSITION,

		"	Tasks"
		"		TASK_MGRUNT_GET_PATH_TO_CHARGE_POSITION		0"
		"		TASK_RUN_PATH									0"
		"		TASK_WAIT_FOR_MOVEMENT							0"
		"	Interrupts"
		"		COND_GIVE_WAY"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_ROAR,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_MGRUNT_ROAR"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_TAKE_COVER_FROM_ENEMY,

		"	Tasks"
		"		TASK_FIND_COVER_FROM_ENEMY		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_NEW_ENEMY"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_ADVANCE,

		"	Tasks"
		"		TASK_SET_ACTIVITY					ACTIVITY:ACT_IDLE_ANGRY"
		"		TASK_FACE_ENEMY						0"
		"		TASK_GET_PATH_TO_ENEMY			    0"
		"		TASK_RUN_PATH						0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_WAIT						    3"
		"	Interrupts"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_ENEMY_DEAD       COND_ENEMY_UNREACHABLE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_PATROL,

		"	Tasks"
		"		TASK_WANDER						900540"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_REASONABLE			0"
		"		TASK_WAIT						3"
		"		TASK_WAIT_RANDOM				3"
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
		SCHED_MGRUNT_ESTABLISH_LINE_OF_FIRE,

		"	Tasks "
		"		TASK_SET_TOLERANCE_DISTANCE		48"
		"		TASK_GET_PATH_TO_ENEMY_LKP_LOS	0"
		"		TASK_RUN_PATH					0	"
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

BEGIN_DATADESC( CNPC_AlienGrunt_Melee )	// base CAI_BaseActor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_grunt_melee, CNPC_AlienGrunt_Melee );	// sizeof 4672

int CNPC_AlienGrunt_Melee::AE_AGRUNT_RANGE_ATTACK1;
int CNPC_AlienGrunt_Melee::AE_AGRUNT_MELEE_ATTACK_HIGH;
int CNPC_AlienGrunt_Melee::AE_AGRUNT_MELEE_ATTACK_LOW;
int CNPC_AlienGrunt_Melee::AE_MGRUNT_CHARGE_EARLYOUT;
int CNPC_AlienGrunt_Melee::AE_MGRUNT_CHARGE_HIT;


void ApplyChargeDamageMGrunt( CBaseEntity *pAttacker, CBaseEntity *pTarget, float flDamage )
{
	Vector attackDir = ( pTarget->WorldSpaceCenter() - pAttacker->WorldSpaceCenter() );
	VectorNormalize( attackDir );
	Vector offset = RandomVector( -32, 32 ) + pTarget->WorldSpaceCenter();

	// Generate enough force to make a 75kg guy move away at 700 in/sec
	Vector vecForce = attackDir * ImpulseScale( 75, 700 );

	// Deal the damage
	CTakeDamageInfo	info( pAttacker, pAttacker, vecForce, offset, flDamage, DMG_CLUB );
	pTarget->TakeDamage( info );
}

void CNPC_AlienGrunt_Melee::ImpactShock( const Vector &origin, float radius, float magnitude, CBaseEntity *pIgnored )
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
		// Only pushes physics objects around, no health is lost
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

				pEntity->VPhysicsTakeDamage( info );
			}
		}
	}
}

// RangeAttack, ThrowSnark, AnnounceAttack and RangeAttackSound are leftovers that nothing calls.
void CNPC_AlienGrunt_Melee::RangeAttack()
{
}

void CNPC_AlienGrunt_Melee::MeleeAttack( bool bLow )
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

		CBaseEntity *pHurt = CheckTraceHullAttack( sk_mgrunt_melee_range.GetFloat(), vMins, vMaxs, sk_mgrunt_melee_dmg.GetFloat(), DMG_CLUB );
		if ( pHurt && pHurt->m_takedamage == DAMAGE_YES )
		{
			if ( UTIL_ShouldShowBlood( pHurt->BloodColor() ) )
			{
				SpawnBlood( vecAttachment, g_vecAttackDir, pHurt->BloodColor(), sk_mgrunt_melee_dmg.GetFloat() );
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

float CNPC_AlienGrunt_Melee::InnateMelee1MaxRange() const
{
	return sk_mgrunt_melee_range.GetFloat();
}

float CNPC_AlienGrunt_Melee::InnateMelee2MaxRange() const
{
	return sk_mgrunt_melee_jump_range.GetFloat();
}

void CNPC_AlienGrunt_Melee::ThrowSnark()
{
}

void CNPC_AlienGrunt_Melee::AnnounceAttack()
{
	EmitSound( "npc_sounds_alien_grunt.AnnounceAttack" );
}

void CNPC_AlienGrunt_Melee::ShoveHitWorldSound()
{
	EmitSound( "npc_sounds_alien_grunt.ShoveHit" );
}

void CNPC_AlienGrunt_Melee::ShoveHitEntitySound()
{
	EmitSound( "Player.FallGib" );
}

void CNPC_AlienGrunt_Melee::RangeAttackSound()
{
}

//-----------------------------------------------------------------------------
// Purpose: Return true if our charge target is right in front of the grunt
//-----------------------------------------------------------------------------
bool CNPC_AlienGrunt_Melee::EnemyIsRightInFrontOfMe( CBaseEntity **pEntity )
{
	if ( !GetEnemy() )
		return false;

	// Within 156 units and 37 degrees to either side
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
void CNPC_AlienGrunt_Melee::ChargeLookAhead( void )
{
	trace_t	tr;
	Vector vecForward;
	GetVectors( &vecForward, NULL, NULL );
	Vector vecTestPos = GetAbsOrigin() + ( vecForward * m_flGroundSpeed * 0.75 );
	Vector testHullMins = GetHullMins();
	testHullMins.z += (StepHeight() * 2);
	TraceHull_SkipPhysics( GetAbsOrigin(), vecTestPos, testHullMins, GetHullMaxs(), MASK_SHOT_HULL, this, COLLISION_GROUP_NONE, &tr, VPhysicsGetObject()->GetMass() * 0.5 );

	if ( tr.fraction != 1.0 )
	{
		// Start playing the hit animation
		AddGesture( (Activity) ACT_MGRUNT_CHARGE_ANTICIPATION );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_AlienGrunt_Melee::ChargeDamage( CBaseEntity *pTarget )
{
	if ( pTarget == NULL )
		return;

	CBasePlayer *pPlayer = ToBasePlayer( pTarget );

	if ( pPlayer != NULL )
	{
		//Kick the player angles
		pPlayer->ViewPunch( QAngle( 20, 20, -30 ) );	

		Vector	dir = pPlayer->WorldSpaceCenter() - WorldSpaceCenter();
		VectorNormalize( dir );
		dir.z = 0.0f;
		
		// Replaces the player's velocity: 250 away and 128 up
		Vector vecNewVelocity = dir * 250.0f;
		vecNewVelocity[2] += 128.0f;
		pPlayer->SetAbsVelocity( vecNewVelocity );

		color32 red = {128,0,0,128};
		UTIL_ScreenFade( pPlayer, red, 1.0f, 0.1f, FFADE_IN );
	}
	
	// Player takes less damage
	float flDamage = ( pPlayer == NULL ) ? 250 : sk_mgrunt_charge_dmg.GetFloat();
	
	// If it's being held by the player, break that bond
	Pickup_ForcePlayerToDropThisObject( pTarget );

	// Calculate the physics force
	ApplyChargeDamageMGrunt( this, pTarget, flDamage );
}

//-----------------------------------------------------------------------------
// Purpose: Handles the grunt charging into something. Returns true if it hit the world.
//-----------------------------------------------------------------------------
bool CNPC_AlienGrunt_Melee::HandleChargeImpact( Vector vecImpact, CBaseEntity *pEntity )
{
	// Cause a shock wave from this point which will disrupt nearby physics objects
	ImpactShock( vecImpact, 128, 350 );

	// Did we hit anything interesting?
	if ( !pEntity || pEntity->IsWorld() )
	{
		EnemyIsRightInFrontOfMe( &pEntity );

		// Did we manage to find him? If not, increment our charge miss count and abort.
		// Crashes if pEntity was NULL and the enemy isn't right in front, because pEntity is still NULL then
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

		if ( !IsPlayingGesture( (Activity) ACT_MGRUNT_CHARGE_HIT ) )
		{
			RestartGesture( (Activity) ACT_MGRUNT_CHARGE_HIT );
		}
		
		ChargeDamage( pEntity );
		
		pEntity->ApplyAbsVelocityImpulse( ( BodyDirection2D() * sk_mgrunt_charge_push_vel.GetFloat() ) + Vector( 0, 0, sk_mgrunt_charge_push_vel_vert.GetFloat() ) );

		if ( !pEntity->IsAlive() && GetEnemy() == pEntity )
		{
			SetEnemy( NULL );
		}

		// One charge hit per 2 s at most
		SetNextAttack( gpGlobals->curtime + 2.0f );
		SetActivity( (Activity) ACT_MGRUNT_CHARGE_STOP );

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

			// Objects heavier than half the grunt's mass stop the charge, lighter ones are run over
			if ( (!pPhysics->IsMoveable() || pPhysics->GetMass() > VPhysicsGetObject()->GetMass() * 0.5f ) )
				return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CNPC_AlienGrunt_Melee::ChargeSteer( void )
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
	if ( g_debug_mgrunt_charge.GetInt() == 1 )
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
	if ( g_debug_mgrunt_charge.GetInt() == 1 )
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
	if ( g_debug_mgrunt_charge.GetInt() == 1 )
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
//-----------------------------------------------------------------------------
bool CNPC_AlienGrunt_Melee::ShouldCharge( const Vector &startPos, const Vector &endPos, bool bUseCooldown, bool bCheckForCancel )
{
	// Must have a target
	if ( !GetEnemy() )
		return false;

	// Don't check the distance once we start charging
	if ( !bCheckForCancel )
	{
		// Wait for the cooldown
		if ( bUseCooldown && m_flChargeCooldownTime > gpGlobals->curtime )
			return false;

		float distance = UTIL_DistApprox2D( startPos, endPos );

		// 256 to 4096 units
		// Must be within our tolerance range
		if ( ( distance < 256 ) || ( distance > 4096 ) )
			return false;
	}

	// We only need to hit the endpos with the edge of our bounding box
	Vector vecDir = endPos - startPos;
	VectorNormalize( vecDir );
	float flWidth = WorldAlignSize().x * 0.5;
	Vector vecTargetPos = endPos - (vecDir * flWidth);

	// See if we can directly move there
	AIMoveTrace_t moveTrace;
	GetMoveProbe()->MoveLimit( NAV_GROUND, startPos, vecTargetPos, MASK_NPCSOLID_BRUSHONLY, GetEnemy(), &moveTrace );
	
	// Draw the probe
	if ( g_debug_mgrunt_charge.GetInt() == 1 )
	{
		Vector	enemyDir	= (vecTargetPos - startPos);
		float	enemyDist	= VectorNormalize( enemyDir );

		NDebugOverlay::BoxDirection( startPos, GetHullMins(), GetHullMaxs() + Vector(enemyDist,0,0), enemyDir, 0, 255, 0, 18, 1.0f );
	}

	// If we're not blocked, charge
	if ( IsMoveBlocked( moveTrace ) )
	{
		// Don't allow it if it's too close to us
		if ( UTIL_DistApprox( WorldSpaceCenter(), moveTrace.vEndPosition ) < 256 )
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

//========= Copyright Valve Corporation, All rights reserved. ============//

// npc_hecu_marine: a second, separate marine that is not used by the other marine code (ai_basemarine.cpp).
// - Its decisions come from a behaviour tree, not from schedules: "mainbehaviortreename" or ai/npc_hecu_marine.txt, and
//   "assaultbehaviortreename" or ai/npc_hecu_marine_assault.txt. See ai_behaviortreehost.h.
// - Fights on the side of the Xen aliens (CLASS_ALIEN_MILITARY) and uses alien grunt sounds.
// - Always gets weapon_mp5. Model "models/humans/marine.mdl" unless the map sets one.
// - skill.cfg has no sk_hecu_marine_* lines, so the defaults below are the real values: 60 health.
// - Only half finished: the melee hit and the dodge code below never do anything.
#include "cbase.h"
#include "props.h"
#include "ai_squad.h"
#include "ai_localnavigator.h"
#include "igameevents.h"
#include "ai_blended_movement.h"
#include "ai_baseactor.h"
#include "ai_behaviortreehost.h"
#include "npcevent.h"
#include "gamesystem_tacticalawareness.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_hecu_marine_health( "sk_hecu_marine_health", "60.0", 0 );
// Jump limits in units, speed in units/s, cooldown in seconds between jumps.
ConVar sk_hecu_marine_jump_rise_maximum( "sk_hecu_marine_jump_rise_maximum", "56.0", 0 );
ConVar sk_hecu_marine_jump_distance_maximum( "sk_hecu_marine_jump_distance_maximum", "160.0", 0 );
ConVar sk_hecu_marine_jump_drop_maximum( "sk_hecu_marine_jump_drop_maximum", "176.0", 0 );
ConVar sk_hecu_marine_jump_horizontal_speed_maximum( "sk_hecu_marine_jump_horizontal_speed_maximum", "192.0", 0 );
ConVar sk_hecu_marine_jump_gravity( "sk_hecu_marine_jump_gravity", "1.0", 0 );
ConVar sk_hecu_marine_jump_cooldown_minimum( "sk_hecu_marine_jump_cooldown_minimum", "3.5", 0 );
ConVar sk_hecu_marine_jump_cooldown_maximum( "sk_hecu_marine_jump_cooldown_maximum", "7.0", 0 );
// Melee1 is the close attack, melee2 the lunge. cone_angle is a cosine: 0.866 = 30 degrees, 0.793 = 37.5 degrees each
// side. These set the melee conditions; damage and below are only read by MeleeAttack(), which is never called.
ConVar sk_hecu_marine_melee1_distance_minimum( "sk_hecu_marine_melee1_distance_minimum", "0.0", 0 );
ConVar sk_hecu_marine_melee1_distance_maximum( "sk_hecu_marine_melee1_distance_maximum", "64.0", 0 );
ConVar sk_hecu_marine_melee1_cone_angle( "sk_hecu_marine_melee1_cone_angle", "0.86602540378443864676372317075294", 0 );
ConVar sk_hecu_marine_melee2_distance_minimum( "sk_hecu_marine_melee2_distance_minimum", "64.0", 0 );
ConVar sk_hecu_marine_melee2_distance_maximum( "sk_hecu_marine_melee2_distance_maximum", "192.0", 0 );
ConVar sk_hecu_marine_melee2_cone_angle( "sk_hecu_marine_melee2_cone_angle", "0.7933533402912351645797769615013", 0 );
ConVar sk_hecu_marine_melee_delta_z_maximum( "sk_hecu_marine_melee_delta_z_maximum", "64.0", 0 );
ConVar sk_hecu_marine_melee_damage( "sk_hecu_marine_melee_damage", "25.0", 0 );
ConVar sk_hecu_marine_melee_trace_distance( "sk_hecu_marine_melee_trace_distance", "32.0", 0 );
ConVar sk_hecu_marine_melee_force( "sk_hecu_marine_melee_force", "512.0", 0 );
ConVar sk_hecu_marine_melee_viewpunch_low( "sk_hecu_marine_melee_viewpunch_low", "0.0 0.0 0.0", 0 );
ConVar sk_hecu_marine_melee_viewpunch_high( "sk_hecu_marine_melee_viewpunch_high", "0.0 0.0 0.0", 0 );
// These change nothing: the dodge check ends in GatherAvoidanceConditions(), which is empty.
ConVar sk_hecu_marine_dodge_chance( "sk_hecu_marine_dodge_chance", "1.0", 0 );
ConVar sk_hecu_marine_dodge_span_abosolute_minimum( "sk_hecu_marine_dodge_span_abosolute_minimum", "0.5625", 0 );
ConVar sk_hecu_marine_dodge_span_randomization_minimum( "sk_hecu_marine_dodge_span_randomization_minimum", "1.75", 0 );
ConVar sk_hecu_marine_dodge_span_randomization_maximum( "sk_hecu_marine_dodge_span_randomization_maximum", "5.25", 0 );
ConVar sk_hecu_marine_dodge_ledge_distance_check( "sk_hecu_marine_dodge_ledge_distance_check", "160.0", 0 );

#define HECU_AE_RELOAD	2

extern bool BreakOrDropPlayerHeldItem( CBaseEntity *pBreaker, CBaseEntity *pHeld, CTakeDamageInfo *pInfo, float flDamage );

class CNPC_HazardousEnvironmentCombatUnit;

class CAI_HazardousEnvironmentCombatUnitMotor : public CAI_BlendedMotor
{
public:
	DECLARE_CLASS( CAI_HazardousEnvironmentCombatUnitMotor, CAI_BlendedMotor );
	DECLARE_DATADESC();

	CAI_HazardousEnvironmentCombatUnitMotor( CNPC_HazardousEnvironmentCombatUnit *pOuter );

	virtual void MoveJumpStart( const Vector &velocity );
	virtual int MoveJumpExecute();
	virtual AIMoveResult_t MoveJumpStop();

	CNPC_HazardousEnvironmentCombatUnit *GetOuter();

private:
};

class CAI_HazardousEnvironmentCombatUnitBase : public CAI_BaseActor
{
public:
	DECLARE_CLASS( CAI_HazardousEnvironmentCombatUnitBase, CAI_BaseActor );
	DECLARE_DATADESC();


private:
};

enum
{
	TASK_HECU_MARINE_SET_STANDING = CAI_BehaviorTreeHost<CAI_HazardousEnvironmentCombatUnitBase>::NEXT_TASK,	// 172
};

enum
{
	COND_HECU_MARINE_HEALTH_MEDIUM = LAST_SHARED_CONDITION,	// 72	// health between 35% and 66%
	COND_HECU_MARINE_HEALTH_LOW,	// 73				// health below 35%
};

class CNPC_HazardousEnvironmentCombatUnit : public CAI_BehaviorTreeHost<CAI_HazardousEnvironmentCombatUnitBase>
{
public:
	DECLARE_CLASS( CNPC_HazardousEnvironmentCombatUnit, CAI_BehaviorTreeHost<CAI_HazardousEnvironmentCombatUnitBase> );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual int OnTakeDamage( CTakeDamageInfo const& a0 );
	virtual bool CanStandOn( CBaseEntity* a0 ) const;
	virtual void StartTouch( CBaseEntity* a0 );
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Activity NPC_TranslateActivity( Activity a0 );
	virtual Disposition_t IRelationType( CBaseEntity* a0 );
	virtual CAI_Motor * CreateMotor();
	virtual void GatherConditions();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual void CheckFlinches();
	virtual void ClearCondition( int a0 );
	virtual int GetSoundInterests();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 );
	virtual float MaxYawSpeed();
	virtual bool IsJumpLegal( Vector const& a0, Vector const& a1, Vector const& a2 ) const;
	virtual float GetMaxJumpSpeed() const;
	virtual float GetJumpGravity() const;
	virtual bool OverrideMove( float a0 );
	virtual bool OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 );
	virtual bool ValidEyeTarget( Vector const& a0 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual bool IsHeavyDamage( CTakeDamageInfo const& a0 );
	virtual bool ValidHeadTarget( Vector const& a0 );

	void AddJumpCooldown( bool bForce );
	bool IsInJumpCooldown() const;

private:
	void MeleeAttack( bool bRight );					// never called
	void LocalNavigatorCheckForObstacles( float flInterval );
	void GatherAvoidanceConditions( const Vector &vecPos );
	void UpdateEnemyGunDirectionAvoidance();

	DEFINE_CUSTOM_AI;	// m_ScheduleLoader at 0x10a4

private:
	bool	m_bIsSwarmingEnabled = false;	// 0x10a5	// never set to true
	char	m_pad_10a6[2];
	float	m_flNextObstacleCheckTime = 0.0f;	// 0x10a8
	float	m_flNextJumpAvailableTime = 0.0f;	// 0x10ac
	float	m_flLastTakeDamageTime = 0.0f;	// 0x10b0
	float	m_flTakeDamageAccumulationDuration = 0.109375f;	// 0x10b4
	float	m_flAccumulatedDamage = 0.0f;	// 0x10b8
	float	m_flNextDodgeAvailableTime = 0.0f;	// 0x10bc	// not used
	float	m_flNextDodgeCheckTime = 0.0f;	// 0x10c0
	// sizeof 4292 (0x10c4)
};

inline CNPC_HazardousEnvironmentCombatUnit *CAI_HazardousEnvironmentCombatUnitMotor::GetOuter()
{
	return static_cast<CNPC_HazardousEnvironmentCombatUnit *>( BaseClass::GetOuter() );
}

AIMoveResult_t CAI_HazardousEnvironmentCombatUnitMotor::MoveJumpStop()
{
	GetOuter()->AddJumpCooldown( true );
	return BaseClass::MoveJumpStop();
}

int CAI_HazardousEnvironmentCombatUnitMotor::MoveJumpExecute()
{
	GetOuter()->AddJumpCooldown( false );
	return BaseClass::MoveJumpExecute();
}

void CAI_HazardousEnvironmentCombatUnitMotor::MoveJumpStart( const Vector &velocity )
{
	if ( GetOuter()->IsInJumpCooldown() )
		return;

	GetOuter()->AddJumpCooldown( false );
	BaseClass::MoveJumpStart( velocity );
}

void CNPC_HazardousEnvironmentCombatUnit::Spawn()
{
	Precache();
	SetModel( STRING( GetModelName() ) );

	BaseClass::Spawn();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetHullType( HULL_HUMAN );
	SetHullSizeNormal();
	SetMoveType( MOVETYPE_STEP );
	SetNavType( NAV_GROUND );
	SetDefaultEyeOffset();
	m_flFieldOfView = -0.7f;							// a cosine: sees 134 degrees to each side
	SetBloodColor( BLOOD_COLOR_RED );

	SetMaxHealth( sk_hecu_marine_health.GetInt() );
	SetHealth( GetMaxHealth() );
	SetNextAttack( 0 );
	// No limit on weapon range. The sight distance is set back to 4096 units after NPCInit().
	AddSpawnFlags( SF_NPC_LONG_RANGE );

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_DUCK );
	CapabilitiesAdd( bits_CAP_USE | bits_CAP_DOORS_GROUP );
	CapabilitiesAdd( bits_CAP_SQUAD | bits_CAP_FRIENDLY_DMG_IMMUNE | bits_CAP_NO_HIT_SQUADMATES );
	CapabilitiesAdd( bits_CAP_MOVE_SHOOT | bits_CAP_USE_WEAPONS | bits_CAP_AIM_GUN );
	CapabilitiesAdd( bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE );

	m_HackedGunPos = Vector( 0, 0, 48 );

	OnUpdateShotRegulator();
	GetShotRegulator()->Reset( true );

	NPCInit();

	SetDistLook( 4096.0f );

	GiveWeapon( MAKE_STRING( "weapon_mp5" ) );
}

void CNPC_HazardousEnvironmentCombatUnit::Precache()
{
	if ( !GetModelName() )
	{
		SetModelName( MAKE_STRING( "models/humans/marine.mdl" ) );
	}

	PropBreakablePrecacheAll( GetModelName() );

	BaseClass::Precache();
}

Class_T CNPC_HazardousEnvironmentCombatUnit::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

int CNPC_HazardousEnvironmentCombatUnit::OnTakeDamage( const CTakeDamageInfo &info )
{
	float flCurTime = gpGlobals->curtime;
	// Never true, the last hit can't be in the future. The sum is only reset together with COND_HEAVY_DAMAGE.
	if ( m_flTakeDamageAccumulationDuration + flCurTime < m_flLastTakeDamageTime )
	{
		m_flAccumulatedDamage = 0;
	}

	if ( HasCondition( COND_HEAVY_DAMAGE ) )
	{
		m_flAccumulatedDamage = 0;
	}

	float flScale = 1.0f;
	if ( info.GetDamageType() & ( DMG_SHOCK | DMG_SONIC | DMG_ENERGYBEAM ) )
		flScale = 0.703125f;
	m_flLastTakeDamageTime = flCurTime;
	m_flAccumulatedDamage += flScale * info.GetDamage();

	return BaseClass::OnTakeDamage( info );
}

bool CNPC_HazardousEnvironmentCombatUnit::CanStandOn( CBaseEntity *pSurface ) const
{
	if ( dynamic_cast<CBaseCombatCharacter *>( pSurface ) )
		return false;

	return BaseClass::CanStandOn( pSurface );
}

void CNPC_HazardousEnvironmentCombatUnit::StartTouch( CBaseEntity *pOther )
{
	CBaseCombatCharacter *pBCC = dynamic_cast<CBaseCombatCharacter *>( pOther );
	if ( pBCC )
	{
		Vector vecMyVelocity = GetAbsVelocity();
		Vector vecOtherVelocity = pOther->GetAbsVelocity();
		Vector vecForce = ( pOther->EyePosition() - EyePosition() ).Normalized() * ( vecMyVelocity.Length() + vecOtherVelocity.Length() );
		// Bumping into any character hurts it: 2% of both speeds added up, at most 50, nothing below 500 units/s in total.
		float flDamage = Min( vecForce.Length() * 0.02f, 50.0f );
		if ( flDamage > 10.0f )
		{
			CTakeDamageInfo info( this, this, vecForce, EyePosition(), flDamage, DMG_CRUSH );
			pBCC->TakeDamage( info );
		}
	}

	BaseClass::StartTouch( pOther );
}

void CNPC_HazardousEnvironmentCombatUnit::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->Event() == HECU_AE_RELOAD )
	{
		CBaseCombatWeapon *pWeapon = GetActiveWeapon();
		if ( pWeapon )
		{
			pWeapon->WeaponSound( RELOAD_NPC );
			pWeapon->m_iClip1 = pWeapon->GetMaxClip1();
			pWeapon->m_iClip2 = pWeapon->GetMaxClip2();
		}

		ClearCondition( COND_LOW_PRIMARY_AMMO );
		ClearCondition( COND_NO_PRIMARY_AMMO );
		ClearCondition( COND_NO_SECONDARY_AMMO );
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}
Activity CNPC_HazardousEnvironmentCombatUnit::NPC_TranslateActivity( Activity eNewActivity )
{
	if ( eNewActivity == ACT_IDLE )
		eNewActivity = ACT_IDLE_ANGRY;

	return BaseClass::NPC_TranslateActivity( eNewActivity );
}

Disposition_t CNPC_HazardousEnvironmentCombatUnit::IRelationType( CBaseEntity *pTarget )
{
	// Hates every player and every npc_human_*, whatever relationships the map sets.
	if ( strstr( pTarget->GetClassname(), "player" ) )
		return D_HT;

	if ( strstr( pTarget->GetClassname(), "npc_human_" ) )
		return D_HT;

	return BaseClass::IRelationType( pTarget );
}

CAI_Motor *CNPC_HazardousEnvironmentCombatUnit::CreateMotor()
{
	return new CAI_HazardousEnvironmentCombatUnitMotor( this );
}

void CNPC_HazardousEnvironmentCombatUnit::GatherConditions()
{
	float flMaxHealth = GetMaxHealth();
	float flHealth = m_iHealth;

	ClearCondition( COND_HECU_MARINE_HEALTH_MEDIUM );
	ClearCondition( COND_HECU_MARINE_HEALTH_LOW );

	if ( flHealth < flMaxHealth * 0.3515625f )
	{
		SetCondition( COND_HECU_MARINE_HEALTH_LOW );
	}
	else if ( flHealth < flMaxHealth * 0.6591797f )
	{
		SetCondition( COND_HECU_MARINE_HEALTH_MEDIUM );
	}

	UpdateEnemyGunDirectionAvoidance();

	BaseClass::GatherConditions();
}

void CNPC_HazardousEnvironmentCombatUnit::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_HECU_MARINE_SET_STANDING:					// 1 = stand, 0 = crouch
		if ( pTask->flTaskData >= 0.5f )
			Stand();
		else
			Crouch();
		TaskComplete();
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

void CNPC_HazardousEnvironmentCombatUnit::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

void CNPC_HazardousEnvironmentCombatUnit::CheckFlinches()
{
}

void CNPC_HazardousEnvironmentCombatUnit::ClearCondition( int iCondition )
{
	if ( iCondition == COND_HEAVY_DAMAGE )
	{
		m_flAccumulatedDamage = 0;
	}

	BaseClass::ClearCondition( iCondition );
}

int CNPC_HazardousEnvironmentCombatUnit::GetSoundInterests()
{
	return SOUND_WORLD | SOUND_COMBAT | SOUND_PLAYER | SOUND_DANGER | SOUND_BULLET_IMPACT | SOUND_CARCASS | SOUND_PHYSICS_DANGER | SOUND_MOVE_AWAY;
}

void CNPC_HazardousEnvironmentCombatUnit::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

void CNPC_HazardousEnvironmentCombatUnit::AlertSound()
{
	EmitSound( "npc_sounds_alien_grunt.Alert" );

	IGameEvent *event = gameeventmanager->CreateEvent( "npc_hecu_alert" );
	if ( event )
	{
		event->SetInt( "entindex", entindex() );
		event->SetInt( "victim", entindex() );
		gameeventmanager->FireEvent( event );
	}
}

void CNPC_HazardousEnvironmentCombatUnit::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

void CNPC_HazardousEnvironmentCombatUnit::PainSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

bool CNPC_HazardousEnvironmentCombatUnit::MovementCost( int moveType, const Vector &vecStart, const Vector &vecEnd, int iSrcNode, int iDestNode, float *pCost )
{
#ifdef _MSC_VER
	float flCost = ( vecEnd - vecStart ).Length();
#else
	float dx = vecEnd.x - vecStart.x;
	float dy = vecEnd.y - vecStart.y;
	float dz = vecEnd.z - vecStart.z;
	float flCost = sqrtf( dz * dz + dx * dx + dy * dy );
#endif
	CAI_Enemies *pEnemies = GetEnemies();
	AIEnemiesIter_t iter;
	for ( AI_EnemyInfo_t *pEMemory = pEnemies->GetFirst( &iter ); pEMemory; pEMemory = pEnemies->GetNext( &iter ) )
	{
		CBaseCombatCharacter *pBCC = pEMemory->hEnemy->MyCombatCharacterPointer();
		if ( !pBCC )
			continue;

		int iEntry = GameSystemTacticalAwareness()->FindTacticalAwarenessEntryIndex( pBCC );
		const TacticalAwarenessEntry_t *pEntry = GameSystemTacticalAwareness()->GetTacticalAwarenessEntryByIndex( iDestNode, iEntry );
		if ( !pEntry )
			continue;

#ifdef _MSC_VER
		float flDistance = Clamp( pEntry->m_flDistance, 0.0f, 4096.0f );
		float flFacing = IsFinite( pEntry->m_flDot ) ? Max( 0.0f, pEntry->m_flDot ) : 0.0f;

		float flWeight = ( 4096.0f - flDistance ) / 4096.0f * flFacing;
		float flVisible = IsFinite( pEntry->m_flDot ) ? 1.0 : 0.0;
		float flPenalty = flVisible * flWeight * 4096.0f;
		flCost += ( pBCC == GetEnemy() ? 1.0f : 0.375f ) * flPenalty;
#else
		float flDistance = pEntry->m_flDistance;
		float flDot = pEntry->m_flDot;
		float flThreat = 0.0f;
		if ( IsFinite( flDot ) )
			flThreat = ( 4096.0f - Max( Min( flDistance, 4096.0f ), 0.0f ) ) * Max( flDot, 0.0f );
		flCost += flThreat * ( pBCC == GetEnemy() ? 1.0f : 0.375f );
#endif
	}

	*pCost = flCost;
	return true;
}

float CNPC_HazardousEnvironmentCombatUnit::MaxYawSpeed()
{
	// Degrees per 0.1 s below, then halved.
	float flScale = m_bIsSwarmingEnabled ? 0.125f : 0.5f;
	float flSpeed;

	switch ( GetActivity() )
	{
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		flSpeed = 45.0f;
		break;

	case ACT_RUN:
		flSpeed = 15.0f;
		break;

	case ACT_RUN_HURT:
		flSpeed = 15.0f;
		break;

	case ACT_MELEE_ATTACK1:
	case ACT_MELEE_ATTACK2:
		flSpeed = 15.0f;
		break;

	case ACT_WALK:
		flSpeed = 20.0f;
		break;

	case ACT_WALK_CROUCH:
		flSpeed = 20.0f;
		break;

	case ACT_WALK_AIM:
		flSpeed = 25.0f;
		break;

	case ACT_RUN_AIM:
		flSpeed = 25.0f;
		break;

	case ACT_RANGE_ATTACK1:
	case ACT_RANGE_ATTACK2:
		flSpeed = 25.0f;
		break;

	default:
		flSpeed = 35.0f;
		break;
	}

	return flSpeed * flScale;
}

bool CNPC_HazardousEnvironmentCombatUnit::IsJumpLegal( const Vector &startPos, const Vector &apex, const Vector &endPos ) const
{
	if ( IsInJumpCooldown() )
		return false;

	const float MAX_JUMP_RISE = sk_hecu_marine_jump_rise_maximum.GetFloat();
	const float MAX_JUMP_DISTANCE = sk_hecu_marine_jump_distance_maximum.GetFloat();
	const float MAX_JUMP_DROP = sk_hecu_marine_jump_drop_maximum.GetFloat();

	return BaseClass::IsJumpLegal( startPos, apex, endPos, MAX_JUMP_RISE, MAX_JUMP_DROP, MAX_JUMP_DISTANCE );
}

float CNPC_HazardousEnvironmentCombatUnit::GetMaxJumpSpeed() const
{
	return sk_hecu_marine_jump_horizontal_speed_maximum.GetFloat();
}

float CNPC_HazardousEnvironmentCombatUnit::GetJumpGravity() const
{
	return sk_hecu_marine_jump_gravity.GetFloat();
}

bool CNPC_HazardousEnvironmentCombatUnit::OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval )
{
	CBaseCombatCharacter *pEnemy = GetEnemyCombatCharacterPointer();
	if ( pEnemy && pEnemy->FVisible( this ) )
	{
		Vector vecEnemyLKP = GetEnemyLKP();
		Vector vecMoveDir = move.dir;
		Vector vecToEnemy = ( vecEnemyLKP - EyePosition() ).Normalized();

		float flDot = DotProduct( vecMoveDir, vecToEnemy );
		float flMinDot = -0.38268343f;
		if ( flDot > flMinDot )
		{
			AddFacingTarget( pEnemy, pEnemy->WorldSpaceCenter(), 2.5f, ( flDot - flMinDot ) * 0.25f );
		}
	}

	LocalNavigatorCheckForObstacles( flInterval );
	return BaseClass::OverrideMoveFacing( move, flInterval );
}

bool CNPC_HazardousEnvironmentCombatUnit::OverrideMove( float flInterval )
{
	LocalNavigatorCheckForObstacles( flInterval );
	return BaseClass::OverrideMove( flInterval );
}

void CNPC_HazardousEnvironmentCombatUnit::MeleeAttack( bool bRight )
{
	Vector vecClaw;
	if ( !GetAttachment( bRight ? "rightclaw" : "leftclaw", vecClaw ) )
		return;

	Vector vecForward, vecRight, vecUp;
	AngleVectors( GetLocalAngles(), &vecForward, &vecRight, &vecUp );

	float flForce = sk_hecu_marine_melee_force.GetFloat();
	Vector vecForce = vecRight * ( bRight ? 96.0f : -96.0f ) + vecForward * 480.0f + vecUp * 32.0f;
	VectorNormalize( vecForce );
	vecForce *= flForce;

	QAngle angViewPunch = UTIL_QAngleFromConVar( bRight ? sk_hecu_marine_melee_viewpunch_low : sk_hecu_marine_melee_viewpunch_high );

	Vector vecMins = NAI_Hull::Mins( GetHullType() );
	Vector vecMaxs = NAI_Hull::Maxs( GetHullType() );

	trace_t tr;
	UTIL_TraceHull( EyePosition(), vecClaw + vecForward * sk_hecu_marine_melee_trace_distance.GetFloat(), vecMins, vecMaxs, MASK_SHOT_HULL, this, COLLISION_GROUP_NONE, &tr );

	CBaseEntity *pHit = tr.m_pEnt;
	if ( !pHit || pHit->m_takedamage != DAMAGE_YES )
		return;

	float flDamage = sk_hecu_marine_melee_damage.GetFloat();
	CTakeDamageInfo info( this, this, vecForce, vecClaw, flDamage, DMG_CLUB );

	if ( UTIL_ShouldShowBlood( pHit->BloodColor() ) )
	{
		SpawnBlood( vecClaw, vecForce, pHit->BloodColor(), flDamage );
	}

	pHit->SetAbsOrigin( pHit->GetAbsOrigin() + Vector( 0, 0, 2 ) );
	pHit->RemoveFlag( FL_ONGROUND );
	pHit->SetGroundEntity( NULL );
	pHit->TakeDamage( info );

	CBasePlayer *pPlayer = ToBasePlayer( pHit );
	if ( pPlayer )
	{
		pPlayer->ViewPunch( angViewPunch );
		pPlayer->VelocityPunch( vecForce );
		UTIL_ScreenShake( pHit->GetAbsOrigin(), 100.0f, 1.5f, 1.0f, 2.0f, SHAKE_START );
	}
	else if ( pHit->GetMoveType() == MOVETYPE_VPHYSICS && pHit->VPhysicsGetObject() )
	{
		if ( !BreakOrDropPlayerHeldItem( this, pHit, NULL, pHit->GetHealth() ) )
		{
			CBreakableProp *pProp = dynamic_cast<CBreakableProp *>( pHit );
			if ( pProp )
			{
				CTakeDamageInfo breakInfo( this, this, pProp->GetHealth(), DMG_CLUB );
				pProp->Break( this, breakInfo );
			}
		}
	}

	if ( pHit->IsPlayer() )
	{
		EmitSound( "Player.FallGib" );
	}

	if ( pHit->IsWorld() )
	{
		EmitSound( "npc_sounds_alien_grunt.ShoveHit" );
	}
}

void CNPC_HazardousEnvironmentCombatUnit::LocalNavigatorCheckForObstacles( float flInterval )
{
	float flCurTime = gpGlobals->curtime;
	if ( flCurTime > m_flNextObstacleCheckTime )
	{
		m_flNextObstacleCheckTime = flCurTime + RandomFloat( 0.125f, 0.5f );

		if ( GetSquad() )
		{
			AISquadIter_t iter;
			for ( CAI_BaseNPC *pMember = GetSquad()->GetFirstMember( &iter ); pMember; pMember = GetSquad()->GetNextMember( &iter ) )
			{
				if ( !pMember || !pMember->IsAlive() || pMember == this )
					continue;

				float flRadius = pMember->CollisionProp()->BoundingRadius() * 1.25f;
				GetLocalNavigator()->AddObstacle( pMember->GetAbsOrigin() + pMember->GetAbsVelocity() * flInterval, flRadius, AIMST_AVOID_NPC );
			}
		}

		CBaseEntity *pEntity;
		for ( CEntitySphereQuery sphere( GetAbsOrigin(), 256.0f, FL_CLIENT | FL_FAKECLIENT | FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
		{
			CBaseCombatCharacter *pBCC = dynamic_cast<CBaseCombatCharacter *>( pEntity );
			if ( !pBCC || pBCC == this || pBCC->IsMarkedForDeletion() || IRelationType( pBCC ) == D_HT )
				continue;

			float flRadius = pBCC->CollisionProp()->BoundingRadius() * 1.25f;
			Vector vecPos = pBCC->GetAbsOrigin() + pBCC->GetAbsVelocity() * flInterval;
			GetLocalNavigator()->AddObstacle( vecPos, flRadius, AIMST_AVOID_NPC );
		}
	}
}

void CNPC_HazardousEnvironmentCombatUnit::GatherAvoidanceConditions( const Vector &vecPos )
{
}

void CNPC_HazardousEnvironmentCombatUnit::UpdateEnemyGunDirectionAvoidance()
{
	float flCurTime = gpGlobals->curtime;
	if ( flCurTime < m_flNextDodgeCheckTime )
		return;

	float flMinSpan = sk_hecu_marine_dodge_span_randomization_minimum.GetFloat();
	float flMaxSpan = sk_hecu_marine_dodge_span_randomization_maximum.GetFloat();
	m_flNextDodgeCheckTime = flCurTime + RandomFloat( flMinSpan, flMaxSpan );

	float flChance = sk_hecu_marine_dodge_chance.GetFloat();
	if ( RandomFloat( 0.0f, 1.0f ) > flChance )
		return;

	CBaseCombatCharacter *pEnemy = GetEnemyCombatCharacterPointer();
	if ( !pEnemy )
		pEnemy = UTIL_GetLocalPlayer();

	if ( !pEnemy )
		return;

	Vector vecToMe = ( EyePosition() - pEnemy->EyePosition() ).Normalized();

	Vector vecAim;
	AngleVectors( pEnemy->EyeAngles(), &vecAim, NULL, NULL );

	if ( DotProduct( vecAim, vecToMe ) >= 0.9659258f && pEnemy->FVisible( this ) )
	{
		GatherAvoidanceConditions( vecAim );
	}
}

void CNPC_HazardousEnvironmentCombatUnit::AddJumpCooldown( bool bForce )
{
	float flCurTime = gpGlobals->curtime;
	if ( bForce || flCurTime > m_flNextJumpAvailableTime )
	{
		float flMinCooldown = sk_hecu_marine_jump_cooldown_minimum.GetFloat();
		float flMaxCooldown = sk_hecu_marine_jump_cooldown_maximum.GetFloat();
		m_flNextJumpAvailableTime = flCurTime + RandomFloat( flMinCooldown, flMaxCooldown );
	}
}

bool CNPC_HazardousEnvironmentCombatUnit::IsInJumpCooldown() const
{
	return m_flNextJumpAvailableTime > gpGlobals->curtime;
}

CAI_HazardousEnvironmentCombatUnitMotor::CAI_HazardousEnvironmentCombatUnitMotor( CNPC_HazardousEnvironmentCombatUnit *pOuter )
 :	BaseClass( pOuter )
{
}

bool CNPC_HazardousEnvironmentCombatUnit::ValidEyeTarget( const Vector &lookTargetPos )
{
	return ValidHeadTarget( lookTargetPos );
}

int CNPC_HazardousEnvironmentCombatUnit::MeleeAttack1Conditions( float flDot, float flDist )
{
	CBaseEntity *pEnemy = GetEnemy();
	if ( !pEnemy )
		return COND_NONE;

	float flMaxDeltaZ = sk_hecu_marine_melee_delta_z_maximum.GetFloat();
	if ( abs( EyePosition().z - pEnemy->EyePosition().z ) > flMaxDeltaZ )
		return COND_NONE;

	float flMinDist = sk_hecu_marine_melee1_distance_minimum.GetFloat();
	float flMaxDist = sk_hecu_marine_melee1_distance_maximum.GetFloat();
	float flConeAngle = sk_hecu_marine_melee1_cone_angle.GetFloat();
	if ( flMinDist > flDist )
		return COND_NONE;
	if ( flDist > flMaxDist )
		return COND_NONE;
	if ( flConeAngle > flDot )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK1;
}

int CNPC_HazardousEnvironmentCombatUnit::MeleeAttack2Conditions( float flDot, float flDist )
{
	CBaseEntity *pEnemy = GetEnemy();
	if ( !pEnemy )
		return COND_NONE;

	float flMaxDeltaZ = sk_hecu_marine_melee_delta_z_maximum.GetFloat();
	if ( abs( EyePosition().z - pEnemy->EyePosition().z ) > flMaxDeltaZ )
		return COND_NONE;

	float flMinDist = sk_hecu_marine_melee2_distance_minimum.GetFloat();
	float flMaxDist = sk_hecu_marine_melee2_distance_maximum.GetFloat();
	float flConeAngle = sk_hecu_marine_melee2_cone_angle.GetFloat();
	if ( flMinDist > flDist )
		return COND_NONE;
	if ( flDist > flMaxDist )
		return COND_NONE;
	if ( flConeAngle > flDot )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK2;
}

// Heavy damage: all hits since the last reset together took more than about 40% of the full health.
bool CNPC_HazardousEnvironmentCombatUnit::IsHeavyDamage( const CTakeDamageInfo &info )
{
	return m_flAccumulatedDamage > sk_hecu_marine_health.GetFloat() * 0.3955078125f;
}

bool CNPC_HazardousEnvironmentCombatUnit::ValidHeadTarget( const Vector &lookTargetPos )
{
	Vector vFacing = HeadDirection3D();
	return DotProduct( vFacing, ( lookTargetPos - EyePosition() ).Normalized() ) > 0.5f;
}

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

AI_BEGIN_CUSTOM_NPC( npc_hecu_marine, CNPC_HazardousEnvironmentCombatUnit )

	DECLARE_TASK( TASK_HECU_MARINE_SET_STANDING )

	DECLARE_CONDITION( COND_HECU_MARINE_HEALTH_MEDIUM )
	DECLARE_CONDITION( COND_HECU_MARINE_HEALTH_LOW )

AI_END_CUSTOM_NPC()

BEGIN_DATADESC( CNPC_HazardousEnvironmentCombatUnit )	// base CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost
	DEFINE_FIELD( m_flNextObstacleCheckTime, FIELD_TIME ),	// +0x10a8
	DEFINE_FIELD( m_flNextJumpAvailableTime, FIELD_TIME ),	// +0x10ac
	DEFINE_FIELD( m_bIsSwarmingEnabled, FIELD_BOOLEAN ),	// +0x10a5
	DEFINE_FIELD( m_flLastTakeDamageTime, FIELD_TIME ),	// +0x10b0
	DEFINE_FIELD( m_flTakeDamageAccumulationDuration, FIELD_FLOAT ),	// +0x10b4
	DEFINE_FIELD( m_flAccumulatedDamage, FIELD_FLOAT ),	// +0x10b8
	DEFINE_FIELD( m_flNextDodgeAvailableTime, FIELD_TIME ),	// +0x10bc
	DEFINE_FIELD( m_flNextDodgeCheckTime, FIELD_TIME ),	// +0x10c0
END_DATADESC()

typedef CAI_BehaviorTreeHost<CAI_HazardousEnvironmentCombatUnitBase> CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost )	// base CAI_HazardousEnvironmentCombatUnitBase
	DEFINE_BEHAVIORTREEHOST_FIELDS()
END_DATADESC()

typedef CBehaviorTreeNodeNPCRootBase<CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost> CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeRoot;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeRoot )	// base CBehaviorTreeNodeDecoratorBase
	DEFINE_BEHAVIORTREEROOT_FIELDS()
END_DATADESC()

typedef CBehaviorTreeNodeNPCTaskBase<CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost> CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeTask;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeTask )	// base CBehaviorTreeNodeBase
	DEFINE_BEHAVIORTREETASK_FIELDS()
END_DATADESC()

#ifdef BMS_WIN32_SERVER
INSTALL_BEHAVIORTREEHOST_FACTORIES( CNPC_HazardousEnvironmentCombatUnit_BehaviorTree );
#else
static struct CBehaviorTreeNodeHECUFactoryInstaller
{
	CBehaviorTreeNodeHECUFactoryInstaller()
	{
		BehaviorTreeNodeSafePointerSaveRestoreOperations()->InstallFactory( &CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeRoot::CBehaviorTreeNodeNPCRootCreate, "CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeRoot" );
		BehaviorTreeNodeSafePointerSaveRestoreOperations()->InstallFactory( &CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeTask::CBehaviorTreeNodeNPCTaskCreate, "CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeTask" );
	}
} g_CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeFactoryInstaller;
#endif

LINK_ENTITY_TO_CLASS( npc_hecu_marine, CNPC_HazardousEnvironmentCombatUnit );	// sizeof 4292

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
COMPILE_TIME_ASSERT( sizeof( CNPC_HazardousEnvironmentCombatUnit ) == 0x10c4 );
#endif

BEGIN_DATADESC( CAI_HazardousEnvironmentCombatUnitMotor )	// base CAI_BlendedMotor
END_DATADESC()

BEGIN_DATADESC( CAI_HazardousEnvironmentCombatUnitBase )	// base CAI_BaseActor
END_DATADESC()


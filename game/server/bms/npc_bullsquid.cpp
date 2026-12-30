//========= Copyright Valve Corporation, All rights reserved. ============//

// Purpose: Bullsquid. Spits a spray of acid from far away, bites and whips its tail up close.
//			Shipped numbers (skill.cfg): 80 health, bullets only do 35% damage and buckshot 75%, the .357 full.
//				spit	135 to 2048 units: 9 globs of 4 damage each, flying at 792 units/s,
//						0.75 to 1.5 seconds between spits
//				whip	50 damage to everything within 135 units, all around it
//				bite	25 damage, 76 units in front of the mouth
//			Hates headcrabs as well as humans and the player, but only ever bites headcrabs.
//			With no enemy around it wanders, and walks to corpses within 512 units to eat them.
//			Eating doesn't heal it: a hurt squid loses up to 10 health per bite (AE_EAT_GIB in ai_behavior_eat.cpp).
//			npc_bullsquid_melee is the same animal without the spit.

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_behavior.h"
#include "ai_blended_movement.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_drown.h"
#include "ai_behavior_eat.h"
#include "ai_motor.h"
#include "ai_squadslot.h"
#include "ammodef.h"
#include "npcevent.h"
#include "shot_manipulator.h"
#include "bms_basedetenator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
extern const char *DetenatorIDToClassname( int iDetonatorID );
extern ConVar sk_detenator_spit_gravity;

// The shipped values come from skill.cfg. It has no sk_bullsquid_viewpunch_*, so those stay 0 and hits don't
// kick the view; set them to "pitch yaw roll" in degrees to change that.
ConVar sk_bullsquid_health( "sk_bullsquid_health", "0", 0 );
ConVar sk_bullsquid_whip_dmg( "sk_bullsquid_whip_dmg", "0", 0 );
ConVar sk_bullsquid_whip_range( "sk_bullsquid_whip_range", "0", 0 );
ConVar sk_bullsquid_whip_force( "sk_bullsquid_whip_force", "0", 0 );	// push in units/s, plus 40% of it upwards; players only
ConVar sk_bullsquid_viewpunch_whip( "sk_bullsquid_viewpunch_whip", "0", 0 );
ConVar sk_bullsquid_bite_dmg( "sk_bullsquid_bite_dmg", "0", 0 );
ConVar sk_bullsquid_bite_range( "sk_bullsquid_bite_range", "0", 0 );
ConVar sk_bullsquid_viewpunch_bite( "sk_bullsquid_viewpunch_bite", "0", 0 );
ConVar sk_bullsquid_spit_amount( "sk_bullsquid_spit_amount", "0", 0 );	// globs per spit; the damage of one is sk_detenator_spit_plr_dmg
ConVar sk_bullsquid_spit_range( "sk_bullsquid_spit_range", "0", 0 );
ConVar sk_bullsquid_spit_speed( "sk_bullsquid_spit_speed", "0", 0 );	// also limits how far it can lob; sk_detenator_spit_airspeed isn't used
ConVar sk_bullsquid_bullet_dmg_scale( "sk_bullsquid_bullet_dmg_scale", "0", 0 );
ConVar sk_bullsquid_357_dmg_scale( "sk_bullsquid_357_dmg_scale", "0", 0 );
ConVar sk_bullsquid_buckshot_dmg_scale( "sk_bullsquid_buckshot_dmg_scale", "0", 0 );
ConVar sk_bullsquid_turn_rate( "sk_bullsquid_turn_rate", "0", 0 );	// doubled in combat
// Full width of the spray in degrees, sideways and up/down. 0x8000000 (FCVAR_VECTOR_ANGLES) makes the console
// variable turn the degrees into the sine of the half angle.
ConVar sk_bullsquid_spit_cone( "sk_bullsquid_spit_cone", "10 10", 0x8000000 );

int AE_SQUID_MELEE_ATTACK1;								// tail whip
int AE_SQUID_MELEE_ATTACK2;								// bite
int AE_SQUID_RANGE_ATTACK1;								// spit

enum
{
	SCHED_SQUID_BASH = LAST_SHARED_SCHEDULE,
	SCHED_SQUID_ALERT_PATROL,
};

enum
{
	SQUAD_SLOT_EAT = LAST_SHARED_SQUADSLOT,				// never taken
};

#ifdef BMS_WIN32_SERVER
// VC12 orders this helper between SpeakMapmakerInterruptConcept and SquadSlotName.
#define FireSpit Spit
#endif

class CNPC_Bullsquid : public CAI_BehaviorHost<CAI_BlendedNPC>
{
public:
	DECLARE_CLASS( CNPC_Bullsquid, CAI_BehaviorHost<CAI_BlendedNPC> );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual bool PassesDamageFilter( CTakeDamageInfo const& a0 );
	virtual float GetIdealAccel() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual bool ShouldKnowOfVictimsDeath( CBaseEntity* a0 );
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int a0, int a1, int a2 );
	virtual int TranslateSchedule( int a0 );
	virtual bool OnBehaviorChangeStatus( CAI_BehaviorBase* a0, bool a1 );
	virtual void RemoveIgnoredConditions();
	virtual int GetSoundInterests();
	virtual float HearingSensitivity();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
	virtual bool OnObstructionPreSteer( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 );
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual float InnateRange1MinRange();
	virtual float InnateRange1MaxRange();
	virtual void SetTurnActivity();
	virtual bool UpdateTurnGesture();
	virtual bool InnateWeaponLOSCondition( Vector const& a0, Vector const& a1, bool a2 );
	virtual bool CreateBehaviors();
	virtual bool OnInsufficientStopDist( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 );
	void InputAssault( inputdata_t &inputdata );
#ifndef _MSC_VER
	inline
#endif
	void FireSpit( const char *pszModel, const Vector &vecVelocity );

	Vector GetMouthPos()
	{
		Vector vecMouth;
		if ( GetAttachment( "mouth", vecMouth ) )
			return vecMouth;
		return EyePosition();
	}

	bool CanSpit( const Vector &vecTarget, Vector *pvecToss = NULL )
	{
		static Vector mins( -1, -1, -1 );
		static Vector maxs( 1, 1, 1 );

		Vector vecToss = VecCheckThrow( this, GetMouthPos(), vecTarget, sk_bullsquid_spit_speed.GetFloat(), UTIL_ScaleForGravity( sk_detenator_spit_gravity.GetFloat() ), &mins, &maxs );
		if ( pvecToss )
		{
			*pvecToss = vecToss;
		}
		return !vecToss.IsZero();
	}

	DEFINE_CUSTOM_AI;

private:
	CAI_DrowningBehavior	m_DrowningBehavior;	// 0xe58
	CAI_EatBehavior			m_EatBehavior;	// 0xe6c
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0xe88
	int	m_eBullsquidType;	// 0xebc					// 1 = npc_bullsquid_melee
	float	m_flNextForceBash;	// 0xec0				// earliest time it may whip a prop out of its way again
	EHANDLE	m_hBlocker;	// 0xec4
	// sizeof 3784 (0xec8)
};

inline void CNPC_Bullsquid::Spawn()
{
	Precache();

	if ( FClassnameIs( this, "npc_bullsquid_melee" ) )
	{
		m_eBullsquidType = 1;
		// No effect: both are still 0 here, and every new animation sets m_flGroundSpeed again
		m_flGroundSpeed *= 2.0f;
		m_flSpeed *= 2.0f;
	}

	SetModel( "models/xenians/bullsquid.mdl" );

	SetMoveType( MOVETYPE_STEP );
	SetHullType( (Hull_t)13 );
	SetHullSizeNormal();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK2 | bits_CAP_USE_SHOT_REGULATOR | bits_CAP_AIM_GUN );

	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );

	SetBloodColor( BLOOD_COLOR_YELLOW );

	SetHealth( sk_bullsquid_health.GetInt() );
	SetMaxHealth( sk_bullsquid_health.GetInt() );

	// Sees about 113 degrees to each side
	m_flFieldOfView = -0.4f;
	m_HackedGunPos = Vector( 0, 32, 26 );

	// One spit, then 0.75 to 1.5 seconds of rest
	GetShotRegulator()->SetParameters( 1, 1, 0.75f, 1.5f );

	NPCInit();
}

inline void CNPC_Bullsquid::Precache()
{
	// 7 = DETENATOR_SPIT, entity grenade_spit
	UTIL_PrecacheOther( DetenatorIDToClassname( 7 ) );

	PrecacheModel( "models/spitball_large.mdl" );
	PrecacheModel( "models/spitball_small.mdl" );

	PropBreakablePrecacheAll( MAKE_STRING( "models/xenians/bullsquid.mdl" ) );

	PrecacheScriptSound( "npc_bullsquid.Alert" );
	PrecacheScriptSound( "npc_bullsquid.Idle" );
	PrecacheScriptSound( "npc_bullsquid.Die" );
	PrecacheScriptSound( "npc_bullsquid.Pain" );

	BaseClass::Precache();
}

inline Class_T CNPC_Bullsquid::Classify()
{
	return CLASS_ALIEN_PREDATOR;
}

inline bool CNPC_Bullsquid::PassesDamageFilter( CTakeDamageInfo const& a0 )
{
	if ( a0.GetAttacker() == this )
		return false;

	return BaseClass::PassesDamageFilter( a0 );
}

inline float CNPC_Bullsquid::GetIdealAccel() const
{
	return GetIdealSpeed();
}

inline void CNPC_Bullsquid::HandleAnimEvent( animevent_t* pEvent )
{
	int nEvent = pEvent->Event();
	if ( nEvent == AE_SQUID_RANGE_ATTACK1 )
	{
		Vector vecToss;
		if ( GetEnemy() && CanSpit( GetEnemy()->EyePosition(), &vecToss ) )
		{
			float flVelocity = vecToss.NormalizeInPlace();
			CShotManipulator manipulator( vecToss );

			for ( int i = 0; i < sk_bullsquid_spit_amount.GetInt(); i++ )
			{
				// The model name is ignored, grenade_spit picks one of the two at random
				FireSpit( ( i > sk_bullsquid_spit_amount.GetFloat() * 0.25f ) ? "models/spitball_small.mdl" : "models/spitball_large.mdl", manipulator.ApplySpread( sk_bullsquid_spit_cone.GetVector() ) * flVelocity );
			}
		}
	}
	else if ( nEvent == AE_SQUID_MELEE_ATTACK1 )
	{
		CTakeDamageInfo info;
		info.SetAttacker( this );
		info.SetInflictor( this );
		info.SetDamage( sk_bullsquid_whip_dmg.GetFloat() );
		// DMG_CLUB kills any headcrab outright. The whip checks no walls and hurts friends too.
		info.SetDamageType( DMG_SLASH | DMG_CLUB );

		CBaseEntity *pEntity = NULL;
		for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_bullsquid_whip_range.GetFloat() ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
		{
			Vector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();
			vecDir.NormalizeInPlace();

			if ( pEntity->IsPlayer() )
			{
				pEntity->ViewPunch( UTIL_QAngleFromConVar( sk_bullsquid_viewpunch_whip ) );
				pEntity->ApplyAbsVelocityImpulse( vecDir * sk_bullsquid_whip_force.GetFloat() + Vector( 0, 0, 1 ) * sk_bullsquid_whip_force.GetFloat() * 0.4f );
			}

			if ( pEntity != this )
			{
				CalculateMeleeDamageForce( &info, vecDir, GetAbsOrigin(), 1.0f );
				pEntity->TakeDamage( info );
			}
		}
	}
	else if ( nEvent == AE_SQUID_MELEE_ATTACK2 )
	{
		Vector vecMouth;
		if ( GetAttachment( "mouth", vecMouth ) )
		{
			Vector vecEnd;
			Vector vecForward;
			GetVectors( &vecForward, NULL, NULL );

			VectorMA( vecMouth, sk_bullsquid_bite_range.GetFloat(), vecForward, vecEnd );
			CBaseEntity *pHurt = CheckTraceHullAttack( vecMouth, vecEnd, Vector( -20, -20, -20 ), Vector( 20, 20, 20 ), sk_bullsquid_bite_dmg.GetFloat(), DMG_SLASH | DMG_CLUB, 1.0f, true );
			if ( pHurt )
			{
				if ( pHurt->IsPlayer() )
				{
					pHurt->SetGroundEntity( NULL );
					pHurt->ViewPunch( UTIL_QAngleFromConVar( sk_bullsquid_viewpunch_bite ) );
					pHurt->ApplyAbsVelocityImpulse( vecForward * 200 + Vector( 0, 0, 100 ) );
				}
			}
		}
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

#ifndef _MSC_VER
inline
#endif
void CNPC_Bullsquid::FireSpit( const char *pszModel, const Vector &vecVelocity )
{
	Vector vecSrc = GetMouthPos() + Vector( 0, 0, 5 );
	QAngle angAngles = RandomAngle( 0, 360 );
	AngularImpulse angImpulse = RandomAngularImpulse( -720, 720 );

	CBlackMesaBaseDetonator::Create( (BMDetenatorID)7, vecSrc, angAngles, vecVelocity, angImpulse, this );
	GetShotRegulator()->OnFiredWeapon();
}

#ifdef BMS_WIN32_SERVER
#undef FireSpit
#endif

inline int CNPC_Bullsquid::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	CTakeDamageInfo info = a0;

	if ( a0.GetDamageType() & DMG_BULLET )
	{
		if ( a0.GetAmmoType() != GetAmmoDef()->Index( "357" ) )
		{
			if ( a0.GetDamageType() & DMG_BUCKSHOT )
				info.ScaleDamage( sk_bullsquid_buckshot_dmg_scale.GetFloat() );
			else
				info.ScaleDamage( sk_bullsquid_bullet_dmg_scale.GetFloat() );
		}
		else
		{
			info.ScaleDamage( sk_bullsquid_357_dmg_scale.GetFloat() );
		}
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

inline bool CNPC_Bullsquid::ShouldKnowOfVictimsDeath( CBaseEntity* a0 )
{
	return IRelationType( a0 ) == D_HT;
}

inline int CNPC_Bullsquid::SelectSchedule()
{
	BehaviorSelectSchedule();

	return BaseClass::SelectSchedule();
}

inline int CNPC_Bullsquid::SelectFailSchedule( int a0, int a1, int a2 )
{
	if ( m_hBlocker && IsPathTaskFailure( (AI_TaskFailureCode_t)a2 ) )
	{
		// A physics prop blocks the path: whip it away
		if ( ( GetAbsOrigin() - m_hBlocker->GetAbsOrigin() ).Length() < sk_bullsquid_whip_range.GetFloat() )
			return SCHED_SQUID_BASH;
	}

	if ( GetEnemy() )
	if ( a0 == SCHED_ESTABLISH_LINE_OF_FIRE )
	{
		if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			return SCHED_MELEE_ATTACK1;

		if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) )
			return SCHED_MELEE_ATTACK2;

		return SCHED_SQUID_ALERT_PATROL;
	}

	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

inline int CNPC_Bullsquid::TranslateSchedule( int a0 )
{
	switch ( a0 )
	{
	case SCHED_ALERT_STAND:
		return SCHED_SQUID_ALERT_PATROL;

	case SCHED_CHASE_ENEMY_FAILED:
		return SCHED_ESTABLISH_LINE_OF_FIRE;

	case SCHED_IDLE_STAND:
		return SCHED_PATROL_WALK;
	}

	return BaseClass::TranslateSchedule( a0 );
}

inline bool CNPC_Bullsquid::OnBehaviorChangeStatus( CAI_BehaviorBase* a0, bool a1 )
{
	if ( dynamic_cast<CAI_DrowningBehavior *>( a0 ) )
		return true;
	return false;
}

inline void CNPC_Bullsquid::RemoveIgnoredConditions()
{
	if ( m_NPCState == NPC_STATE_COMBAT )
	{
		// Small hits don't interrupt what it is doing in a fight
		ClearCondition( COND_LIGHT_DAMAGE );
	}

	BaseClass::RemoveIgnoredConditions();
}

inline int CNPC_Bullsquid::GetSoundInterests()
{
	// These are smells, which CAI_EatBehavior follows to food
	return BaseClass::GetSoundInterests() | SOUND_CARCASS | SOUND_MEAT | SOUND_GARBAGE;
}

inline float CNPC_Bullsquid::HearingSensitivity()
{
	// Hears everything from twice as far as other NPCs
	return 2.0f;
}

inline void CNPC_Bullsquid::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_bullsquid.Die" );
}

inline void CNPC_Bullsquid::AlertSound()
{
	EmitSound( "npc_bullsquid.Alert" );
}

inline void CNPC_Bullsquid::IdleSound()
{
	EmitSound( "npc_bullsquid.Idle" );
}

inline void CNPC_Bullsquid::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_bullsquid.Pain" );
}

inline float CNPC_Bullsquid::MaxYawSpeed()
{
	return sk_bullsquid_turn_rate.GetFloat() * ( m_NPCState == NPC_STATE_COMBAT ? 2.0f : 1.0f );
}

inline bool CNPC_Bullsquid::OnObstructionPreSteer( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 )
{
	if ( a0->directTrace.pObstruction )
	{
		CPhysicsProp *pProp = dynamic_cast<CPhysicsProp *>( a0->directTrace.pObstruction );
		if ( pProp )
		{
			m_hBlocker = pProp->GetRefEHandle();
		}
	}

	return BaseClass::OnObstructionPreSteer( a0, a1, a2 );
}

// a0 = dot to the enemy (0.45 is about 63 degrees off), a1 = distance. Headcrabs are never spat at.
inline int CNPC_Bullsquid::RangeAttack1Conditions( float a0, float a1 )
{
#ifdef _MSC_VER
	if ( GetEnemy() && GetEnemy()->Classify() == CLASS_ALIEN_PREY )
		return COND_NONE;

	if ( a0 < 0.45 )
		return COND_NOT_FACING_ATTACK;

	if ( a1 < InnateRange1MinRange() )
		return COND_NONE;

	if ( a1 > InnateRange1MaxRange() )
		return COND_TOO_FAR_TO_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
#else
	int iCond = COND_NONE;
	if ( !GetEnemy() || GetEnemy()->Classify() != CLASS_ALIEN_PREY )
	{
		if ( a0 < 0.45 )
			return COND_NOT_FACING_ATTACK;

		if ( a1 < InnateRange1MinRange() )
			return COND_NONE;

		iCond = ( a1 > InnateRange1MaxRange() ) ? COND_TOO_FAR_TO_ATTACK : COND_CAN_RANGE_ATTACK1;
	}

	return iCond;
#endif
}

// The whip is offered on one check in three, so the bite gets its turn. Within half the range the squid needn't
// face the enemy, beyond that within about 45 degrees.
inline int CNPC_Bullsquid::MeleeAttack1Conditions( float a0, float a1 )
{
	if ( GetEnemy() && GetEnemy()->Classify() == CLASS_ALIEN_PREY )
		return COND_NONE;

	if ( RandomInt( 0, 2 ) == 0 )
	{
		if ( a1 > sk_bullsquid_whip_range.GetFloat() * 0.5f )
		{
			if ( a1 > sk_bullsquid_whip_range.GetFloat() )
				return COND_NONE;

			if ( a0 < 0.7 )
				return COND_NONE;
		}

		return COND_CAN_MELEE_ATTACK1;
	}

	return COND_NONE;
}

inline int CNPC_Bullsquid::MeleeAttack2Conditions( float a0, float a1 )
{
#ifdef _MSC_VER
	if ( !( a1 > sk_bullsquid_bite_range.GetFloat() ) && !( a0 < 0.3 ) )
		return COND_CAN_MELEE_ATTACK2;

	return COND_NONE;
#else
	if ( a1 > sk_bullsquid_bite_range.GetFloat() )
		return COND_NONE;

	if ( a0 < 0.3 )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK2;
#endif
}

inline float CNPC_Bullsquid::InnateRange1MinRange()
{
	if ( m_eBullsquidType == 1 )
		return 1;

	return sk_bullsquid_whip_range.GetFloat();
}

inline float CNPC_Bullsquid::InnateRange1MaxRange()
{
	// A spit range of 1 to 5 units, which in practice means never
	if ( m_eBullsquidType == 1 )
		return 5.0f;

	return sk_bullsquid_spit_range.GetFloat();
}

inline void CNPC_Bullsquid::SetTurnActivity()
{
}

inline bool CNPC_Bullsquid::UpdateTurnGesture()
{
	if ( GetMotor()->DeltaIdealYaw() < 0 )
	{
		int iLayer = AddGesture( ACT_TURN_RIGHT );
		SetLayerPlaybackRate( iLayer, GetMotor()->GetYawSpeed() * 0.04f );
		SetLayerWeight( iLayer, clamp( GetMotor()->DeltaIdealYaw() / 15.0f, 0.0f, 1.0f ) );
		RemoveGesture( ACT_TURN_LEFT );
		return true;
	}

	if ( GetMotor()->DeltaIdealYaw() > 0 )
	{
		int iLayer = AddGesture( ACT_TURN_LEFT );
		SetLayerPlaybackRate( iLayer, GetMotor()->GetYawSpeed() * 0.04f );
		SetLayerWeight( iLayer, clamp( GetMotor()->DeltaIdealYaw() / 15.0f, 0.0f, 1.0f ) );
		RemoveGesture( ACT_TURN_RIGHT );
		return true;
	}

	RemoveGesture( ACT_TURN_LEFT );
	RemoveGesture( ACT_TURN_RIGHT );
	return true;
}

// It may only spit if the throw arc reaches the target. A loose prop of up to 100 kg between it and the enemy,
// within whip range, gets whipped away first.
inline bool CNPC_Bullsquid::InnateWeaponLOSCondition( Vector const& ownerPos, Vector const& targetPos, bool bSetConditions )
{
	if ( !IsCurSchedule( SCHED_SQUID_BASH ) )
	{
		// Something in the way of the whip?
		Vector vecStart = ownerPos + GetViewOffset();
		Vector vecDir = targetPos - vecStart;
		VectorNormalize( vecDir );

		trace_t tr;
		UTIL_TraceHull( vecStart, vecStart + vecDir * sk_bullsquid_whip_range.GetFloat(), Vector( -2, -2, -2 ), Vector( 2, 2, 2 ), MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

		if ( tr.DidHitNonWorldEntity() && tr.m_pEnt != GetEnemy() )
		{
			if ( !bSetConditions )
				return false;

			if ( IsInterruptable() && gpGlobals->curtime > m_flNextForceBash && tr.m_pEnt )
			{
				CPhysicsProp *pProp = dynamic_cast<CPhysicsProp *>( tr.m_pEnt );
				if ( pProp )
				{
					IPhysicsObject *pPhysics = pProp->VPhysicsGetObject();
					if ( pPhysics->GetMass() <= 100.0f && pPhysics->IsMoveable() )
					{
						m_flNextForceBash = gpGlobals->curtime + 0.25f;
						SetSchedule( SCHED_SQUID_BASH );
					}
				}
			}

			SetCondition( COND_WEAPON_SIGHT_OCCLUDED );
			SetEnemyOccluder( tr.m_pEnt );
			return false;
		}
	}

	if ( CanSpit( targetPos ) )
	{
		return BaseClass::InnateWeaponLOSCondition( ownerPos, targetPos, bSetConditions );
	}
	else if ( bSetConditions )
	{
		SetCondition( COND_WEAPON_SIGHT_OCCLUDED );
	}

	return false;
}

inline bool CNPC_Bullsquid::CreateBehaviors()
{
	AddBehavior( &m_DrowningBehavior );
	AddBehavior( &m_EatBehavior );
	AddBehavior( &m_AssaultBehavior );

	return BaseClass::CreateBehaviors();
}

inline bool CNPC_Bullsquid::OnInsufficientStopDist( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 )
{
	if ( a0->directTrace.fStatus == AIMR_BLOCKED_ENTITY && a0->directTrace.pObstruction )
	{
		CPhysicsProp *pProp = dynamic_cast<CPhysicsProp *>( a0->directTrace.pObstruction );
		if ( pProp )
		{
			m_hBlocker = pProp->GetRefEHandle();
		}
	}

	return false;
}

inline void CNPC_Bullsquid::InputAssault( inputdata_t &inputdata )
{
	m_AssaultBehavior.SetParameters( AllocPooledString( inputdata.value.String() ), CUE_DONT_WAIT, RALLY_POINT_SELECT_DEFAULT );
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_bullsquid, CNPC_Bullsquid )

	DECLARE_SQUADSLOT( SQUAD_SLOT_EAT )

	DECLARE_ANIMEVENT( AE_SQUID_MELEE_ATTACK1 )
	DECLARE_ANIMEVENT( AE_SQUID_MELEE_ATTACK2 )
	DECLARE_ANIMEVENT( AE_SQUID_RANGE_ATTACK1 )

	DEFINE_SCHEDULE
	(
		SCHED_SQUID_BASH,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_MELEE_ATTACK1			0"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SQUID_ALERT_PATROL,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_COMBAT_FACE"
		"		TASK_SET_ROUTE_SEARCH_TIME		5"
		"		TASK_GET_PATH_TO_RANDOM_NODE	200"
		"		TASK_FACE_PATH					0"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"	Interrupts"
		"		COND_CAN_RANGE_ATTACK1 "
		"		COND_CAN_RANGE_ATTACK2 "
		"		COND_CAN_MELEE_ATTACK1 "
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_GIVE_WAY"
		"		COND_NEW_ENEMY"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_DANGER"
		"		COND_HEAR_PLAYER"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
	)

AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Bullsquid )	// base CAI_BaseNPC
	DEFINE_FIELD( m_flNextForceBash, FIELD_FLOAT ),	// +0xec0
	DEFINE_FIELD( m_hBlocker, FIELD_EHANDLE ),	// +0xec4
	DEFINE_FIELD( m_eBullsquidType, FIELD_INTEGER ),	// +0xebc
	DEFINE_INPUTFUNC( FIELD_STRING, "Assault", InputAssault ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_bullsquid, CNPC_Bullsquid );	// sizeof 3784

LINK_ENTITY_TO_CLASS( npc_bullsquid_melee, CNPC_Bullsquid );	// sizeof 3784



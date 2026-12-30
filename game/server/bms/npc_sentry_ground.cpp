//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_sentry_ground, a turret on a tripod. Shooting and scanning are in ai_basesentry.cpp.
//			The use key picks it up, switches it on and hacks it: it then also attacks soldiers, but gets a limited
//			amount of ammo (sk_max_sentry) that is never refilled. It stops working while it lies on its side.
//			Shipped values (skill.cfg): health 40, turns 35 degrees per second, 50 shots after hacking.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_basesentry.h"
#include "player_pickup.h"
#include "phys_controller.h"
#include "Sprite.h"
#include "beam_shared.h"
#include "ammodef.h"
#include "particle_parse.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SENTRY_GROUND_MODEL		"models/NPCs/sentry_ground.mdl"
#define SENTRY_LASER_SPRITE		"sprites/turret_laserbeam.vmt"
#define SENTRY_GLOW_SPRITE		"sprites/glow1.vmt"

ConVar sk_sentry_ground_health( "sk_sentry_ground_health", "0", 0 );
ConVar sk_sentry_ground_motorspeed( "sk_sentry_ground_motorspeed", "0", 0 );

//=========================================================
// conditions
//=========================================================
enum
{
	COND_SENTRY_KNOCKED_OVER = LAST_SHARED_CONDITION,	// tilted more than 60 degrees
	COND_SENTRY_OUT_OF_AMMO,
	COND_SENTRY_UPRIGHT,
};

//=========================================================
// schedules
//=========================================================
enum
{
	SCHED_SENTRY_KNOCKED_OVER = CAI_BaseSentry::NEXT_SCHEDULE,
	SCHED_SENTRY_KNOCKED_OVER_WAIT,
};

class CNPC_Sentry_Ground : public CAI_BaseSentry, public CDefaultPlayerPickupVPhysics
{
public:
	DECLARE_CLASS( CNPC_Sentry_Ground, CAI_BaseSentry );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();
	DEFINE_CUSTOM_AI;

	CNPC_Sentry_Ground()
	{
		m_bHackedByPlayer = false;
	}

	virtual void Spawn();
	virtual void Precache();
	virtual int ObjectCaps();
	virtual Class_T Classify();
	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual void UpdateOnRemove();
	virtual void StopLoopingSounds();
	virtual bool CreateVPhysics();
	virtual bool CanBecomeRagdoll() { return false; }
	virtual void DoMuzzleFlash();
	virtual void RunAI();
	virtual void GatherConditions();
	virtual int SelectSchedule();
	virtual void StartTask( const Task_t *pTask );
	virtual void BuildScheduleTestBits();
	virtual void DeathSound( const CTakeDamageInfo &info );
	virtual void AimGun( float flInterval );
#ifdef _MSC_VER
	void UpdateBeam();
#endif
	virtual void DeploySound();
	virtual void RetractSound();
	virtual void MotorSound();
	virtual void MotorStopSound();
	virtual void PingSound();
	virtual void ShootSound();
	virtual float GetMotorSpeed();

	// IPlayerPickupVPhysics
	virtual bool HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer ) { return true; }
	virtual void OnPhysGunDrop( CBasePlayer *pPhysGunUser, PhysGunDrop_t Reason );

private:
	void CreateBeam();
	// Holds the sentry upright for 3 seconds, after spawning and when the player puts it down.
	void KeepUpright()
	{
		if ( !m_hKeepUpright )
		{
			m_hKeepUpright = CreateKeepUpright( GetAbsOrigin(), vec3_angle, this, 45.0f, true );
			if ( m_hKeepUpright )
			{
				g_EventQueue.AddEvent( m_hKeepUpright, "Kill", variant_t(), 3.0f, this, this );
			}
		}
	}
	bool IsHacked() const { return m_bHackedByPlayer; }
	bool IsOutOfAmmo()
	{
		// Never true before it is hacked: then it has endless ammo.
		return IsHacked() && GetAmmoCount( m_iAmmoType ) <= 0;
	}
	bool IsUpright()
	{
		Vector vecUp;
		GetVectors( NULL, NULL, &vecUp );
		return !( DotProduct( vecUp, Vector( 0, 0, 1 ) ) < 0.5f );
	}
	// Skins: 0 normal, 1 hacked, 2 out of ammo, 3 dead or knocked over.
	int GetDesiredSkin()
	{
		if ( !IsAlive() || !IsUpright() )
			return 3;

		if ( !IsOutOfAmmo() )
			return IsHacked() ? 1 : 0;

		return 2;
	}

	bool			m_bHackedByPlayer;
	EHANDLE			m_hKeepUpright;
	CHandle<CSprite>	m_hBeamEnd;
	CHandle<CBeam>	m_hBeam;
	CHandle<CSprite>	m_hBeamGlow;
};

LINK_ENTITY_TO_CLASS( npc_sentry_ground, CNPC_Sentry_Ground );

BEGIN_DATADESC( CNPC_Sentry_Ground )
	DEFINE_FIELD( m_bHackedByPlayer, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hKeepUpright, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hBeam, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hBeamEnd, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hBeamGlow, FIELD_EHANDLE ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CNPC_Sentry_Ground, DT_NPC_Sentry_Ground )
END_SEND_TABLE()

AI_BEGIN_CUSTOM_NPC( npc_sentry_ground, CNPC_Sentry_Ground )

	DECLARE_CONDITION( COND_SENTRY_OUT_OF_AMMO )
	DECLARE_CONDITION( COND_SENTRY_UPRIGHT )
	DECLARE_CONDITION( COND_SENTRY_KNOCKED_OVER )

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_KNOCKED_OVER,

		"	Tasks"
		"		TASK_SENTRY_RESET		0"
		"		TASK_SENTRY_RETRACT		0"
		"		TASK_SET_SCHEDULE		SCHEDULE:SCHED_SENTRY_KNOCKED_OVER_WAIT"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_KNOCKED_OVER_WAIT,

		"	Tasks"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_SENTRY_CLOSED_IDLE"
		"		TASK_WAIT_INDEFINITE	0"
		"	Interrupts"
		"		COND_SENTRY_UPRIGHT"
	)

AI_END_CUSTOM_NPC()

//-----------------------------------------------------------------------------
bool CNPC_Sentry_Ground::CreateVPhysics()
{
	return VPhysicsInitNormal( SOLID_VPHYSICS, GetSolidFlags(), false ) != NULL;
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::DoMuzzleFlash()
{
	GetBaseAnimating()->DoMuzzleFlash();
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::Precache()
{
	PrecacheMaterial( SENTRY_LASER_SPRITE );
	PrecacheModel( SENTRY_GROUND_MODEL );

	PrecacheScriptSound( "npc_sentry_ground.Deploy" );
	PrecacheScriptSound( "npc_sentry_ground.Die" );
	PrecacheScriptSound( "npc_sentry_ground.MotorLoop" );
	PrecacheScriptSound( "npc_sentry_ground.MotorStop" );
	PrecacheScriptSound( "npc_sentry_ground.Ping" );
	PrecacheScriptSound( "npc_sentry_ground.Shoot" );
	PrecacheScriptSound( "npc_sentry_ground.Retract" );

	PrecacheParticleSystem( "npc_sentry_ground_muzzleflash" );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
#ifdef _MSC_VER
void CNPC_Sentry_Ground::UpdateBeam()
{
	if ( m_hBeamEnd )
	{
		m_hBeamEnd->SetAbsOrigin( GetTargetPos( m_iTargetingLaser ) );
		m_hBeam->RelinkBeam();
	}
}

void CNPC_Sentry_Ground::AimGun( float flInterval )
{
	BaseClass::AimGun( flInterval );

	UpdateBeam();
}
#else
void CNPC_Sentry_Ground::AimGun( float flInterval )
{
	BaseClass::AimGun( flInterval );

	if ( m_hBeamEnd )
	{
		m_hBeamEnd->SetAbsOrigin( GetTargetPos( m_iTargetingLaser ) );
		m_hBeam->RelinkBeam();
	}
}
#endif

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();

	if ( !IsCurSchedule( SCHED_SENTRY_KNOCKED_OVER ) && !IsCurSchedule( SCHED_SENTRY_KNOCKED_OVER_WAIT ) )
	{
		SetCustomInterruptCondition( COND_SENTRY_KNOCKED_OVER );
		SetCustomInterruptCondition( COND_SENTRY_OUT_OF_AMMO );
	}
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::UpdateOnRemove()
{
	UTIL_Remove( m_hKeepUpright );
	UTIL_Remove( m_hBeamGlow );
	UTIL_Remove( m_hBeam );
	UTIL_Remove( m_hBeamEnd );

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::StopLoopingSounds()
{
	StopSound( "npc_sentry_ground.MotorLoop" );
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sentry_ground.Die" );
}

void CNPC_Sentry_Ground::DeploySound()
{
	EmitSound( "npc_sentry_ground.Deploy" );
}

void CNPC_Sentry_Ground::RetractSound()
{
	EmitSound( "npc_sentry_ground.Retract" );
}

void CNPC_Sentry_Ground::MotorSound()
{
	EmitSound( "npc_sentry_ground.MotorLoop" );
}

void CNPC_Sentry_Ground::MotorStopSound()
{
	EmitSound( "npc_sentry_ground.MotorStop" );
}

void CNPC_Sentry_Ground::PingSound()
{
	EmitSound( "npc_sentry_ground.Ping" );
}

void CNPC_Sentry_Ground::ShootSound()
{
	EmitSound( "npc_sentry_ground.Shoot" );
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );

	UTIL_Remove( m_hBeam );
	UTIL_Remove( m_hBeamEnd );
	UTIL_Remove( m_hBeamGlow );
}

//-----------------------------------------------------------------------------
int CNPC_Sentry_Ground::SelectSchedule()
{
	if ( HasCondition( COND_SENTRY_KNOCKED_OVER ) || HasCondition( COND_SENTRY_OUT_OF_AMMO ) )
	{
		if ( IsClosed() )
			return SCHED_SENTRY_KNOCKED_OVER_WAIT;

		return SCHED_SENTRY_KNOCKED_OVER;
	}

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
float CNPC_Sentry_Ground::GetMotorSpeed()
{
	// Turns twice as fast while it has a target.
	if ( IsCurSchedule( SCHED_SENTRY_TARGET ) )
		return sk_sentry_ground_motorspeed.GetFloat() * 2;

	return sk_sentry_ground_motorspeed.GetFloat();
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = ToBasePlayer( pActivator );
	if ( pPlayer )
	{
		pPlayer->PickupObject( this, false );

		if ( !IsDeployed() )
		{
			AcceptInput( "Deploy", this, this, variant_t(), 0 );
		}

		AddContext( "hackedby:player" );
		// Its feelings about the player don't change here: machines hate the player by default (bm_relationships.inc).
		AddClassRelationship( CLASS_HUMAN_MILITARY, D_HT, 0 );

		if ( !m_bHackedByPlayer )
		{
			m_bHackedByPlayer = true;
			// One round per shot of two bullets. Only filled the first time.
			SetAmmoCount( GetAmmoDef()->MaxCarry( m_iAmmoType ), m_iAmmoType );
		}
	}
}

//-----------------------------------------------------------------------------
// Damage switches a retired sentry on.
int CNPC_Sentry_Ground::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( !IsDeployed() )
	{
		AcceptInput( "Deploy", this, this, variant_t(), 0 );
	}

	VPhysicsTakeDamage( info );

	return CBaseCombatCharacter::OnTakeDamage( info );
}

//-----------------------------------------------------------------------------
// Other NPCs ignore it while it is knocked over or out of ammo.
Class_T CNPC_Sentry_Ground::Classify()
{
	if ( IsUpright() && !IsOutOfAmmo() )
		return BaseClass::Classify();

	return CLASS_NONE;
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::GatherConditions()
{
	ClearCondition( COND_SENTRY_KNOCKED_OVER );
	ClearCondition( COND_SENTRY_UPRIGHT );
	ClearCondition( COND_SENTRY_OUT_OF_AMMO );

	Vector vecUp;
	GetVectors( NULL, NULL, &vecUp );
#ifdef _MSC_VER
	if ( DotProduct( vecUp, Vector( 0, 0, 1 ) ) < 0.5f )
#else
	if ( vecUp.z < 0.5f )
#endif
	{
		SetCondition( COND_SENTRY_KNOCKED_OVER );
	}
	else
	{
		SetCondition( COND_SENTRY_UPRIGHT );
	}

#ifdef _MSC_VER
	if ( m_bHackedByPlayer && GetAmmoCount( m_iAmmoType ) <= 0 )
#else
	if ( IsOutOfAmmo() )
#endif
	{
		SetCondition( COND_SENTRY_OUT_OF_AMMO );
	}

	BaseClass::GatherConditions();
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::OnPhysGunDrop( CBasePlayer *pPhysGunUser, PhysGunDrop_t Reason )
{
	if ( Reason == DROPPED_BY_PLAYER )
	{
		KeepUpright();
	}
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::RunAI()
{
	BaseClass::RunAI();

	m_nSkin = GetDesiredSkin();
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_SENTRY_SCAN:
	case TASK_SENTRY_TARGET:
		if ( m_hBeamGlow )
			m_hBeamGlow->SetBrightness( 255, 0.2f );
		if ( m_hBeam )
			m_hBeam->SetBrightness( 255 );
		if ( m_hBeamEnd )
			m_hBeamEnd->SetBrightness( 255 );
		break;

	case TASK_DIE:
	case TASK_WAIT_INDEFINITE:
	case TASK_SENTRY_RETRACT:
		if ( m_hBeamGlow )
			m_hBeamGlow->SetBrightness( 0, 1.0f );
		if ( m_hBeam )
			m_hBeam->SetBrightness( 0 );
		if ( m_hBeamEnd )
			m_hBeamEnd->SetBrightness( 0 );
		break;
	}

	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::CreateBeam()
{
	if ( !m_hBeamGlow )
	{
		m_hBeamGlow = CSprite::SpriteCreate( SENTRY_GLOW_SPRITE, vec3_origin, false );
		if ( m_hBeamGlow )
		{
			m_hBeamGlow->SetAttachment( this, m_iTargetingLaser );
			m_hBeamGlow->SetScale( 0.2f );
			m_hBeamGlow->SetTransparency( kRenderWorldGlow, 255, 32, 0, 255, kRenderFxNoDissipation );
		}
	}

	if ( m_hBeam || m_hBeamEnd )
		return;

	m_hBeam = CBeam::BeamCreate( SENTRY_LASER_SPRITE, 1.0f );
	m_hBeamEnd = CSprite::SpriteCreate( SENTRY_GLOW_SPRITE, vec3_origin, false );

	if ( m_hBeam && m_hBeamEnd )
	{
		m_hBeamEnd->SetBrightness( 0 );
		m_hBeamEnd->SetScale( 0.25f );
		m_hBeamEnd->SetTransparency( kRenderWorldGlow, 255, 32, 0, 255, kRenderFxNoDissipation );

		m_hBeam->SetBrightness( 0 );
		m_hBeam->EntsInit( this, m_hBeamEnd );
		m_hBeam->SetStartAttachment( m_iTargetingLaser );
		return;
	}

	UTIL_Remove( m_hBeam );
	UTIL_Remove( m_hBeamEnd );
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ground::Spawn()
{
	Precache();
	SetModel( SENTRY_GROUND_MODEL );
	SetMoveType( MOVETYPE_VPHYSICS );

	BaseClass::Spawn();

	KeepUpright();

	CreateBeam();

	SetBloodColor( DONT_BLEED );
	m_iHealth = sk_sentry_ground_health.GetInt();
	SetMaxHealth( sk_sentry_ground_health.GetInt() );
	m_takedamage = DAMAGE_YES;
}

//-----------------------------------------------------------------------------
int CNPC_Sentry_Ground::ObjectCaps()
{
	return BaseClass::ObjectCaps() | FCAP_IMPULSE_USE;
}

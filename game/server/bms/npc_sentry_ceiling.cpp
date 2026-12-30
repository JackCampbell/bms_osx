//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_sentry_ceiling, a turret with a laser sight and a red alarm light. Shooting and scanning are in
//			ai_basesentry.cpp. It can't be hacked and never runs out of ammo.
//			Shipped values (skill.cfg): health 50, turns 35 degrees per second, scans at a pitch of 22.5 degrees.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_basesentry.h"
#include "Sprite.h"
#include "beam_shared.h"
#include "te_effect_dispatch.h"
#include "particleemitterhelper.h"
#include "newlights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SENTRY_CEILING_MODEL	"models/NPCs/sentry_ceiling.mdl"
#define SENTRY_LASER_SPRITE		"sprites/turret_laserbeam.vmt"
#define SENTRY_GLOW_SPRITE		"sprites/glow1.vmt"

ConVar sk_sentry_ceiling_health( "sk_sentry_ceiling_health", "0", 0 );
ConVar sk_sentry_ceiling_motorspeed( "sk_sentry_ceiling_motorspeed", "0", 0 );
ConVar sk_sentry_ceiling_scan_pitch( "sk_sentry_ceiling_scan_pitch", "22.5", 0 );

ConVar sk_sentry_light_enable( "sk_sentry_light_enable", "1", FCVAR_CHEAT, " " );	// nothing reads this
#if defined( BMS_SCOUT_SENTRY_CEILING ) || defined( BMS_WIN32_SERVER )
ConVar sk_sentry_light_color( "sk_sentry_light_color", "196 24 0 255", FCVAR_CHEAT, "" );
#else
ConVar sk_sentry_light_color( "sk_sentry_light_color", "196 24 0 255", FCVAR_CHEAT );
#endif
// The alarm light's settings are only read when the sentry spawns.
ConVar sk_sentry_light_intensity( "sk_sentry_light_intensity", "5000", FCVAR_CHEAT, " " );
ConVar sk_sentry_light_rad( "sk_sentry_light_rad", "512", FCVAR_CHEAT, " " );
ConVar sk_sentry_light_style( "sk_sentry_light_style", "0", FCVAR_CHEAT, " " );
ConVar sk_sentry_light_outer_angle( "sk_sentry_light_outer_angle", "50", FCVAR_CHEAT, " " );
ConVar sk_sentry_light_inner_angle( "sk_sentry_light_inner_angle", "40", FCVAR_CHEAT, " " );

static int ACT_SENTRY_DIE;

class CNPC_Sentry_Ceiling : public CAI_BaseSentry
{
public:
	DECLARE_CLASS( CNPC_Sentry_Ceiling, CAI_BaseSentry );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

	CNPC_Sentry_Ceiling() : m_MuzzleParticle( "npc_sentry_ceiling_muzzleflash" )
	{
		m_hLight = NULL;
	}

	virtual void Spawn();
	virtual void Precache();
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void UpdateOnRemove();
	virtual void StopLoopingSounds();
	virtual bool CreateVPhysics();
	virtual Activity GetDeathActivity();
	virtual void DoMuzzleFlash();
	virtual void StartTask( const Task_t *pTask );
	virtual void DeathSound( const CTakeDamageInfo &info );
	virtual void AimGun( float flInterval );
	virtual void DeploySound();
	virtual void RetractSound();
	virtual void MotorSound();
	virtual void MotorStopSound();
	virtual void PingSound();
	virtual void ShootSound();
	virtual float GetMotorSpeed();
	virtual float GetScanPitch();

private:
	void CreateBeam();
#ifndef _MSC_VER
	inline
#endif
	void UpdateBeam();

	CHandle<CBeam>	m_hBeam;
	CHandle<CSprite>	m_hBeamEnd;
	CHandle<CSprite>	m_hBeamGlow;
	CHandle<CNewLightSpot>	m_hLight;
	CParticleEmitterHelper	m_MuzzleParticle;
};

#define SENTRY_CEILING_AI() \
	AI_BEGIN_CUSTOM_NPC( npc_sentry_ceiling, CNPC_Sentry_Ceiling ) \
		DECLARE_ACTIVITY( ACT_SENTRY_DIE ) \
	AI_END_CUSTOM_NPC()

// Both servers construct the AI ID spaces before the data map and factory.
#if defined( BMS_SCOUT_SENTRY_CEILING ) || defined( BMS_WIN32_SERVER )
SENTRY_CEILING_AI()
#endif

BEGIN_DATADESC( CNPC_Sentry_Ceiling )
	DEFINE_FIELD( m_hLight, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hBeam, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hBeamEnd, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hBeamGlow, FIELD_EHANDLE ),
	DEFINE_EMBEDDED( m_MuzzleParticle ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_sentry_ceiling, CNPC_Sentry_Ceiling );

#if !defined( BMS_SCOUT_SENTRY_CEILING ) && !defined( BMS_WIN32_SERVER )
SENTRY_CEILING_AI()
#endif

//-----------------------------------------------------------------------------
inline Activity CNPC_Sentry_Ceiling::GetDeathActivity()
{
	return (Activity)ACT_SENTRY_DIE;
}

//-----------------------------------------------------------------------------
inline float CNPC_Sentry_Ceiling::GetScanPitch()
{
	return sk_sentry_ceiling_scan_pitch.GetFloat();
}

//-----------------------------------------------------------------------------
inline bool CNPC_Sentry_Ceiling::CreateVPhysics()
{
	return VPhysicsInitShadow( false, false ) != NULL;
}

//-----------------------------------------------------------------------------
inline void CNPC_Sentry_Ceiling::Precache()
{
	PrecacheMaterial( SENTRY_LASER_SPRITE );
	PrecacheModel( SENTRY_CEILING_MODEL );

	PrecacheScriptSound( "npc_sentry_ceiling.Deploy" );
	PrecacheScriptSound( "npc_sentry_ceiling.MotorLoop" );
	PrecacheScriptSound( "npc_sentry_ceiling.MotorStop" );
	PrecacheScriptSound( "npc_sentry_ceiling.Ping" );
	PrecacheScriptSound( "npc_sentry_ceiling.Retract" );
	PrecacheScriptSound( "npc_sentry_ceiling.Shoot" );

	m_MuzzleParticle.Precache();

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
inline void CNPC_Sentry_Ceiling::UpdateOnRemove()
{
	UTIL_Remove( m_hLight );
	UTIL_Remove( m_hBeam );
	UTIL_Remove( m_hBeamEnd );

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
inline void CNPC_Sentry_Ceiling::StopLoopingSounds()
{
	StopSound( "npc_sentry_ceiling.MotorLoop" );
}

//-----------------------------------------------------------------------------
inline void CNPC_Sentry_Ceiling::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sentry_ceiling.Die" );
}

inline void CNPC_Sentry_Ceiling::DeploySound()
{
	EmitSound( "npc_sentry_ceiling.Deploy" );
}

inline void CNPC_Sentry_Ceiling::RetractSound()
{
	EmitSound( "npc_sentry_ceiling.Retract" );
}

inline void CNPC_Sentry_Ceiling::MotorSound()
{
	EmitSound( "npc_sentry_ceiling.MotorLoop" );
}

inline void CNPC_Sentry_Ceiling::MotorStopSound()
{
	EmitSound( "npc_sentry_ceiling.MotorStop" );
}

inline void CNPC_Sentry_Ceiling::PingSound()
{
	EmitSound( "npc_sentry_ceiling.Ping" );
}

inline void CNPC_Sentry_Ceiling::ShootSound()
{
	EmitSound( "npc_sentry_ceiling.Shoot" );
}

//-----------------------------------------------------------------------------
inline void CNPC_Sentry_Ceiling::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );

	UTIL_Remove( m_hBeam );
	UTIL_Remove( m_hBeamEnd );
	UTIL_Remove( m_hBeamGlow );
}

//-----------------------------------------------------------------------------
inline float CNPC_Sentry_Ceiling::GetMotorSpeed()
{
	// Turns twice as fast while it has a target.
	if ( IsCurSchedule( SCHED_SENTRY_TARGET ) )
		return sk_sentry_ceiling_motorspeed.GetFloat() * 2;

	return sk_sentry_ceiling_motorspeed.GetFloat();
}

//-----------------------------------------------------------------------------
inline void CNPC_Sentry_Ceiling::DoMuzzleFlash()
{
	m_MuzzleParticle.TurnOn();
	m_MuzzleParticle.TurnOff( 0.2f );

	CEffectData data;
	if ( GetAttachment( LookupAttachment( "eject" ), data.m_vOrigin, data.m_vAngles ) )
	{
		DispatchEffect( "ShellEject", data );
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Sentry_Ceiling::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_SENTRY_DEPLOY:
		if ( m_hLight )
		{
			inputdata_t inputdata;
			m_hLight->InputTurnOn( inputdata );
		}
		break;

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
		if ( m_hLight )
		{
			inputdata_t inputdata;
			m_hLight->InputTurnOff( inputdata );
		}
		if ( m_hBeamGlow )
			m_hBeamGlow->SetBrightness( 0, 0.2f );
		if ( m_hBeam )
			m_hBeam->SetBrightness( 0 );
		if ( m_hBeamEnd )
			m_hBeamEnd->SetBrightness( 0 );
		break;
	}

	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
inline void CNPC_Sentry_Ceiling::CreateBeam()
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
inline void CNPC_Sentry_Ceiling::AimGun( float flInterval )
{
	BaseClass::AimGun( flInterval );

	UpdateBeam();
}

//-----------------------------------------------------------------------------
void CNPC_Sentry_Ceiling::UpdateBeam()
{
	CreateBeam();

	if ( m_hBeamEnd )
	{
		m_hBeamEnd->SetAbsOrigin( GetTargetPos( m_iTargetingLaser ) );
		m_hBeam->RelinkBeam();
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Sentry_Ceiling::Spawn()
{
	Precache();

	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
	SetModel( SENTRY_CEILING_MODEL );
	SetMoveType( MOVETYPE_PUSH );
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	CapabilitiesAdd( bits_CAP_MOVE_FLY );

	BaseClass::Spawn();

	CreateBeam();

	SetBloodColor( DONT_BLEED );
	m_iHealth = sk_sentry_ceiling_health.GetInt();
	SetMaxHealth( sk_sentry_ceiling_health.GetInt() );
	m_takedamage = DAMAGE_YES;

	m_MuzzleParticle.AttachTo( this, "muzzle" );

	// Red spot light on the model's "alarm" attachment, on while the gun is open.
	m_hLight = (CNewLightSpot *)CreateEntityByName( "newlight_spot" );
	if ( m_hLight )
	{
		m_hLight->SetParent( this, LookupAttachment( "alarm" ) );
		m_hLight->SetLocalOrigin( vec3_origin );
		m_hLight->SetLocalAngles( QAngle( 180, 0, 0 ) );
		DispatchSpawn( m_hLight );

		float flColor[4];
		UTIL_StringToFloatArray( flColor, 4, sk_sentry_light_color.GetString() );
		m_hLight->m_tColor.SetR( flColor[0] );
		m_hLight->m_tColor.SetG( flColor[1] );
		m_hLight->m_tColor.SetB( flColor[2] );
		m_hLight->m_tColor.SetA( flColor[3] );

		m_hLight->m_fIntensity = sk_sentry_light_intensity.GetFloat();
		m_hLight->m_fRange = sk_sentry_light_rad.GetFloat();
		m_hLight->m_iStyle = sk_sentry_light_style.GetInt();
		m_hLight->m_tLightType = 2;
		m_hLight->m_bHasShadow = false;
		m_hLight->phi = DEG2RAD( sk_sentry_light_outer_angle.GetFloat() );
		m_hLight->theta = DEG2RAD( sk_sentry_light_inner_angle.GetFloat() );
	}
}

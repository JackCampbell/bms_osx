//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen crystal turret. Charges up and fires a beam at the player.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_basenpc.h"
#include "npcevent.h"
#include "activitylist.h"
#include "eventlist.h"
#include "beam_shared.h"
#include "soundenvelope.h"
#include "particle_parse.h"
#include "props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Only ever looks for and shoots the player. Wakes up inside RangeOuter but only fires inside RangeInner:
// charge up, 3 s of beam, 3 s of rest. Without those two keys it never attacks.
// Mapper key nShield: while above 0 it takes no damage. The two shield inputs change it by one.

#ifdef _MSC_VER
const char *XENTURRET_MODEL				= "models/props_xen/xen_turret.mdl";
const char *XENTURRET_DESTROYED_MODEL	= "models/gibs/props_xen/xen_turret_destroyed.mdl";
const char *XENTURRET_BEAM_SPRITE		= "materials/sprites/crystal_beam1.vmt";
const char *XENTURRET_EXPLODE_PARTICLE	= "turret_explode";
#else
#define XENTURRET_MODEL				"models/props_xen/xen_turret.mdl"
#define XENTURRET_DESTROYED_MODEL	"models/gibs/props_xen/xen_turret_destroyed.mdl"
#define XENTURRET_BEAM_SPRITE		"materials/sprites/crystal_beam1.vmt"
#define XENTURRET_EXPLODE_PARTICLE	"turret_explode"
#endif

ConVar sk_xenturret_health( "sk_xenturret_health", "75", FCVAR_CHEAT );
ConVar sk_xenturret_damage( "sk_xenturret_damage", "1", FCVAR_CHEAT );	// Per second of beam, so about 3 per attack
ConVar sk_xenturret_tesla_damage( "sk_xenturret_tesla_damage", "10", FCVAR_CHEAT );	// Dealt during the charge-up
ConVar sk_xenturret_tesla_damage_rad( "sk_xenturret_tesla_damage_rad", "250", FCVAR_CHEAT );
ConVar sk_xenturret_attack_cooldown( "sk_xenturret_attack_cooldown", "3", FCVAR_CHEAT );	// Seconds after a full beam
ConVar sk_xenturret_attack_duration( "sk_xenturret_attack_duration", "3", FCVAR_CHEAT );	// Seconds of beam

Activity ACT_XENTURRET_IDLE;
Activity ACT_XENTURRET_ALERT;
Activity ACT_XENTURRET_CHARGE;
Activity ACT_XENTURRET_FIRE;
Activity ACT_XENTURRET_DIE;

namespace
{
	int AE_XENTURRET_CHARGE_TESLA;
	int AE_XENTURRET_ATTACK_START;						// This and ATTACK_END do nothing; the tasks run the beam
	int AE_XENTURRET_ATTACK_END;
}

enum
{
	COND_XENTURRET_PLAYER_ZONE_CHANGED = LAST_SHARED_CONDITION,
};

enum
{
	TASK_XENTURRET_CHARGE_START = LAST_SHARED_TASK,
	TASK_XENTURRET_CHARGE_END,
	TASK_XENTURRET_ATTACK_START,
	TASK_XENTURRET_ATTACK_END,
};

enum
{
	SCHED_XENTURRET_IDLE = LAST_SHARED_SCHEDULE,
	SCHED_XENTURRET_ALERT,
	// Nothing selects this one or FIRE. CHARGE_AND_FIRE does both.
	SCHED_XENTURRET_CHARGING,
	SCHED_XENTURRET_FIRE,
	SCHED_XENTURRET_CHARGE_AND_FIRE,
};

enum
{
	XENTURRET_ZONE_INNER = 0,
	XENTURRET_ZONE_OUTER,
	XENTURRET_ZONE_OUT_OF_RANGE,
};

//=============================================================================
class CNPC_XenTurret final : public CAI_BaseNPC
{
	DECLARE_CLASS( CNPC_XenTurret, CAI_BaseNPC );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

public:
	CNPC_XenTurret()
	{
		m_nShield = 0;
		m_fRangeOuter = 0;
		m_fRangeInner = 0;
		m_flAttackEndTime = 0;
		m_nPlayerZone = XENTURRET_ZONE_OUT_OF_RANGE;
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	Activate( void );
	virtual void	Think( void );
	virtual Class_T	Classify( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	HandleAnimEvent( animevent_t *pEvent );
	virtual bool	CanBecomeServerRagdoll( void );
	virtual int		OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual Activity GetDeathActivity( void );
	virtual void	GatherConditions( void );
	virtual int		SelectSchedule( void );
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );
	void			FireBeam( CBasePlayer *pPlayer );
	virtual int		RangeAttack1Conditions( float flDot, float flDist );

	void			InputDecreaseShield( inputdata_t &inputdata );
	void			InputIncreaseShield( inputdata_t &inputdata );

private:
	COutputEvent	m_OnChargeStart;
	COutputEvent	m_OnChargeEnd;
	COutputEvent	m_OnAttackStart;
	COutputEvent	m_OnAttackEnd;
	float			m_fRangeOuter;
	float			m_fRangeInner;
	float			m_flAttackEndTime;
	int				m_nShield;
	int				m_nPlayerZone;
	CSoundPatch		*m_sndFire;
	CSoundPatch		*m_sndCharge;
	CHandle<CBeam>	m_hBeam;
};

#line 136

BEGIN_DATADESC( CNPC_XenTurret )
	DEFINE_FIELD( m_hBeam, FIELD_EHANDLE ),
	DEFINE_KEYFIELD( m_fRangeOuter, FIELD_FLOAT, "RangeOuter" ),
	DEFINE_KEYFIELD( m_fRangeInner, FIELD_FLOAT, "RangeInner" ),
	DEFINE_KEYFIELD( m_nShield, FIELD_INTEGER, "nShield" ),
	DEFINE_OUTPUT( m_OnChargeStart, "OnChargeStart" ),
	DEFINE_OUTPUT( m_OnChargeEnd, "OnChargeEnd" ),
	DEFINE_OUTPUT( m_OnAttackStart, "OnAttackStart" ),
	DEFINE_OUTPUT( m_OnAttackEnd, "OnAttackEnd" ),
	// The input names really start with "Input"
	DEFINE_INPUTFUNC( FIELD_VOID, "InputDecreaseShield", InputDecreaseShield ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputIncreaseShield", InputIncreaseShield ),
	DEFINE_SOUNDPATCH( m_sndFire ),
	DEFINE_SOUNDPATCH( m_sndCharge ),
END_DATADESC()

#line 135
LINK_ENTITY_TO_CLASS( npc_xenturret, CNPC_XenTurret );
#line 151

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::Precache( void )
{
	PrecacheMaterial( XENTURRET_BEAM_SPRITE );
	PrecacheScriptSound( "sfx.xen.turret_fire" );
	PrecacheScriptSound( "sfx.xen.turret_chargeup" );
	PrecacheModel( XENTURRET_MODEL );
	PrecacheModel( XENTURRET_DESTROYED_MODEL );
	PrecacheParticleSystem( XENTURRET_EXPLODE_PARTICLE );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::Spawn( void )
{
	PrecacheMaterial( XENTURRET_BEAM_SPRITE );
	PrecacheScriptSound( "sfx.xen.turret_fire" );
	PrecacheScriptSound( "sfx.xen.turret_chargeup" );
	PrecacheModel( XENTURRET_MODEL );
	PrecacheModel( XENTURRET_DESTROYED_MODEL );
	PrecacheParticleSystem( XENTURRET_EXPLODE_PARTICLE );
	BaseClass::Precache();

	SetModel( XENTURRET_MODEL );

	NPCInit();

	SetActivity( ACT_XENTURRET_IDLE );
	SetDistLook( m_fRangeOuter );
	m_flFieldOfView = -1.0f;
	SetState( NPC_STATE_IDLE );
	SetBloodColor( BLOOD_COLOR_GREEN );

	SetHealth( sk_xenturret_health.GetInt() );
	m_takedamage = DAMAGE_YES;

	m_hBeam = CBeam::BeamCreate( XENTURRET_BEAM_SPRITE, 6.0f );
	if ( m_hBeam )
	{
		m_hBeam->SetBrightness( 255 );
		m_hBeam->PointsInit( GetAbsOrigin(), vec3_origin );

		int iAttachment = LookupAttachment( "muzzle" );
		if ( iAttachment )
		{
			Vector vecOrigin;
			QAngle angAngles;
			GetAttachment( iAttachment, vecOrigin, angAngles );
			m_hBeam->SetLocalOrigin( vecOrigin );
			m_hBeam->SetStartAttachment( iAttachment );
		}
		else
		{
			m_hBeam->SetLocalOrigin( GetAbsOrigin() );
		}

		m_hBeam->SetNoise( 8 );
		m_hBeam->SetScrollRate( 50 );
		m_hBeam->SetFrameRate( 10 );
		// TurnOn hides a beam and TurnOff shows it (beam_shared.cpp)
		m_hBeam->TurnOn();
	}

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_INNATE_RANGE_ATTACK1 );

	BaseClass::Spawn();

	Vector vecMaxs = GetCollideable()->OBBMaxs();
	Vector vecMins = GetCollideable()->OBBMins();

	SetHullType( HULL_MEDIUM_TALL );
	SetHullSizeNormal();
	SetSize( vecMins, vecMaxs );

	CollisionProp()->SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_NONE );
	SetCollisionGroup( COLLISION_GROUP_NPC );
	SetBloodColor( BLOOD_COLOR_YELLOW );

	m_nPlayerZone = XENTURRET_ZONE_OUT_OF_RANGE;
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::Activate( void )
{
	BaseClass::Activate();
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::Think( void )
{
	CBaseEntity::Think();
}

//-----------------------------------------------------------------------------
inline Class_T CNPC_XenTurret::Classify( void )
{
	return CLASS_ALIEN_MONSTER;
}

//-----------------------------------------------------------------------------
inline Activity CNPC_XenTurret::GetDeathActivity( void )
{
	return ACT_XENTURRET_DIE;
}

//-----------------------------------------------------------------------------
inline bool CNPC_XenTurret::CanBecomeServerRagdoll( void )
{
	return false;
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::InputDecreaseShield( inputdata_t &inputdata )
{
	m_nShield--;
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::InputIncreaseShield( inputdata_t &inputdata )
{
	m_nShield++;
}

//-----------------------------------------------------------------------------
inline int CNPC_XenTurret::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( m_flNextAttack > gpGlobals->curtime )
		return COND_NONE;

	if ( flDist > m_fRangeInner )
		return COND_TOO_FAR_TO_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
}

//-----------------------------------------------------------------------------
inline int CNPC_XenTurret::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	if ( m_nShield > 0 )
		return 0;

	return BaseClass::OnTakeDamage_Alive( info );
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::Event_Killed( const CTakeDamageInfo &info )
{
	m_hBeam->TurnOn();

	DispatchParticleEffect( XENTURRET_EXPLODE_PARTICLE, GetAbsOrigin(), GetAbsAngles() );
	Break( this );

	CSoundEnvelopeController::GetController().SoundDestroy( m_sndFire );
	CSoundEnvelopeController::GetController().SoundDestroy( m_sndCharge );

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::GatherConditions( void )
{
	BaseClass::GatherConditions();

#ifdef _MSC_VER
	BaseClass::ClearCondition( COND_XENTURRET_PLAYER_ZONE_CHANGED );
#else
	ClearCondition( COND_XENTURRET_PLAYER_ZONE_CHANGED );
#endif

	CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
	if ( !pPlayer )
		return;

	float flDist = ( GetAbsOrigin() - pPlayer->GetAbsOrigin() ).Length();

	int nZone = XENTURRET_ZONE_OUT_OF_RANGE;
	if ( flDist < m_fRangeOuter )
	{
#ifdef _MSC_VER
		nZone = ( flDist < m_fRangeInner ) ? XENTURRET_ZONE_INNER : XENTURRET_ZONE_OUTER;
#else
		nZone = ( flDist >= m_fRangeInner ) ? XENTURRET_ZONE_OUTER : XENTURRET_ZONE_INNER;
#endif
	}

	if ( nZone != m_nPlayerZone )
	{
		m_nPlayerZone = nZone;
#ifdef _MSC_VER
		BaseClass::SetCondition( COND_XENTURRET_PLAYER_ZONE_CHANGED );
#else
		SetCondition( COND_XENTURRET_PLAYER_ZONE_CHANGED );
#endif
	}
}

//-----------------------------------------------------------------------------
inline int CNPC_XenTurret::SelectSchedule( void )
{
	if ( !m_hBeam )
	{
		DevMsg( "XenTurret Beam NUL ??" );
		return SCHED_XENTURRET_IDLE;
	}

	m_hBeam->TurnOn();

	if ( IsAlive() )
	{
		CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
		if ( !pPlayer || m_iHealth <= 0 )
		{
			CBaseEntity::Think();
			return SCHED_XENTURRET_IDLE;
		}

		float flDist = ( GetAbsOrigin() - pPlayer->GetAbsOrigin() ).Length();
		if ( flDist > m_fRangeOuter )
		{
			// Needs both conditions, so weak shots from outside RangeOuter don't alert it
			if ( HasCondition( COND_LIGHT_DAMAGE ) && HasCondition( COND_HEAVY_DAMAGE ) )
				return SCHED_XENTURRET_ALERT;

			return SCHED_XENTURRET_IDLE;
		}

		if ( flDist < m_fRangeInner && gpGlobals->curtime > m_flNextAttack )
		{
			return !HasCondition( COND_SEE_PLAYER ) ? SCHED_XENTURRET_ALERT : SCHED_XENTURRET_CHARGE_AND_FIRE;
		}

		return SCHED_XENTURRET_ALERT;
	}

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_XENTURRET_CHARGE_START:
		{
			m_OnChargeStart.FireOutput( this, this );
#ifdef _MSC_VER
			BaseClass::TaskComplete();
#else
			TaskComplete();
#endif

			if ( m_sndCharge )
			{
				CSoundEnvelopeController::GetController().SoundDestroy( m_sndCharge );
			}

			CPASAttenuationFilter filter( this, 0.8f );
			m_sndCharge = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "sfx.xen.turret_chargeup" );
			CSoundEnvelopeController::GetController().Play( m_sndCharge, 1.0f, 100 );
		}
		break;

	case TASK_XENTURRET_CHARGE_END:
		m_OnChargeEnd.FireOutput( this, this );
#ifdef _MSC_VER
		BaseClass::TaskComplete();
#else
		TaskComplete();
#endif
		break;

	case TASK_XENTURRET_ATTACK_START:
		{
			m_OnAttackStart.FireOutput( this, this );

			m_hBeam->SetEndEntity( UTIL_GetLocalPlayer() );
			// Shows the beam
			m_hBeam->TurnOff();
			m_hBeam->SetFireTime( gpGlobals->curtime );

			m_flAttackEndTime = gpGlobals->curtime + sk_xenturret_attack_duration.GetFloat();

			if ( m_sndFire )
			{
				CSoundEnvelopeController::GetController().SoundDestroy( m_sndFire );
			}

			CPASAttenuationFilter filter( this, 0.8f );
			m_sndFire = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "sfx.xen.turret_fire" );
			CSoundEnvelopeController::GetController().Play( m_sndFire, 1.0f, 100 );
		}
		break;

	case TASK_XENTURRET_ATTACK_END:
		m_OnAttackEnd.FireOutput( this, this );
		m_hBeam->TurnOn();
#ifdef _MSC_VER
		BaseClass::SetNextAttack( gpGlobals->curtime + sk_xenturret_attack_cooldown.GetFloat() );
		BaseClass::TaskComplete();
#else
		m_flNextAttack = gpGlobals->curtime + sk_xenturret_attack_cooldown.GetFloat();
		TaskComplete();
#endif
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::RunTask( const Task_t *pTask )
{
	if ( pTask->iTask != TASK_XENTURRET_ATTACK_START )
	{
		BaseClass::RunTask( pTask );
		return;
	}

	if ( gpGlobals->curtime > m_flAttackEndTime )
	{
		TaskComplete();
		return;
	}

	FireBeam( UTIL_GetLocalPlayer() );
}

inline void CNPC_XenTurret::FireBeam( CBasePlayer *pPlayer )
{
	trace_t tr;
	// Follows the player perfectly; only cover or leaving RangeInner helps
	UTIL_TraceLine( m_hBeam->GetAbsStartPos(), pPlayer->GetAbsOrigin(), MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

	m_hBeam->SetEndPos( tr.endpos );
	// BeamDamage multiplies this by the time since its last call
	m_hBeam->SetDamage( sk_xenturret_damage.GetFloat() );
	m_hBeam->BeamDamage( &tr, DMG_SHOCK );
}

//-----------------------------------------------------------------------------
inline void CNPC_XenTurret::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( nEvent == AE_XENTURRET_CHARGE_TESLA )
	{
		CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
		// Goes through walls
		if ( ( pPlayer->GetAbsOrigin() - GetAbsOrigin() ).Length() < sk_xenturret_tesla_damage_rad.GetFloat() )
		{
			CTakeDamageInfo info( this, this, sk_xenturret_tesla_damage.GetFloat(), DMG_SHOCK );
			pPlayer->TakeDamage( info );
		}
	}
	else if ( nEvent != AE_XENTURRET_ATTACK_START && nEvent != AE_XENTURRET_ATTACK_END )
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( npc_xenturret, CNPC_XenTurret )

	DECLARE_ACTIVITY( ACT_XENTURRET_IDLE )
	DECLARE_ACTIVITY( ACT_XENTURRET_ALERT )
	DECLARE_ACTIVITY( ACT_XENTURRET_CHARGE )
	DECLARE_ACTIVITY( ACT_XENTURRET_FIRE )
	DECLARE_ACTIVITY( ACT_XENTURRET_DIE )

	DECLARE_ANIMEVENT( AE_XENTURRET_CHARGE_TESLA )
	DECLARE_ANIMEVENT( AE_XENTURRET_ATTACK_START )
	DECLARE_ANIMEVENT( AE_XENTURRET_ATTACK_END )

	DECLARE_CONDITION( COND_XENTURRET_PLAYER_ZONE_CHANGED )

	DECLARE_TASK( TASK_XENTURRET_CHARGE_START )
	DECLARE_TASK( TASK_XENTURRET_CHARGE_END )
	DECLARE_TASK( TASK_XENTURRET_ATTACK_START )
	DECLARE_TASK( TASK_XENTURRET_ATTACK_END )

	DEFINE_SCHEDULE
	(
		SCHED_XENTURRET_IDLE,

		"	Tasks"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_XENTURRET_IDLE"
		"		TASK_WAIT_INDEFINITE			0"
		"	Interrupts"
		"		COND_XENTURRET_PLAYER_ZONE_CHANGED"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XENTURRET_ALERT,

		"	Tasks"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_XENTURRET_ALERT"
		"		TASK_WAIT_INDEFINITE			0"
		"	Interrupts"
		"		COND_XENTURRET_PLAYER_ZONE_CHANGED"
		"		COND_SEE_PLAYER"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XENTURRET_CHARGING,

		"	Tasks"
		"		TASK_XENTURRET_CHARGE_START		0"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_XENTURRET_CHARGE"
		"		TASK_XENTURRET_CHARGE_END		0"
		"	Interrupts"
		"		COND_XENTURRET_PLAYER_ZONE_CHANGED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XENTURRET_FIRE,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_XENTURRET_FIRE"
		"		TASK_XENTURRET_ATTACK_START		0"
		"		TASK_XENTURRET_ATTACK_END		0"
		"	Interrupts"
		"		COND_XENTURRET_PLAYER_ZONE_CHANGED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XENTURRET_CHARGE_AND_FIRE,

		"	Tasks"
		"		TASK_XENTURRET_CHARGE_START		0"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_XENTURRET_CHARGE"
		"		TASK_XENTURRET_CHARGE_END		0"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_XENTURRET_FIRE"
		"		TASK_XENTURRET_ATTACK_START		0"
		"		TASK_XENTURRET_ATTACK_END		0"
		"	Interrupts"
		"		COND_XENTURRET_PLAYER_ZONE_CHANGED"
		"		COND_LOST_PLAYER"
	)

AI_END_CUSTOM_NPC()

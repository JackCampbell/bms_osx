//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen protozoan. Floats around and drifts towards whatever looks interesting.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_navigator.h"
#include "ai_baseflyer.h"
#include "particle_parse.h"
#include "props.h"
#include "vstdlib/random.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Harmless: no attacks, class NONE, and players and NPCs move through it. It follows a random character within 512
// units, usually a player, and otherwise drifts between random air nodes. One point of damage bursts it.

#define PROTOZOAN_MODEL		"models/xenians/protozoan.mdl"

// CAI_BaseFlyer adds one condition, one task and three schedules
enum
{
	COND_HAS_SOMETHING_INTERESTING = LAST_SHARED_CONDITION + 1,
	COND_NOTHING_INTERESTING_AROUND,
};

enum
{
	TASK_GET_PATH_TO_INTEREST = LAST_SHARED_TASK + 1,
};

enum
{
	SCHED_PROTOZOAN_WANDER = LAST_SHARED_SCHEDULE + 3,
	SCHED_PROTOZOAN_INVESTIGATE,
};

//=============================================================================
class CNPCXenProtozoan : public CAI_BaseFlyer
{
	DECLARE_CLASS( CNPCXenProtozoan, CAI_BaseFlyer );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

public:
	CNPCXenProtozoan()
		: m_flSineOffsetForSpeed( 0 ),
		  m_flNextIdleSound( 0 ),
		  m_flNextCheckForSomethingInteresting( 0 )
	{
		m_hSomethingInteresting = NULL;
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual Class_T	Classify( void );
	virtual bool	ShouldCollide( int collisionGroup, int contentsMask ) const;
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual bool	ShouldGib( const CTakeDamageInfo &info );
	virtual void	GatherConditions( void );
	virtual int		SelectSchedule( void );
	virtual void	StartTask( const Task_t *pTask );
	virtual void	IdleSound( void );
	virtual bool	ShouldPlayIdleSound( void );

	virtual float	GetCeilingDistance( void );
	virtual float	GetGroundDistance( void );
	virtual void	UpdateAnimations( void );
	virtual float	GetMaxSpeed( void );
	virtual Vector	GetLinearAccel( void );
	virtual Vector2D GetThetaPitchLimit( void );
	virtual Vector2D GetThetaRollLimit( void );
	virtual Vector	GetMaxAngularAccel( void );

private:
#ifndef _MSC_VER
	inline
#endif
	bool			SetPathToInteresting( CBaseEntity *pInteresting );

	float			m_flSineOffsetForSpeed;
	float			m_flNextIdleSound;
	float			m_flNextCheckForSomethingInteresting;
	EHANDLE			m_hSomethingInteresting;
};

#line 90

BEGIN_DATADESC( CNPCXenProtozoan )
	DEFINE_FIELD( m_flSineOffsetForSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextIdleSound, FIELD_TIME ),
	DEFINE_FIELD( m_flNextCheckForSomethingInteresting, FIELD_TIME ),
	DEFINE_FIELD( m_hSomethingInteresting, FIELD_EHANDLE ),
END_DATADESC()

//-----------------------------------------------------------------------------
void CNPCXenProtozoan::Precache( void )
{
	if ( GetModelName() == NULL_STRING )
	{
		SetModelName( MAKE_STRING( PROTOZOAN_MODEL ) );
	}

	PrecacheScriptSound( "xen.protozoan_chirp" );
	PrecacheParticleSystem( "protozoan_explosion" );
	PropBreakablePrecacheAll( GetModelName() );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPCXenProtozoan::Spawn( void )
{
	Precache();

	SetModel( STRING( GetModelName() ) );

	SetState( NPC_STATE_IDLE );

	BaseClass::Spawn();

	CollisionProp()->SetSolid( SOLID_BBOX );

	Vector vecMins = GetCollideable()->OBBMinsPreScaled();
	Vector vecMaxs = GetCollideable()->OBBMaxsPreScaled();
	SetSize( vecMins, vecMaxs );

	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );
	SetDefaultEyeOffset();
	SetBloodColor( DONT_BLEED );
	SetHealth( 1 );

	NPCInit();

	float flCurTime = gpGlobals->curtime;
	m_flNextIdleSound = flCurTime + RandomFloat( 1.5f, 3.0f );
	m_flSineOffsetForSpeed = RandomFloat( 0, M_PI_F * 2.0f );
}

//-----------------------------------------------------------------------------
Class_T CNPCXenProtozoan::Classify( void )
{
	return CLASS_NONE;
}

//-----------------------------------------------------------------------------
bool CNPCXenProtozoan::ShouldGib( const CTakeDamageInfo &info )
{
	return true;
}

//-----------------------------------------------------------------------------
bool CNPCXenProtozoan::ShouldCollide( int collisionGroup, int contentsMask ) const
{
	if ( collisionGroup == COLLISION_GROUP_NPC )
		return false;

	if ( collisionGroup == COLLISION_GROUP_PLAYER )
		return false;

	if ( collisionGroup == COLLISION_GROUP_PLAYER_MOVEMENT )
		return false;

	return CBaseEntity::ShouldCollide( collisionGroup, contentsMask );
}

//-----------------------------------------------------------------------------
float CNPCXenProtozoan::GetGroundDistance( void )
{
	return 96.0f;
}

//-----------------------------------------------------------------------------
float CNPCXenProtozoan::GetCeilingDistance( void )
{
	return 96.0f;
}

//-----------------------------------------------------------------------------
Vector CNPCXenProtozoan::GetLinearAccel( void )
{
	// Units/s^2 (forward, sideways, up)
	return Vector( 93.75f, 73.125f, 48.75f );
}

//-----------------------------------------------------------------------------
Vector2D CNPCXenProtozoan::GetThetaPitchLimit( void )
{
	return Vector2D( -2.8125f, 5.625f );
}

//-----------------------------------------------------------------------------
Vector2D CNPCXenProtozoan::GetThetaRollLimit( void )
{
	return Vector2D( -5.625f, 3.75f );
}

//-----------------------------------------------------------------------------
Vector CNPCXenProtozoan::GetMaxAngularAccel( void )
{
	return Vector( 8.4375f, 12.65625f, 8.4375f );
}

//-----------------------------------------------------------------------------
float CNPCXenProtozoan::GetMaxSpeed( void )
{
	// Pulses between 31 and 250 units/s every 4 s. Each protozoan starts at a random point of the cycle.
	float flSpeedFactor = ( sin( gpGlobals->curtime * M_PI_F * 0.5f + m_flSineOffsetForSpeed ) + 1.0f ) * 0.4375f + 0.125f;
	return flSpeedFactor * 250.0f;
}

//-----------------------------------------------------------------------------
void CNPCXenProtozoan::UpdateAnimations( void )
{
	SetSpeed( GetMaxSpeed() );

	BaseClass::UpdateAnimations();
}

//-----------------------------------------------------------------------------
void CNPCXenProtozoan::IdleSound( void )
{
	EmitSound( "xen.protozoan_chirp" );
}

//-----------------------------------------------------------------------------
bool CNPCXenProtozoan::ShouldPlayIdleSound( void )
{
	float flCurTime = gpGlobals->curtime;
	if ( flCurTime > m_flNextIdleSound )
	{
		m_flNextIdleSound = flCurTime + RandomFloat( 1.5f, 3.0f );
		return !HasSpawnFlags( SF_NPC_GAG );
	}

	return false;
}

//-----------------------------------------------------------------------------
int CNPCXenProtozoan::SelectSchedule( void )
{
	return HasCondition( COND_HAS_SOMETHING_INTERESTING ) ? SCHED_PROTOZOAN_INVESTIGATE : SCHED_PROTOZOAN_WANDER;
}

//-----------------------------------------------------------------------------
void CNPCXenProtozoan::GatherConditions( void )
{
	float flCurTime = gpGlobals->curtime;
	// Every 1.5 to 3 s. Walls don't matter, only distance.
	if ( flCurTime > m_flNextCheckForSomethingInteresting )
	{
		ClearCondition( COND_HAS_SOMETHING_INTERESTING );
		ClearCondition( COND_NOTHING_INTERESTING_AROUND );

		m_hSomethingInteresting = NULL;

		EHANDLE hCharacters[512];
		EHANDLE hPlayers[512];
		int nCharacters = 0;
		int nPlayers = 0;

		CBaseEntity *pEntity;
		for ( CEntitySphereQuery sphere( GetAbsOrigin(), 512.0f, 0, PARTITION_ENGINE_NON_STATIC_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
		{
			CBaseCombatCharacter *pCharacter = dynamic_cast<CBaseCombatCharacter *>( pEntity );
			if ( pCharacter )
			{
				hCharacters[nCharacters] = pCharacter;
				nCharacters++;
				if ( pCharacter->IsPlayer() )
				{
					hPlayers[nPlayers] = pCharacter;
					nPlayers++;
				}
			}
		}

		// 75% picks a player, 25% any character, which can also be a player or this protozoan itself
		if ( nPlayers > 0 && RandomFloat( 0, 1 ) < 0.75f )
		{
			m_hSomethingInteresting = hPlayers[RandomInt( 0, nPlayers - 1 )];
		}
		else if ( nCharacters > 0 )
		{
			m_hSomethingInteresting = hCharacters[RandomInt( 0, nCharacters - 1 )];
		}

		SetCondition( m_hSomethingInteresting ? COND_HAS_SOMETHING_INTERESTING : COND_NOTHING_INTERESTING_AROUND );

		m_flNextCheckForSomethingInteresting = flCurTime + RandomFloat( 1.5f, 3.0f );
	}

	CAI_BaseNPC::GatherConditions();
}

//-----------------------------------------------------------------------------
bool CNPCXenProtozoan::SetPathToInteresting( CBaseEntity *pInteresting )
{
	if ( pInteresting )
	{
		AI_NavGoal_t goal( GOALTYPE_LOCATION, pInteresting->GetAbsOrigin(), AIN_DEF_ACTIVITY, AIN_DEF_TOLERANCE, AIN_DEF_FLAGS, pInteresting );
		if ( !GetNavigator()->SetGoal( goal, AIN_CLEAR_PREVIOUS_STATE ) )
		{
			// No path to the spot itself: try the nearest node
			AI_NavGoal_t nearGoal( GOALTYPE_LOCATION_NEAREST_NODE, pInteresting->GetAbsOrigin(), AIN_DEF_ACTIVITY, 256.0f );
			if ( !GetNavigator()->SetGoal( nearGoal, AIN_CLEAR_PREVIOUS_STATE ) )
				return false;

			ClearCondition( COND_TASK_FAILED );
			GetNavigator()->SetArrivalDirection( pInteresting->GetAbsAngles() );
			return true;
		}

		GetNavigator()->SetArrivalDirection( pInteresting->GetAbsAngles() );
		return true;
	}

	return false;
}

void CNPCXenProtozoan::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_GET_PATH_TO_INTEREST:
	{
		if ( !m_hSomethingInteresting )
		{
			TaskFail( FAIL_NO_GOAL );
			break;
		}
		else if ( SetPathToInteresting( m_hSomethingInteresting ) )
		{
			TaskComplete();
		}
		else
		{
			TaskFail( FAIL_NO_ROUTE );
		}
	}
	break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
void CNPCXenProtozoan::Event_Killed( const CTakeDamageInfo &info )
{
	StopParticleEffects( this );

	if ( GetFlags() & FL_SWIM )
	{
		IPhysicsObject *pPhysics = VPhysicsGetObject();
		if ( pPhysics )
		{
			Msg( "Float!\n" );
			pPhysics->SetBuoyancyRatio( 1.0f );
		}
	}

	CAI_BaseNPC::Event_Killed( info );

	DispatchParticleEffect( "protozoan_explosion", EyePosition(), GetAbsAngles() );

	SUB_Remove();
}

//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( npc_protozoan, CNPCXenProtozoan )

	DECLARE_CONDITION( COND_HAS_SOMETHING_INTERESTING )
	DECLARE_CONDITION( COND_NOTHING_INTERESTING_AROUND )

	DECLARE_TASK( TASK_GET_PATH_TO_INTEREST )

	DEFINE_SCHEDULE
	(
		SCHED_PROTOZOAN_WANDER,

		"	Tasks"
		"		TASK_SET_TOLERANCE_DISTANCE"
		"			64.0"
		"		TASK_SET_ROUTE_SEARCH_TIME"
		"			3.5"
		"		TASK_GET_PATH_TO_RANDOM_NODE"
		"		4096.0"
		"		TASK_RUN_PATH"
		"		"
		"		"
		"		0.0"
		"		TASK_WAIT_FOR_MOVEMENT"
		"		"
		"		0.0"
		"		TASK_WAIT"
		"		"
		"		"
		"			0.375"
		"		TASK_STOP_MOVING"
		"		"
		"			0.0"
		"		TASK_WAIT"
		"		"
		"		"
		"			0.1875"
		"	Interrupts"
		"		COND_HAS_SOMETHING_INTERESTING"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PROTOZOAN_INVESTIGATE,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE"
		"		"
		"		SCHEDULE:SCHED_PROTOZOAN_WANDER"
		"		TASK_SET_TOLERANCE_DISTANCE"
		"			96.0"
		"		TASK_SET_ROUTE_SEARCH_TIME"
		"			2.5"
		"		TASK_GET_PATH_TO_INTEREST"
		"			0.0"
		"		TASK_RUN_PATH"
		"		"
		"		"
		"		0.0"
		"		TASK_WAIT_FOR_MOVEMENT"
		"		"
		"		2.5"
		"		TASK_WAIT"
		"		"
		"		"
		"			0.375"
		"		TASK_STOP_MOVING"
		"		"
		"			0.0"
		"		TASK_WAIT"
		"		"
		"		"
		"			0.1875"
		"	Interrupts"
		"		COND_NOTHING_INTERESTING_AROUND"
	)

AI_END_CUSTOM_NPC()
#line 89
LINK_ENTITY_TO_CLASS( npc_protozoan, CNPCXenProtozoan );
#line 446

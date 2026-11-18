//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: NextBot zombie
//
//=============================================================================//

#include "cbase.h"
#include "GroundBotAI.h"
#include "NextBotUtil.h"
#include "eventlist.h"
#include "npcevent.h"
#include "props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CGroundLocomotionCollisionTraceFilter : public CTraceFilterSimple
{
public:
	CGroundLocomotionCollisionTraceFilter( INextBot *me, const IHandleEntity *passentity, int collisionGroup ) : CTraceFilterSimple( passentity, collisionGroup )
	{
		m_me = me;
	}

	virtual bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask );

	INextBot *m_me;
};

bool CGroundLocomotionCollisionTraceFilter::ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
{
	if ( CTraceFilterSimple::ShouldHitEntity( pServerEntity, contentsMask ) )
	{
		CBaseEntity *entity = EntityFromEntityHandle( pServerEntity );

		// don't collide with ourself or with the actors we can block movement of
		if ( entity && m_me->IsSelf( entity ) )
			return false;

		return m_me->GetLocomotionInterface()->ShouldCollideWith( entity );
	}

	return false;
}

class CBotZombie : public CGroundBotAI
{
public:
	DECLARE_CLASS( CBotZombie, CGroundBotAI );

	CBotZombie();

	virtual void Spawn( void );
	virtual Class_T Classify( void );

	virtual void CreateComponents( void );
	virtual const char *SelectModelName( void ) const;

	virtual bool IsCandiateForMeleeAttack( const CKnownEntity *threat ) const;
	virtual float GetMeleeAttackRange( void ) const;
	virtual float GetMeleeAttackCone( void ) const;
	virtual float OnStartMeleeAttack( CBaseEntity *pTarget );
	virtual void OnFinishMeleeAttack( void );

	virtual void OnAnimationEvent( animevent_t *event );

	void DoClawAttack( int iEvent );

private:
	int m_iZombieType;
	CHandle< CBaseEntity > m_hMeleeTarget;
};

LINK_ENTITY_TO_CLASS( bot_zombie, CBotZombie );

class CBotZombieRegister : public IBotAIRegister
{
public:
	virtual void Precache( IPrecacheHandler *pPrecacheHandler, bool bPrecache, ResourceList_t hResourceList );
	virtual const char *GetEntityClassName( void );
};

static CBotZombieRegister s_CBotZombieRegister;

const char *CBotZombie::SelectModelName( void ) const
{
	switch ( m_iZombieType )
	{
	case 0:	return "models/zombies/zombie_sci.mdl";
	case 1:	return "models/zombies/zombie_guard.mdl";
	}

	return NULL;
}

Class_T CBotZombie::Classify( void )
{
	return CLASS_ZOMBIE;
}

float CBotZombie::GetMeleeAttackRange( void ) const
{
	return 35.0f;
}

float CBotZombie::GetMeleeAttackCone( void ) const
{
	return 0.9396f;
}

void CBotZombie::OnFinishMeleeAttack( void )
{
	m_bUnknown96C = false;
	m_hMeleeTarget = NULL;
}

void CBotZombieRegister::Precache( IPrecacheHandler *pPrecacheHandler, bool bPrecache, ResourceList_t hResourceList )
{
	int nIndex = -1;

	PRECACHE_INDEX( MODEL, "models/zombies/zombie_guard.mdl", nIndex );
	PropBreakablePrecacheAll( MAKE_STRING( "models/zombies/zombie_guard.mdl" ) );
	PRECACHE_INDEX( MODEL, "models/zombies/zombie_sci.mdl", nIndex );
	PropBreakablePrecacheAll( MAKE_STRING( "models/zombies/zombie_sci.mdl" ) );

	PRECACHE_INDEX( GAMESOUND, "npc_zombie.PoundDoor", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Swat", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Alert", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Attack", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.AttackHit", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.AttackMiss", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Die", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Footstep", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Footscuff", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Idle", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Moan0", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Moan1", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Moan2", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Moan3", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Moan4", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Moan5", nIndex );
	PRECACHE_INDEX( GAMESOUND, "npc_zombie.Pain", nIndex );
}

bool CBotZombie::IsCandiateForMeleeAttack( const CKnownEntity *threat ) const
{
	return BaseClass::IsCandiateForMeleeAttack( threat );
}

void CBotZombie::CreateComponents( void )
{
	if ( !m_body )
	{
		SBotAIBodyParams params;
		params.m_pBot = this;
		params.m_flHullWidth = 26.0f;
		params.m_flStandHullHeight = 72.0f;
		params.m_flCrouchHullHeight = 32.0f;
		params.m_flLieHullHeight = 16.0f;
		m_body = new CBotAIBody( params );
	}

	if ( !m_locomotor )
	{
		SBotAIGroundLocomotionParams params;
		params.m_pBot = this;
		params.m_flRunSpeed = 100.0f;
		params.m_flWalkSpeed = 75.0f;
		m_locomotor = new CGroundBotAILocomotion( params );
	}

	if ( !m_intention )
	{
		m_intention = new CBotAIDefaultIntention( this );
	}

	if ( !m_vision )
	{
		CBotAIVisionParams params;
		params.m_pBot = this;
		params.m_flMaxVisionRange = 1500.0f;
		params.m_flDefaultFieldOfView = 90.0f;
		m_vision = new CBotAIVision( params );
	}
}

void CBotZombie::Spawn( void )
{
	m_iHealth = 100;

	BaseClass::Spawn();

	SetBloodColor( BLOOD_COLOR_RED );
}

float CBotZombie::OnStartMeleeAttack( CBaseEntity *pTarget )
{
	m_hMeleeTarget = pTarget;
	m_bUnknown96C = true;

	CBotAIBody *body = GetBodyInterface();
	CGroundBotAILocomotion *mover = GetLocomotionInterface();

	mover->Stop();
	mover->SetAcceleration( vec3_origin );
	mover->SetVelocity( vec3_origin );

	if ( !body->IsActivity( ACT_MELEE_ATTACK1 ) )
	{
		body->StartActivity( ACT_MELEE_ATTACK1 );
	}

	mover->FaceTowards( m_hMeleeTarget->WorldSpaceCenter() );

	return SequenceDuration() * ( ( 1.0 - GetCycle() ) * ( 1.0 / GetPlaybackRate() ) );
}

CBotZombie::CBotZombie()
{
	m_iZombieType = RandomInt( 0, 1 );
}

void CBotZombie::DoClawAttack( int iEvent )
{
	if ( m_hMeleeTarget && m_hMeleeTarget->IsAlive() && IsRangeLessThan( m_hMeleeTarget, 35.0f ) )
	{
		trace_t result;
		NextBotTraceFilterIgnoreActors filter( this, COLLISION_GROUP_NONE );
		UTIL_TraceLine( m_hMeleeTarget->EyePosition(), m_hMeleeTarget->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY | CONTENTS_MONSTER, &filter, &result );

		if ( result.fraction >= 1.0f && !result.startsolid )
		{
			Vector forward;
			AngleVectors( EyeAngles(), &forward );

			CTakeDamageInfo info( this, this, iEvent == AE_ZOMBIE_ATTACK_BOTH ? 16.0f : 8.0f, DMG_CLUB );
			CalculateMeleeDamageForce( &info, forward, Weapon_ShootPosition() );
			m_hMeleeTarget->TakeDamage( info );

			EmitSound( "npc_zombie.AttackHit" );
			return;
		}
	}

	EmitSound( "npc_zombie.AttackMiss" );
}

void CBotZombie::OnAnimationEvent( animevent_t *event )
{
	int nEvent = event->Event();
	if ( nEvent == AE_ZOMBIE_ATTACK_RIGHT || nEvent == AE_ZOMBIE_ATTACK_LEFT || nEvent == AE_ZOMBIE_ATTACK_BOTH )
	{
		DoClawAttack( nEvent );
	}
	else if ( nEvent == AE_ZOMBIE_STARTSWAT || nEvent == AE_ZOMBIE_ATTACK_SCREAM )
	{
		EmitSound( "npc_zombie.Attack" );
	}

	BaseClass::OnAnimationEvent( event );
}

CGroundBotAI *CGroundBotAI::GetEntity( void ) const
{
	return const_cast< CGroundBotAI * >( this );
}

CGroundBotAILocomotion *CGroundBotAI::GetLocomotionInterface( void ) const
{
	return static_cast< CGroundBotAILocomotion * >( m_locomotor );
}

const char *CBotZombieRegister::GetEntityClassName( void )
{
	return "bot_zombie";
}

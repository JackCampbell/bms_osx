//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: bot_zombie, the zombie of co-op survival. Has nothing to do with npc_zombie; none of its numbers are cvars.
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

class CBotZombie final : public CGroundBotAI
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
#if defined( _MSC_VER ) && !defined( BMS_WIN32_SERVER )
	__declspec(noinline) float GetSequenceTimeRemaining( void )
	{
		return SequenceDuration() * ( 1.0 - GetCycle() ) * ( 1.0 / GetPlaybackRate() );
	}
#endif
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

// Copy this pattern for a new bot: a register object, SelectModelName and CreateComponents.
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
	return 0.9396f;										// cosine: 20 degrees to each side
}

void CBotZombie::OnFinishMeleeAttack( void )
{
	m_bIsMeleeAttacking = false;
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
#ifdef _MSC_VER
	if ( BaseClass::IsCandiateForMeleeAttack( threat ) )
		return true;
	return false;
#else
	return BaseClass::IsCandiateForMeleeAttack( threat );
#endif
#line 125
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
#ifdef _MSC_VER
		const auto makeLocomotionParams = [this]()
		{
			SBotAIGroundLocomotionParams params;
			params.m_pBot = this;
			params.m_flRunSpeed = 100.0f;
			params.m_flWalkSpeed = 75.0f;
			return params;
		};
		m_locomotor = new CGroundBotAILocomotion( makeLocomotionParams() );
#else
		SBotAIGroundLocomotionParams params;
		params.m_pBot = this;
		params.m_flRunSpeed = 100.0f;
		params.m_flWalkSpeed = 75.0f;
		m_locomotor = new CGroundBotAILocomotion( params );
#endif
#line 147
	}

	if ( !m_intention )
	{
		m_intention = new CBotAIDefaultIntention( this );
	}

	if ( !m_vision )
	{
#ifdef _MSC_VER
		const CBotAIVisionParams params = { this, 90.0f, 1500.0f };
		m_vision = new CBotAIVision( params );
#else
		CBotAIVisionParams params;
		params.m_pBot = this;
		params.m_flMaxVisionRange = 1500.0f;
		params.m_flDefaultFieldOfView = 90.0f;
		m_vision = new CBotAIVision( params );
#endif
#line 161
	}
}

void CBotZombie::Spawn( void )
{
	m_iHealth = 100;									// not in skill.cfg

	BaseClass::Spawn();

	SetBloodColor( BLOOD_COLOR_RED );
}

float CBotZombie::OnStartMeleeAttack( CBaseEntity *pTarget )
{
	m_hMeleeTarget = pTarget;
	m_bIsMeleeAttacking = true;

#ifdef _MSC_VER
	CBotAIBody *body = static_cast< CBotAIBody * >( m_body );
	CGroundBotAILocomotion *mover = static_cast< CGroundBotAILocomotion * >( m_locomotor );
#else
	CBotAIBody *body = GetBodyInterface();
	CGroundBotAILocomotion *mover = GetLocomotionInterface();
#endif

	mover->Stop();
	mover->SetAcceleration( vec3_origin );
	mover->SetVelocity( vec3_origin );

	if ( !body->IsActivity( ACT_MELEE_ATTACK1 ) )
	{
		body->StartActivity( ACT_MELEE_ATTACK1 );
	}

	mover->FaceTowards( m_hMeleeTarget->WorldSpaceCenter() );

#ifdef _MSC_VER
	return GetSequenceTimeRemaining();
#else
	return SequenceDuration() * ( ( 1.0 - GetCycle() ) * ( 1.0 / GetPlaybackRate() ) );
#endif
}

CBotZombie::CBotZombie()
{
	m_iZombieType = RandomInt( 0, 1 );
}

void CBotZombie::DoClawAttack( int iEvent )
{
	if ( m_hMeleeTarget && m_hMeleeTarget->IsAlive() )
	{
#ifdef _MSC_VER
		if ( INextBot::IsRangeLessThan( m_hMeleeTarget, 35.0f ) )
#else
		if ( IsRangeLessThan( m_hMeleeTarget, 35.0f ) )
#endif
		{
			trace_t result;
			NextBotTraceFilterIgnoreActors filter( this, COLLISION_GROUP_NONE );
			// Goes from the eyes of the target to its own middle, so a wall between the zombie and the target is not
			// noticed: it can hit through thin walls within its 35 units.
			UTIL_TraceLine( m_hMeleeTarget->EyePosition(), m_hMeleeTarget->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY | CONTENTS_MONSTER, &filter, &result );

			if ( result.fraction >= 1.0f && !result.startsolid )
			{
				Vector forward;
#ifdef _MSC_VER
				AngleVectors( CBaseEntity::EyeAngles(), &forward );
#else
				AngleVectors( EyeAngles(), &forward );
#endif

				// 16 with both claws, 8 with one.
				CTakeDamageInfo info( this, this, iEvent == AE_ZOMBIE_ATTACK_BOTH ? 16.0f : 8.0f, DMG_CLUB );
#ifdef _MSC_VER
				CalculateMeleeDamageForce( &info, forward, CBaseCombatCharacter::Weapon_ShootPosition() );
#else
				CalculateMeleeDamageForce( &info, forward, Weapon_ShootPosition() );
#endif
				m_hMeleeTarget->TakeDamage( info );

				EmitSound( "npc_zombie.AttackHit" );
				return;
			}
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
	else if ( nEvent == AE_ZOMBIE_STARTSWAT )
	{
		EmitSound( "npc_zombie.Attack" );
	}
	else if ( nEvent == AE_ZOMBIE_ATTACK_SCREAM )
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

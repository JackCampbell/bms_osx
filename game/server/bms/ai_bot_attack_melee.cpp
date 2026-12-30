//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behaviors: melee attack and the root action.
//
//=============================================================================//

#include "cbase.h"
#include "ai_bot_attack_melee.h"
#ifndef BMS_WIN32_SERVER
#include "ai_bot_dead.h"
#include "ai_bot_tactical_monitor.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotAttackMelee::OnSuspend( CBotAI *me, Action< CBotAI > *interruptingAction )
{
	return Done( "Attack is being suspended so we're done" );
}

//-----------------------------------------------------------------------------
void CBotAttackMelee::OnEnd( CBotAI *me, Action< CBotAI > *nextAction )
{
	me->OnFinishMeleeAttack();
}

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotAttackMelee::Update( CBotAI *me, float interval )
{
	if ( !m_hTarget || !m_hTarget->IsAlive() )
		return Done( "Target no longer valid" );

	me->GetLocomotionInterface()->FaceTowards( m_hTarget->GetAbsOrigin() );

	if ( m_attackTimer.IsElapsed() )
		return Done( "Done Attacking" );

	return Continue();
}

//-----------------------------------------------------------------------------
#ifdef BMS_WIN32_SERVER
float CBotAI::GetSequenceTimeRemaining()
{
	return SequenceDuration() * ( 1.0 - GetCycle() ) * ( 1.0 / GetPlaybackRate() );
}
#else
#ifdef _MSC_VER
static __declspec(noinline) float __fastcall CalcMeleeSequenceTimeRemaining( CBotAI *me )
#else
static inline float CalcMeleeSequenceTimeRemaining( CBotAI *me )
#endif
{
	return me->SequenceDuration() * ( 1.0 - me->GetCycle() ) * ( 1.0 / me->GetPlaybackRate() );
}
#endif

//-----------------------------------------------------------------------------
// Lasts exactly as long as the attack animation. The damage comes from the animation event of the bot (bot_zombie.cpp).
ActionResult< CBotAI > CBotAttackMelee::OnStart( CBotAI *me, Action< CBotAI > *priorAction )
{
	me->OnStartMeleeAttack( m_hTarget );

#ifdef BMS_WIN32_SERVER
	float flDuration = me->GetSequenceTimeRemaining();
#else
	float flDuration = CalcMeleeSequenceTimeRemaining( me );
#endif
	m_attackTimer.Start( flDuration );

	return Continue();
}

//-----------------------------------------------------------------------------
CBotAttackMelee::CBotAttackMelee( CBaseEntity *pTarget ) : m_hTarget( pTarget )
{
}

//-----------------------------------------------------------------------------
bool CBotAttackMelee::IsPossible( CBotAI *me, const CKnownEntity *threat )
{
	if ( me->IsCandiateForMeleeAttack( threat ) )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
const char *CBotAttackMelee::GetName( void ) const
{
	return "AttackMelee";
}

#ifndef BMS_WIN32_SERVER
#include "ai_bot_main_action.inl"

//-----------------------------------------------------------------------------
const char *CBotMainAction::GetName( void ) const
{
	return "MainAction";
}
#endif

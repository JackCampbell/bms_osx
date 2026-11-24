//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behaviors: melee attack and the root action.
//
//=============================================================================//

#include "cbase.h"
#include "ai_bot_attack_melee.h"
#include "ai_bot_dead.h"
#include "ai_bot_tactical_monitor.h"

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
#ifdef _MSC_VER
static __declspec(noinline) float __fastcall CalcMeleeSequenceTimeRemaining( CBotAI *me )
#else
static inline float CalcMeleeSequenceTimeRemaining( CBotAI *me )
#endif
{
	return me->SequenceDuration() * ( 1.0 - me->GetCycle() ) * ( 1.0 / me->GetPlaybackRate() );
}

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotAttackMelee::OnStart( CBotAI *me, Action< CBotAI > *priorAction )
{
	me->OnStartMeleeAttack( m_hTarget );

	float flDuration = CalcMeleeSequenceTimeRemaining( me );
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

//-----------------------------------------------------------------------------
EventDesiredResult< CBotAI > CBotMainAction::OnInjured( CBotAI *me, const CTakeDamageInfo &info )
{
	me->GetVisionInterface()->AddKnownEntity( info.GetAttacker() );
	return TryContinue();
}

//-----------------------------------------------------------------------------
const CKnownEntity *CBotMainAction::SelectMoreDangerousThreat( const INextBot *me, const CBaseCombatCharacter *subject, const CKnownEntity *threat1, const CKnownEntity *threat2 ) const
{
	CBotAI *bot = static_cast< CBotAI * >( me->GetEntity() );
	return bot->SelectMoreDangerousThreat( subject, threat1, threat2 );
}

//-----------------------------------------------------------------------------
QueryResultType CBotMainAction::ShouldAttack( const INextBot *me, const CKnownEntity *them ) const
{
	return ANSWER_YES;
}

//-----------------------------------------------------------------------------
Action< CBotAI > *CBotMainAction::InitialContainedAction( CBotAI *me )
{
	return new CBotTacticalMonitor;
}

//-----------------------------------------------------------------------------
EventDesiredResult< CBotAI > CBotMainAction::OnKilled( CBotAI *me, const CTakeDamageInfo &info )
{
	return TryChangeTo( new CBotDead( info ), (EventResultPriorityType)( RESULT_CRITICAL + 1 ), "Dead" );
}

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotMainAction::OnStart( CBotAI *me, Action< CBotAI > *priorAction )
{
	if ( !me->IsAlive() )
		return ChangeTo( new CBotDead, "Dead" );

	CBotAIBody *body = me->GetBodyInterface();
	CBotAILocomotion *mover = me->GetLocomotionInterface();

	mover->Stop();
	mover->SetAcceleration( vec3_origin );
	mover->SetVelocity( vec3_origin );

	if ( !body->IsActivity( ACT_IDLE ) )
	{
		body->StartActivity( ACT_IDLE );
	}

	return Continue();
}

//-----------------------------------------------------------------------------
const char *CBotMainAction::GetName( void ) const
{
	return "MainAction";
}

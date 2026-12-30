//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: attack the current threat.
//
//=============================================================================//

#include "cbase.h"
#include "ai_bot_attack.h"
#include "ai_bot_attack_melee.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotAttack::OnStart( CBotAI *me, Action< CBotAI > *priorAction )
{
	m_path.SetMinLookAheadDistance( me->GetDesiredPathLookAheadRange() );
	return Continue();
}

//-----------------------------------------------------------------------------
// The range is 6000 units for every bot, see CBotAI::GetDesiredEngageRange.
bool CBotAttack::IsPossible( CBotAI *me )
{
	if ( !me->IsMeleeAttacking() )
	{
		const CKnownEntity *threat = me->GetVisionInterface()->GetPrimaryKnownThreat();
		if ( threat != NULL && !threat->IsObsolete() && me->GetIntentionInterface()->ShouldAttack( me, threat ) )
		{
			if ( me->IsRangeLessThan( threat->GetEntity()->GetAbsOrigin(), me->GetDesiredEngageRange() ) )
				return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// head aiming and weapon firing is handled elsewhere - we just need to get into position to fight
ActionResult< CBotAI > CBotAttack::Update( CBotAI *me, float interval )
{
	const CKnownEntity *threat = me->GetVisionInterface()->GetPrimaryKnownThreat();
	if ( threat == NULL || threat->IsObsolete() || !me->GetIntentionInterface()->ShouldAttack( me, threat ) )
	{
		return Done( "No threat" );
	}

	// pursue the threat. if not visible, go to the last known position
	if ( !threat->IsVisibleRecently() || 
		 me->IsRangeGreaterThan( threat->GetEntity()->GetAbsOrigin(), me->GetAttackRange() ) || 
		 !me->IsLineOfFireClear( threat->GetEntity()->EyePosition() ) )
	{
		if ( threat->IsVisibleRecently() )
		{
			CDefaultBotPathCost cost( me, DEFAULT_ROUTE );
			m_chasePath.Update( me, threat->GetEntity(), cost );
		}
		else
		{
			// if we're at the threat's last known position and he's still not visible, we lost him
			m_chasePath.Invalidate();

			if ( me->IsRangeLessThan( threat->GetLastKnownPosition(), 20.0f ) )
			{
				me->GetVisionInterface()->ForgetEntity( threat->GetEntity() );
				return Done( "I lost my target!" );
			}

			// look where we last saw him as we approach
			me->GetBodyInterface()->AimHeadTowards( threat->GetLastKnownPosition() + Vector( 0, 0, HumanEyeHeight ), IBody::IMPORTANT, 0.2f, NULL, "Looking towards where we lost sight of our victim" );

			m_path.Update( me );

			if ( m_repathTimer.IsElapsed() )
			{
				m_repathTimer.Start( RandomFloat( 3.0f, 5.0f ) );	// seconds between new paths

				CDefaultBotPathCost cost( me, DEFAULT_ROUTE );
				m_path.Compute( me, threat->GetLastKnownPosition(), cost );
			}
		}
	}

	CBotAIBody *body = me->GetBodyInterface();

	if ( me->IsRangeLessThan( threat->GetEntity(), me->GetAttackRange() ) )
	{
		if ( CBotAttackMelee::IsPossible( me, threat ) )
		{
			me->GetLocomotionInterface()->FaceTowards( threat->GetEntity()->GetAbsOrigin() );

			if ( !body->IsActivity( ACT_IDLE ) )
			{
				body->StartActivity( ACT_IDLE, IBody::MOTION_CONTROLLED_XY );
			}

			me->SetAbsVelocity( Vector( 0, 0, 0 ) );

			if ( me->FInViewCone( threat->GetEntity()->GetAbsOrigin() ) )
			{
				return SuspendFor( new CBotAttackMelee( threat->GetEntity() ), "Close enough to attack" );
			}

			return Continue();
		}
	}

	if ( !m_path.IsValid() && !m_chasePath.IsValid() )
	{
		if ( !body->IsActivity( ACT_IDLE ) )
		{
			body->StartActivity( ACT_IDLE, IBody::MOTION_CONTROLLED_XY );
		}
	}
	else
	{
		if ( !body->IsActivity( ACT_WALK ) )
		{
			body->StartActivity( ACT_WALK, IBody::MOTION_CONTROLLED_XY );
		}
	}

	return Continue();
}

#ifndef BMS_WIN32_SERVER
//-----------------------------------------------------------------------------
const char *CBotAttack::GetName( void ) const
{
	return "Attack";
}
#endif

#ifdef BMS_WIN32_SERVER
// VC12 places this query next to the bot path cost that calls it.
bool CNavArea::IsInCombat( void ) const
{
	return GetCombatIntensity() > 0.01f;
}
#endif

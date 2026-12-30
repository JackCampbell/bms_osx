//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: roam the map looking for threats.
//
//=============================================================================//

#include "cbase.h"
#include "ai_bot_seek_and_destroy.h"
#include "ai_bot_attack.h"
#include "bm_nav_mesh.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Walks to a random nav area marked PLAYER_BASE (console: nav_mark_game_attribute PLAYER_BASE, then nav_save). On a map
// without such areas bots have no path to follow until they see an enemy.
CBlackMesaNavArea *CBotSeekAndDestroy::ChooseGoalArea( CBotAI *me )
{
	CUtlVector< CBlackMesaNavArea * > goalVector;

	BlackMesaNavMesh()->CollectPlayerBaseAreas( goalVector );

	// pick a new goal
	if ( goalVector.Count() > 0 )
	{
		return goalVector[ RandomInt( 0, goalVector.Count()-1 ) ];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
void CBotSeekAndDestroy::RecomputeSeekPath( CBotAI *me )
{
	m_goalArea = ChooseGoalArea( me );
	if ( m_goalArea )
	{
		CDefaultBotPathCost cost( me, SAFEST_ROUTE );
		m_path.Compute( me, m_goalArea->GetCenter(), cost );
	}
	else
	{
		m_path.Invalidate();
	}
}

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotSeekAndDestroy::OnStart( CBotAI *me, Action< CBotAI > *priorAction )
{
	CBotAIBody *body = me->GetBodyInterface();
	CBotAILocomotion *mover = me->GetLocomotionInterface();

	mover->Stop();
	mover->SetAcceleration( vec3_origin );
	mover->SetVelocity( vec3_origin );

	if ( !body->IsActivity( ACT_IDLE ) )
	{
		body->StartActivity( ACT_IDLE );
	}

	m_path.SetMinLookAheadDistance( me->GetDesiredPathLookAheadRange() );

	RecomputeSeekPath( me );

	if ( m_giveUpTimer.HasStarted() )
	{
		m_giveUpTimer.Reset();
	}

	return Continue();
}

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotSeekAndDestroy::OnResume( CBotAI *me, Action< CBotAI > *interruptingAction )
{
	RecomputeSeekPath( me );
	return Continue();
}

//-----------------------------------------------------------------------------
EventDesiredResult< CBotAI > CBotSeekAndDestroy::OnStuck( CBotAI *me )
{
	RecomputeSeekPath( me );
	return TryContinue();
}

//-----------------------------------------------------------------------------
EventDesiredResult< CBotAI > CBotSeekAndDestroy::OnMoveToSuccess( CBotAI *me, const Path *path )
{
	RecomputeSeekPath( me );
	return TryContinue();
}

//-----------------------------------------------------------------------------
EventDesiredResult< CBotAI > CBotSeekAndDestroy::OnMoveToFailure( CBotAI *me, const Path *path, MoveToFailureType reason )
{
	RecomputeSeekPath( me );
	return TryContinue();
}

//-----------------------------------------------------------------------------
CBotSeekAndDestroy::CBotSeekAndDestroy( float duration )
{
	if ( duration > FLT_EPSILON )
	{
		m_giveUpTimer.Start( duration );
	}
}

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotSeekAndDestroy::Update( CBotAI *me, float interval )
{
	if ( m_giveUpTimer.HasStarted() && m_giveUpTimer.IsElapsed() )
	{
		return Done( "Behavior duration elapsed" );
	}

	if ( CBotAttack::IsPossible( me ) )
	{
		return SuspendFor( new CBotAttack, "Going after an enemy" );
	}

	// move towards our seek goal
	m_path.Update( me );

	CBotAIBody *body = me->GetBodyInterface();
	if ( !body->IsActivity( ACT_WALK ) )
	{
		body->StartActivity( ACT_WALK, IBody::MOTION_CONTROLLED_XY );
	}

	if ( !m_path.IsValid() && m_repathTimer.IsElapsed() )
	{
		m_repathTimer.Start( 1.0f );

		RecomputeSeekPath( me );
	}

	return Continue();
}

//-----------------------------------------------------------------------------
const char *CBotSeekAndDestroy::GetName( void ) const
{
	return "SeekAndDestroy";
}

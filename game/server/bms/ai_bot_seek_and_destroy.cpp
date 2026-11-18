//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: roam the map looking for threats.
//
//=============================================================================//

#include "cbase.h"
#include "ai_bot_seek_and_destroy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
CBlackMesaNavArea *CBotSeekAndDestroy::ChooseGoalArea( CBotAI *me )
{
	return NULL;
}

//-----------------------------------------------------------------------------
void CBotSeekAndDestroy::RecomputeSeekPath( CBotAI *me )
{
	m_goalArea = ChooseGoalArea( me );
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
	if ( duration > 0.0f )
	{
		m_giveUpTimer.Start( duration );
	}
}

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotSeekAndDestroy::Update( CBotAI *me, float interval )
{
	return Continue();
}

//-----------------------------------------------------------------------------
const char *CBotSeekAndDestroy::GetName( void ) const
{
	return "SeekAndDestroy";
}

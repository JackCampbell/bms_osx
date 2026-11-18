//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Body component of the BotAI bots
//
//=============================================================================//

#include "cbase.h"
#include "BotAI.h"
#include "BotAIBody.h"
#include "animation.h"
#include "datacache/imdlcache.h"
#include "activitylist.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar NextBotMove( "nb_move", "1", FCVAR_CHEAT );
ConVar NextBotTouchTriggerDelay( "nb_touch_trigger_delay", "0.5", FCVAR_CHEAT, "Time between trigger tests for bots. This is throttled for perf reasons." );

CBotAIBody::~CBotAIBody()
{
}

float CBotAIBody::GetHullWidth( void ) const
{
	return m_flHullWidth;
}

float CBotAIBody::GetHullHeight( void ) const
{
	switch ( GetActualPosture() )
	{
	case CROUCH:
	case SIT:
		return m_flCrouchHullHeight;

	case LIE:
		return m_flLieHullHeight;
	}

	return m_flStandHullHeight;
}

float CBotAIBody::GetStandHullHeight( void ) const
{
	return m_flStandHullHeight;
}

float CBotAIBody::GetCrouchHullHeight( void ) const
{
	return m_flCrouchHullHeight;
}

const Vector &CBotAIBody::GetHullMins( void ) const
{
	m_hullMins.x = -m_flHullWidth * 0.5f;
	m_hullMins.y = m_hullMins.x;
	m_hullMins.z = 0.0f;

	return m_hullMins;
}

const Vector &CBotAIBody::GetHullMaxs( void ) const
{
	m_hullMaxs.x = 0.5f * m_flHullWidth;
	m_hullMaxs.y = m_hullMaxs.x;
	m_hullMaxs.z = CBotAIBody::GetHullHeight();

	return m_hullMaxs;
}

int CBotAIBody::SelectAnimationSequence( Activity act ) const
{
	return ::SelectWeightedSequence( m_pBot->GetModelPtr(), act, m_pBot->GetSequence() );
}

void CBotAIBody::OnModelChanged( void )
{
	IBody::OnModelChanged();

	CBotAI *me = static_cast< CBotAI * >( GetBot()->GetEntity() );
	if ( me )
	{
		m_moveYawPoseParameter = me->LookupPoseParameter( me->GetModelPtr(), "move_yaw" );
	}
	else
	{
		m_moveYawPoseParameter = -1;
	}
}

void CBotAIBody::Reset( void )
{
	MDLCACHE_CRITICAL_SECTION();

	m_pBot = static_cast< CBotAI * >( GetBot()->GetEntity() );

	const float halfWidth = 0.5f * m_flHullWidth;
	Vector mins( -halfWidth, -halfWidth, 0.0f );
	Vector maxs( halfWidth, halfWidth, m_flStandHullHeight );
	GetBot()->GetEntity()->SetCollisionBounds( mins, maxs );

	m_currentActivity = ACT_IDLE;
	m_desiredActivity = ACT_IDLE;
	m_iSequence = 1;
	m_activityFlags = 0;
	m_desiredActivityFlags = 1;

	float flStagger = m_pBot->entindex() * 0.1f;
	m_touchTriggerTimer.Start( flStagger - floor( flStagger ) );

	m_lastTouchPos = m_pBot->GetPosition();
	m_moveYawPoseParameter = -1;
}

bool CBotAIBody::StartActivity( Activity act, unsigned int flags )
{
	// don't interrupt a non-interruptible activity
	if ( HasActivityType( ACTIVITY_UNINTERRUPTIBLE ) )
	{
		GetBot()->DebugConColorMsg( NEXTBOT_ANIMATION, Color( 255, 0, 0, 255 ), "IBody::StartActivity %s failed, current activity %s is ACTIVITY_UNINTERRUPTIBLE\n", ActivityList_NameForIndex( act ), ActivityList_NameForIndex( m_currentActivity ) );
		return false;
	}

	if ( m_currentActivity == ACT_GLIDE )
	{
		ILocomotion *mover = GetBot()->GetLocomotionInterface();
		if ( mover && !mover->IsOnGround() && !mover->IsUsingLadder() )
		{
			GetBot()->DebugConColorMsg( NEXTBOT_ANIMATION, Color( 255, 0, 0, 255 ), "IBody::StartActivity failed, actor is falling\n" );
			return false;
		}
	}

	MDLCACHE_CRITICAL_SECTION();

	m_iSequence = ::SelectWeightedSequence( m_pBot->GetModelPtr(), act, m_pBot->GetSequence() );
	if ( m_iSequence == ACT_INVALID )
	{
		GetBot()->DebugConColorMsg( NEXTBOT_ANIMATION, Color( 255, 0, 0, 255 ), "IBody::StartActivity failed, activity not available\n" );
		return false;
	}

	if ( m_currentActivity != ACT_INVALID )
	{
		GetBot()->OnAnimationActivityInterrupted( m_currentActivity );
	}

	m_pBot->SetPlaybackRate( 1.0f );
	m_pBot->ResetSequence( m_iSequence );
	m_pBot->SetCycle( 0.0f );
	m_pBot->ResetSequenceInfo();

	m_activityFlags = flags;
	m_currentActivity = act;

	if ( act != ACT_LAND && act != ACT_GLIDE && !( flags & ACTIVITY_TRANSITORY ) )
	{
		m_desiredActivity = act;
		m_desiredActivityFlags = flags;
	}

	return true;
}

void CBotAIBody::OnLandOnGround( CBaseEntity *ground )
{
	if ( !HasActivityType( MOTION_CONTROLLED_Z ) )
	{
		CBotAIBody::StartActivity( m_desiredActivity, m_desiredActivityFlags );
	}
}

bool CBotAIBody::SetPosition( const Vector &pos )
{
	VPROF( "CBotAIBody::SetPosition" );

	if ( NextBotMove.GetBool() )
	{
		if ( m_touchTriggerTimer.IsElapsed() )
		{
			if ( !m_touchTriggerTimer.HasStarted() )
			{
				m_lastTouchPos = pos;
			}

			m_touchTriggerTimer.Start( NextBotTouchTriggerDelay.GetFloat() );

			m_pBot->PhysicsTouchTriggers( &m_lastTouchPos );
			m_lastTouchPos = pos;
		}

		m_pBot->SetAbsOrigin( pos );
	}

	return true;
}

CBotAIBody::CBotAIBody( const SBotAIBodyParams &params ) : IBody( params.m_pBot ),
	m_pBot( NULL ),
	m_lastTouchPos( vec3_invalid ),
	m_flHullWidth( params.m_flHullWidth ),
	m_flLieHullHeight( params.m_flLieHullHeight ),
	m_flStandHullHeight( params.m_flStandHullHeight ),
	m_flCrouchHullHeight( params.m_flCrouchHullHeight )
{
}

void CBotAIBody::OnYawUpdate( float flYaw )
{
	int iMoveYaw = m_moveYawPoseParameter;
	if ( iMoveYaw == -1 )
		return;

	float flDelta = AngleDiff( flYaw, m_pBot->GetLocalAngles().y );
	m_pBot->SetPoseParameter( iMoveYaw, flDelta );
}

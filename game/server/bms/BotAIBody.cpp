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

ConVar NextBotMove( "nb_move", "1", FCVAR_CHEAT );		// 0: bots stay in place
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
	m_pBot->SetSequence( m_iSequence );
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

// Activities started with MOTION_CONTROLLED_XY move the bot by the motion in the animation, so its walking speed is the
// one of the animation and not the one given to the locomotion.
void CBotAIBody::Update( void )
{
	VPROF_BUDGET( "CBotAIBody::Update", "NextBotExpensive" );

	float flInterval = GetUpdateInterval();
	ILocomotion *mover = GetBot()->GetLocomotionInterface();

	if ( HasActivityType( MOTION_CONTROLLED_XY | MOTION_CONTROLLED_Z ) )
	{
		bool bFinished;
		Vector vecPos;
		QAngle angAngles;
		if ( m_pBot->GetIntervalMovement( flInterval, bFinished, vecPos, angAngles ) )
		{
			Vector vecOrigin = m_pBot->GetAbsOrigin();
			Vector vecVelocity = ( vecPos - vecOrigin ) / flInterval;

			if ( !HasActivityType( MOTION_CONTROLLED_XY ) )
			{
				vecVelocity.x = m_pBot->GetAbsVelocity().x;
				vecVelocity.y = m_pBot->GetAbsVelocity().y;
			}

			if ( !HasActivityType( MOTION_CONTROLLED_Z ) )
			{
				vecVelocity.z = m_pBot->GetAbsVelocity().z;
			}

			m_pBot->SetAbsVelocity( vecVelocity );

			QAngle newAngles = m_pBot->GetLocalAngles();
			newAngles.y = angAngles.y;
			m_pBot->SetLocalAngles( newAngles );

			ILocomotion *loco = GetBot()->GetLocomotionInterface();
			if ( loco && !vecVelocity.IsZero() )
			{
				loco->DriveTo( vecPos );
			}
		}
	}

	if ( !mover->IsOnGround() && !mover->IsUsingLadder() && m_pBot->GetAbsVelocity().z < -5.0f )
	{
		CBotAIBody::StartActivity( ACT_GLIDE );
	}

	if ( m_pBot->IsSequenceFinished() && !m_pBot->SequenceLoops() )
	{
		Activity act = m_currentActivity;
		if ( act == ACT_LAND )
		{
			m_currentActivity = ACT_INVALID;
			m_activityFlags = 0;
			CBotAIBody::StartActivity( m_desiredActivity, m_desiredActivityFlags );
		}
		else
		{
			if ( act == ACT_INVALID )
			{
				act = m_pBot->GetSequenceActivity( m_pBot->GetSequence() );
			}

			m_currentActivity = ACT_INVALID;
			m_activityFlags = 0;
			GetBot()->OnAnimationActivityComplete( act );
		}
	}

	if ( HasActivityType( ENTINDEX_PLAYBACK_RATE ) )
	{
		m_pBot->SetPlaybackRate( RemapVal( FastCos( m_pBot->entindex() ), -1.0f, 1.0f, 0.9f, 1.1f ) );
	}

	float flSpeed = m_pBot->GetAbsVelocity().Length();
	float flGroundSpeed = m_pBot->m_flGroundSpeed;

	if ( !HasActivityType( ENTINDEX_PLAYBACK_RATE ) &&
		( HasActivityType( MOTION_CONTROLLED_XY ) || flGroundSpeed >= flSpeed || flGroundSpeed <= 0.0f || !mover->IsOnGround() ) )
	{
		m_pBot->SetPlaybackRate( 1.0f );
	}
	else
	{
		m_pBot->SetPlaybackRate( clamp( flSpeed / flGroundSpeed, -4.0f, 12.0f ) );
	}

	m_pBot->StudioFrameAdvanceManual( flInterval );
	m_pBot->DispatchAnimEvents( m_pBot );
}

void CBotAIBody::OnYawUpdate( float flYaw )
{
	int iMoveYaw = m_moveYawPoseParameter;
	if ( iMoveYaw == -1 )
		return;

#ifdef _MSC_VER
	QAngle ang = m_pBot->GetLocalAngles();
	float flDelta = AngleDiff( flYaw, ang.y );
#else
	float flDelta = AngleDiff( flYaw, m_pBot->GetLocalAngles().y );
#endif
	m_pBot->SetPoseParameter( iMoveYaw, flDelta );
}

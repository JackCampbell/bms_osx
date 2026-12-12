//-----------------------------------------------------------------------------
// CAI_MotorTracks
//-----------------------------------------------------------------------------
int ACT_GESTURE_RIGHT_FORWARD;
int ACT_GESTURE_LEFT_FORWARD;
int ACT_GESTURE_RIGHT_BACKWARD;
int ACT_GESTURE_LEFT_BACKWARD;

void CAI_MotorTracks::ResetMoveCalculations()
{
	m_flLeftTrackRate = 0;
	m_flRightTrackRate = 0;
	m_flLeftTurnRate = 0;
	m_flRightTurnRate = 0;
	UpdateMovementGestures();
}

CAI_MotorTracks::CAI_MotorTracks( CAI_BaseNPC *pOuter ) : CAI_Motor( pOuter )
{
}

void CAI_MotorTracks::UpdateMovementGestures()
{
	float flRight = clamp( m_flRightTurnRate + m_flRightTrackRate, -1.0f, 1.0f );
	if ( flRight >= 0 )
	{
		GetOuter()->RemoveGesture( (Activity)ACT_GESTURE_RIGHT_BACKWARD );
		GetOuter()->SetLayerPlaybackRate( GetOrCreateLayer( (Activity)ACT_GESTURE_RIGHT_FORWARD ), flRight );
	}
	else
	{
		GetOuter()->RemoveGesture( (Activity)ACT_GESTURE_RIGHT_FORWARD );
		GetOuter()->SetLayerPlaybackRate( GetOrCreateLayer( (Activity)ACT_GESTURE_RIGHT_BACKWARD ), -flRight );
	}

	float flLeft = clamp( m_flLeftTurnRate + m_flLeftTrackRate, -1.0f, 1.0f );
	if ( flLeft >= 0 )
	{
		GetOuter()->RemoveGesture( (Activity)ACT_GESTURE_LEFT_BACKWARD );
		GetOuter()->SetLayerPlaybackRate( GetOrCreateLayer( (Activity)ACT_GESTURE_LEFT_FORWARD ), flLeft );
	}
	else
	{
		GetOuter()->RemoveGesture( (Activity)ACT_GESTURE_LEFT_FORWARD );
		GetOuter()->SetLayerPlaybackRate( GetOrCreateLayer( (Activity)ACT_GESTURE_LEFT_BACKWARD ), -flLeft );
	}

	if ( flLeft == 0 && flRight == 0 )
		StopMovingSounds();
	else
		PlayMovingSounds();
}

void CAI_MotorTracks::UpdateYaw( int speed )
{
	if ( IsYawLocked() )
		return;

	GetOuter()->SetUpdatedYaw();

	float yawSpeed = ( speed < 0 ) ? GetYawSpeed() : speed;

	float flMaxYawSpeed = GetOuter()->MaxYawSpeed();
#ifdef _MSC_VER
	float flLastThink = GetOuter()->GetLastThink();
	float dt = gpGlobals->curtime - flLastThink;
	float newYaw = AI_ClampYaw( yawSpeed, GetLocalAngles().y, GetIdealYaw(), dt );
	QAngle angles( 0, newYaw, 0 );
	SetLocalAngles( angles );
#else
	float newYaw = AI_ClampYaw( yawSpeed, GetLocalAngles().y, GetIdealYaw(), gpGlobals->curtime - GetOuter()->GetLastThink() );
	SetLocalAngles( QAngle( 0, newYaw, 0 ) );
#endif

	if ( GetOuter()->FacingIdeal() )
	{
		m_flLeftTurnRate = 0;
		m_flRightTurnRate = 0;
	}
	else
	{
		float flRate = ( yawSpeed / flMaxYawSpeed ) * 0.45f;
		if ( DeltaIdealYaw() <= 0 )
		{
			m_flRightTurnRate = -flRate;
			m_flLeftTurnRate = flRate;
		}
		else
		{
			m_flRightTurnRate = flRate;
			m_flLeftTurnRate = -flRate;
		}
	}

	UpdateMovementGestures();
}

int CAI_MotorTracks::GetOrCreateLayer( Activity activity )
{
	int iLayer = GetOuter()->FindGestureLayer( activity );
	if ( iLayer == -1 )
	{
		iLayer = GetOuter()->AddGesture( activity );
		GetOuter()->SetLayerDuration( iLayer, FLT_MAX );
		GetOuter()->SetLayerLooping( iLayer, true );
	}
	return iLayer;
}

AIMotorMoveResult_t CAI_MotorTracks::MoveGroundExecute( const AILocalMoveGoal_t &move, AIMoveTrace_t *pTraceResult )
{
	AIMotorMoveResult_t result = BaseClass::MoveGroundExecute( move, pTraceResult );
	float flRate = ( result == AIMR_CHANGE_TYPE ) ? 0.8f : 0.0f;
	m_flLeftTrackRate = flRate;
	m_flRightTrackRate = flRate;
	UpdateMovementGestures();
	return result;
}

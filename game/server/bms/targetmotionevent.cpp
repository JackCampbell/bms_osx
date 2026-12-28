//========= Copyright Crowbar Collective, All rights reserved. ============//

#include "cbase.h"
#include "targetmotionevent.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CBaseEntity *CTargetMotionEvent::GetMotionTarget()
{
	return m_hMotionTarget;
}

void CTargetMotionEvent::SetMotionTarget( CBaseEntity *pTarget )
{
	m_hMotionTarget = pTarget;
}

IMotionEvent::simresult_e CTargetMotionEvent::Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular )
{
	if ( pObject )
	{
		CBaseEntity *pTarget = GetMotionTarget();

		Vector vecVelocity, vecPosition;
		QAngle angAngles;
		AngularImpulse angVelocity;
		pObject->GetVelocity( &vecVelocity, &angVelocity );
		pObject->GetPosition( &vecPosition, &angAngles );

		float flInvDeltaTime = 1.0f / deltaTime;

		if ( pTarget == NULL )
		{
			AngleVectors( angAngles, &linear );
		}
		else
		{
			Vector vecTarget = pTarget->BodyTarget( vecPosition );
			Vector vecDir = vecVelocity;
			vecDir.NormalizeInPlace();
			Vector vecDelta = vecTarget - vecPosition;

			if ( m_flAngularPrecision != 0.0f )
			{
				QAngle angDelta;
				VectorAngles( vecDelta, angDelta );
				float flRoll = angVelocity.x * m_flAngularPrecision + angAngles.z;
				angular.x = AngleDiff( angDelta.z, flRoll ) * flInvDeltaTime;
				float flPitch = angVelocity.y * m_flAngularPrecision + angAngles.x;
				angular.y = AngleDiff( angDelta.x, flPitch ) * flInvDeltaTime;
				float flYaw = angVelocity.z * m_flAngularPrecision + angAngles.y;
				angular.z = AngleDiff( angDelta.y, flYaw ) * flInvDeltaTime;
			}

			vecDelta = vecDelta * m_flLinearPrecision + vecDir * ( 1.0f - m_flLinearPrecision );
			VectorNormalize( vecDelta );
			linear = vecDelta;
		}

		float flAirSpeed = m_flAirSpeed;
		linear.x = linear.x * flAirSpeed - vecVelocity.x;
		linear.y = linear.y * flAirSpeed - vecVelocity.y;
		linear.z = linear.z * flAirSpeed - vecVelocity.z;

		if ( m_bEnableNoise )
		{
			if ( m_flGaussianNoise != 0.0f )
			{
				linear += RandomVector( -m_flGaussianNoise, m_flGaussianNoise );
			}

			if ( m_flSpiralNoise_Mag != 0.0f && m_flSpiralNoise_Amp != 0.0f )
			{
				linear.x += m_flSpiralNoise_Mag * sin( m_flSpiralNoise_Amp * gpGlobals->curtime + m_flSpiralNoise_Offset );
				linear.y += m_flSpiralNoise_Mag * cos( m_flSpiralNoise_Amp * gpGlobals->curtime + m_flSpiralNoise_Offset );
				linear.z -= m_flSpiralNoise_Mag * cos( m_flSpiralNoise_Amp * gpGlobals->curtime + m_flSpiralNoise_Offset );
			}
		}

		float flSpeed = VectorNormalize( linear );
		linear *= min( m_flAirSpeed, flSpeed );
		linear *= flInvDeltaTime;

		return SIM_GLOBAL_ACCELERATION;
	}

	return SIM_NOTHING;
}

CTargetMotionEvent::CTargetMotionEvent()
	: m_flAirSpeed( 100.0f ),
	m_flLinearPrecision( 1.0f ),
	m_flAngularPrecision( 0.1f ),
	m_flGaussianNoise( 0.0f ),
	m_flSpiralNoise_Mag( 0.0f ),
	m_flSpiralNoise_Amp( 0.0f ),
	m_flSpiralNoise_Offset( 0.0f )
{
}

void CTargetMotionEvent::SetAirSpeed( float flSpeed )
{
	m_flAirSpeed = flSpeed;
}

void CTargetMotionEvent::SetHomingLinearPrecision( float flPrecision )
{
	m_flLinearPrecision = clamp( flPrecision, 0.0f, 1.0f );
}

void CTargetMotionEvent::SetHomingAngularPrecision( float flPrecision )
{
	m_flAngularPrecision = clamp( flPrecision, 0.0f, 1.0f );
}

void CTargetMotionEvent::SetGaussianNoise( float flNoise )
{
	m_flGaussianNoise = flNoise;
}

void CTargetMotionEvent::SetSpiralNoise( float flMagnitude, float flAmplitude, float flOffset )
{
	m_flSpiralNoise_Mag = flMagnitude;
	m_flSpiralNoise_Amp = flAmplitude;
	m_flSpiralNoise_Offset = flOffset;
}

void CTargetMotionEvent::EnableNoise( bool bEnable )
{
	m_bEnableNoise = bEnable;
}

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_SIMPLE_DATADESC( CTargetMotionEvent )
	DEFINE_FIELD( m_hMotionTarget, FIELD_EHANDLE ),	// +0x24
	DEFINE_FIELD( m_flAirSpeed, FIELD_FLOAT ),	// +0x4
	DEFINE_FIELD( m_flLinearPrecision, FIELD_FLOAT ),	// +0x8
	DEFINE_FIELD( m_flGaussianNoise, FIELD_FLOAT ),	// +0x10
	DEFINE_FIELD( m_flSpiralNoise_Mag, FIELD_FLOAT ),	// +0x14
	DEFINE_FIELD( m_flSpiralNoise_Amp, FIELD_FLOAT ),	// +0x18
	DEFINE_FIELD( m_flSpiralNoise_Offset, FIELD_FLOAT ),	// +0x1c
	DEFINE_FIELD( m_bEnableNoise, FIELD_BOOLEAN ),	// +0x20
END_DATADESC()

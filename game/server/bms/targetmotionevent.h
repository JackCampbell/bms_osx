//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Steers a physics object towards an entity. Only used by crashing helicopters (ai_basehelicopter.cpp).
//
//=============================================================================//

#ifndef TARGETMOTIONEVENT_H
#define TARGETMOTIONEVENT_H
#ifdef _WIN32
#pragma once
#endif

#include "vphysics_interface.h"

class CBaseEntity;

class CTargetMotionEvent : public IMotionEvent
{
public:
	DECLARE_CLASS_NOBASE( CTargetMotionEvent );
	DECLARE_SIMPLE_DATADESC();

	CTargetMotionEvent();

	virtual simresult_e Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular );
	virtual void SetMotionTarget( CBaseEntity *pTarget );
	virtual CBaseEntity *GetMotionTarget();

	void SetAirSpeed( float flSpeed );
	// 0 to 1: how fast it bends towards the target. 0 keeps going straight, 1 goes there directly.
	void SetHomingLinearPrecision( float flPrecision );
	void SetHomingAngularPrecision( float flPrecision );
	// Nothing calls the noise functions, so the noise is always off.
	void SetGaussianNoise( float flNoise );
	void SetSpiralNoise( float flMagnitude, float flAmplitude, float flOffset );
	void EnableNoise( bool bEnable );

protected:
	float	m_flAirSpeed;	// 0x4
	float	m_flLinearPrecision;	// 0x8
	float	m_flAngularPrecision;	// 0xc
	float	m_flGaussianNoise;	// 0x10
	float	m_flSpiralNoise_Mag;	// 0x14
	float	m_flSpiralNoise_Amp;	// 0x18
	float	m_flSpiralNoise_Offset;	// 0x1c
	bool	m_bEnableNoise;	// 0x20
	char	m_pad_21[3];
	EHANDLE	m_hMotionTarget;	// 0x24
};

#endif // TARGETMOTIONEVENT_H

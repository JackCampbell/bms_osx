//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Rotor wash component for helicopters (pushes physics objects, kicks up dust).
//
//=============================================================================//

#ifndef AI_ROTORWASH_H
#define AI_ROTORWASH_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_component.h"
#include "ai_motor.h"
#include "utlvector.h"

struct washentity_t
{
	DECLARE_DATADESC();

	EHANDLE		hEntity;
	float		flWashStartTime;
};

// Wind of npc_apache and npc_osprey: dust on the ground, swinging ropes and light physics objects blown about.
class CAI_RotorWash : public CAI_Component
{
	DECLARE_CLASS( CAI_RotorWash, CAI_Component );

public:
	DECLARE_SIMPLE_DATADESC();

	CAI_RotorWash();
	~CAI_RotorWash();

	void	Init( CAI_BaseNPC *pOuter );
	void	SetRadius( float flRadius );
	void	SetPushForce( float flPushForce, float flPushForceMax );
	void	StartRotorWash( void );
	void	StopRotorWash( void );
	void	Transmit( CCheckTransmitInfo *pInfo, bool bAlways );
	void	Update( void );

private:
	bool	DidPush( washentity_t *pWash, const Vector &vecForce );
	void	PhysicsPush( void );

	EHANDLE						m_hRotorWash;				// +0x08
	CUtlVector<washentity_t>	m_hEntitiesPushedByWash;	// +0x0c
	float						m_flEntSearchTime;			// +0x20
	float						m_flRadius;					// +0x24
	float						m_flPushForce;				// +0x28
	float						m_flPushForceMax;			// +0x2c
};

// Movement gesture activities shared by the tracked vehicles.
extern int ACT_GESTURE_RIGHT_FORWARD;
extern int ACT_GESTURE_LEFT_FORWARD;
extern int ACT_GESTURE_RIGHT_BACKWARD;
extern int ACT_GESTURE_LEFT_BACKWARD;

//-----------------------------------------------------------------------------
// Motor for tracked vehicles: turns in place and plays per-track gestures.
//-----------------------------------------------------------------------------
class CAI_MotorTracks : public CAI_Motor
{
	DECLARE_CLASS( CAI_MotorTracks, CAI_Motor );

public:
	CAI_MotorTracks( CAI_BaseNPC *pOuter );

	virtual void	ResetMoveCalculations();
	virtual void	UpdateYaw( int speed );
	virtual float	GetSequenceGroundSpeed( int iSequence ) { return GetIdealSpeed(); }
	virtual AIMotorMoveResult_t MoveGroundExecute( const AILocalMoveGoal_t &move, AIMoveTrace_t *pTraceResult );

	virtual void	StopMovingSounds() {}
	virtual void	PlayMovingSounds() {}

	void			UpdateMovementGestures();
	int				GetOrCreateLayer( Activity activity );

protected:
	float			m_flRightTrackRate;		// +0x60
	float			m_flLeftTrackRate;		// +0x64
	float			m_flRightTurnRate;		// +0x68
	float			m_flLeftTurnRate;		// +0x6c
};

#endif // AI_ROTORWASH_H

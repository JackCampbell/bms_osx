//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Xen tentacle
//
//=============================================================================//

#ifndef NPC_TENTACLE_H
#define NPC_TENTACLE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"
#include "physics_bone_follower.h"

class CNPC_Tentacle : public CAI_BaseNPC
{
	DECLARE_CLASS( CNPC_Tentacle, CAI_BaseNPC );

public:
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

	CNPC_Tentacle() :
		m_flInitialYaw( 0 ),
		m_flMaxYaw( 0 ),
		m_flNextLevelChange( 0 ),
		m_flNextSong( 0 ),
		m_flNextSweep( 0 ),
		m_flNextGrenadeInteruptCheck( 0 ),
		m_iLevel( 0 )
	{
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual bool	CreateVPhysics( void );
	virtual void	UpdateOnRemove( void );

	virtual Class_T	Classify( void );
	virtual int		GetSoundInterests( void );
	virtual float	HearingSensitivity( void );
	virtual float	MaxYawSpeed( void );
	virtual bool	QueryHearSound( CSound *pSound );
	virtual bool	ShouldAttractAutoAim( CBaseEntity *pAimingEnt );

	virtual Vector	EyePosition( void );
	virtual Vector	BodyTarget( const Vector &posSrc, bool bNoisy = true );

	virtual void	HandleAnimEvent( animevent_t *pEvent );
	virtual void	RunAI( void );
	virtual int		SelectSchedule( void );
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );
	virtual void	BuildScheduleTestBits( void );

	virtual void	DrawDebugGeometryOverlays( void );

	virtual float	GetZFromLevel( int iLevel ) const;
	int				GetLevelFromDeltaZ( float flDeltaZ ) const;
	static float	VecToYaw( const Vector &vecDir );

protected:
	enum
	{
		SCHED_TENTACLE_REACT_TO_SOUND = LAST_SHARED_SCHEDULE,
		SCHED_TENTACLE_ATTACK_RANDOM,
		SCHED_TENTACLE_IDLE,
		NEXT_SCHEDULE,
	};

	enum
	{
		TASK_TENTACLE_ATTACK_SAVEPOSITION = LAST_SHARED_TASK,
		TASK_TENTACLE_RANDOM_SAVEPOSITION,
		TASK_TENTACLE_IDLE,
		NEXT_TASK,
	};

	float	m_flInitialYaw;
	float	m_flMaxYaw;
	float	m_flNextLevelChange;
	float	m_flNextSong;
	float	m_flNextSweep;
	float	m_flNextGrenadeInteruptCheck;
	int		m_iLevel;

	CBoneFollowerManager	m_BoneFollowerManager;
};

#endif // NPC_TENTACLE_H

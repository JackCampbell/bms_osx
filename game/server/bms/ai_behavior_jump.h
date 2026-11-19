//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_JUMP_H
#define AI_BEHAVIOR_JUMP_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_JumpBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_JumpBehavior, CAI_SimpleBehavior );
	DECLARE_DATADESC();

public:
	CAI_JumpBehavior();

	virtual const char *GetName() { return "Jump"; }

	virtual int SelectSchedule( void );
	virtual void RunTask( const Task_t *pTask );
	virtual bool CanSelectSchedule( void );
	virtual void GatherConditionsNotActive( void );
	bool Jump( const Vector *pvecTarget );
	virtual void StartTask( const Task_t *pTask );

	void SetJumpRange( float flRange ) { m_flJumpRange = flRange; }
	void SetJumpSpeed( float flSpeed ) { m_flJumpSpeed = flSpeed; }

	enum
	{
		SCHED_JUMP_TO_ENEMY = BaseClass::NEXT_SCHEDULE,
		SCHED_JUMP_TO_TARGET,
		SCHED_JUMP_FORWARD,
		NEXT_SCHEDULE,

		TASK_JUMP_TO_ENEMY = BaseClass::NEXT_TASK,
		TASK_JUMP_TO_TARGET,
		TASK_JUMP_FORWARD,
		NEXT_TASK,

		COND_CAN_JUMP = BaseClass::NEXT_CONDITION,
		NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
	float	m_flJumpRange;
	float	m_flJumpSpeed;
};

#endif // AI_BEHAVIOR_JUMP_H

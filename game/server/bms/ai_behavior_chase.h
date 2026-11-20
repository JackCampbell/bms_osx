//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_CHASE_H
#define AI_BEHAVIOR_CHASE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_ChaseBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_ChaseBehavior, CAI_SimpleBehavior );
	DECLARE_DATADESC();

public:
	CAI_ChaseBehavior() : m_bIsActive( false ) {}

	virtual const char *GetName() { return "Chase"; }

	virtual int SelectSchedule( void );
	virtual void StartTask( const Task_t *pTask );
	virtual void RunTask( const Task_t *pTask );
	virtual bool CanSelectSchedule( void );
	void SetActive( bool bActive );

	enum
	{
		SCHED_CHASE = BaseClass::NEXT_SCHEDULE,
		NEXT_SCHEDULE,

		TASK_GET_CHASE_PATH = BaseClass::NEXT_TASK,
		NEXT_TASK,

		NEXT_CONDITION = BaseClass::NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
	bool	m_bIsActive;
};

#endif // AI_BEHAVIOR_CHASE_H

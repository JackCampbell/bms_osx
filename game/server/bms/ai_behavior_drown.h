//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_DROWN_H
#define AI_BEHAVIOR_DROWN_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_DrowningBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_DrowningBehavior, CAI_SimpleBehavior );

public:
	virtual const char *GetName() { return "Drowning"; }

	virtual bool CanSelectSchedule( void );
	virtual int SelectSchedule( void );
	virtual void GatherConditionsNotActive( void );
	virtual void StartTask( const Task_t *pTask );
	virtual void RunTask( const Task_t *pTask );

	enum
	{
		SCHED_DROWN = BaseClass::NEXT_SCHEDULE,
		SCHED_DROWN_FAIL,
		NEXT_SCHEDULE,

		TASK_DROWN = BaseClass::NEXT_TASK,
		NEXT_TASK,

		NEXT_CONDITION = BaseClass::NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
};

#endif // AI_BEHAVIOR_DROWN_H

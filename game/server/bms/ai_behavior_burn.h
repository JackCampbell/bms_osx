//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_BURN_H
#define AI_BEHAVIOR_BURN_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_BurningBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_BurningBehavior, CAI_SimpleBehavior );

public:
	virtual const char *GetName() { return "Burning"; }

	virtual bool CanSelectSchedule( void );
	virtual int SelectSchedule( void );
	virtual void GatherConditionsNotActive( void );
	virtual void StartTask( const Task_t *pTask );
	virtual Activity NPC_TranslateActivity( Activity activity );

	enum
	{
		SCHED_BURN = BaseClass::NEXT_SCHEDULE,
		NEXT_SCHEDULE,

		TASK_DROP_WEAPON = BaseClass::NEXT_TASK,
		NEXT_TASK,

		NEXT_CONDITION = BaseClass::NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
};

#endif // AI_BEHAVIOR_BURN_H

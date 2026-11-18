//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_EAT_H
#define AI_BEHAVIOR_EAT_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_EatBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_EatBehavior, CAI_SimpleBehavior );
	DECLARE_DATADESC();

public:
	virtual const char *GetName() { return "Eat"; }

	virtual void HandleAnimEvent( animevent_t *pEvent );
	virtual void StartTask( const Task_t *pTask );
	virtual int SelectSchedule( void );
	virtual void RunTask( const Task_t *pTask );
	void CheckForCorpses( void );
	virtual bool CanSelectSchedule( void );

	enum
	{
		SCHED_EAT_CORPSE = BaseClass::NEXT_SCHEDULE,
		SCHED_EAT_FOOD,
		NEXT_SCHEDULE,

		TASK_GET_PATH_TO_CORPSE = BaseClass::NEXT_TASK,
		TASK_EAT_CORPSE,
		TASK_SET_NEXT_SNIFF,
		NEXT_TASK,

		COND_FOUND_CORPSE = BaseClass::NEXT_CONDITION,
		COND_SMELL_FOOD,
		NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
	EHANDLE	m_hCorpse;
	float	m_flNextCorpseSniff;
};

#endif // AI_BEHAVIOR_EAT_H

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_MAKECOVER_H
#define AI_BEHAVIOR_MAKECOVER_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_MakeCover : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_MakeCover, CAI_SimpleBehavior );
	DECLARE_DATADESC();

public:
	CAI_MakeCover();
	virtual ~CAI_MakeCover();

	virtual const char *GetName() { return "MakeCover"; }

	virtual int SelectSchedule( void );
	virtual void StartTask( const Task_t *pTask );
	void SetCoverProp( CBaseEntity *pEntity );
	void CheckForCoverProps( void );
	virtual void RunTask( const Task_t *pTask );
	virtual bool CanSelectSchedule( void );

	enum
	{
		SCHED_MAKE_COVER_PROP = BaseClass::NEXT_SCHEDULE,
		NEXT_SCHEDULE,

		TASK_GET_PATH_TO_PROP = BaseClass::NEXT_TASK,
		TASK_FLIP_PROP,
		NEXT_TASK,

		COND_FOUND_PROP = BaseClass::NEXT_CONDITION,
		NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
	CBaseEntity	*m_pCoverProp;
	float		m_flNextCoverPropCheck;
};

#endif // AI_BEHAVIOR_MAKECOVER_H

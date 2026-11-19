//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_MOVEAWAY_H
#define AI_BEHAVIOR_MOVEAWAY_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_MoveAwayBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_MoveAwayBehavior, CAI_SimpleBehavior );
	DECLARE_DATADESC();

public:
	virtual const char *GetName() { return "MoveAway"; }

	virtual int SelectSchedule( void );
	virtual bool CanSelectSchedule( void );
	void BuildScheduleTestBitsNotActive( void );
	virtual void BuildScheduleTestBits( void );
	void BuildSharedScheduleTest( void );

private:
};

#endif // AI_BEHAVIOR_MOVEAWAY_H

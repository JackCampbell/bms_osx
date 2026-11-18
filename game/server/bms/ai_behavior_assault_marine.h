//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Assault behavior variant used by the marines.
//
//=============================================================================//

#ifndef AI_BEHAVIOR_ASSAULT_MARINE_H
#define AI_BEHAVIOR_ASSAULT_MARINE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior_assault.h"

class CAI_MarineAssaultBehavior : public CAI_AssaultBehavior
{
	DECLARE_CLASS( CAI_MarineAssaultBehavior, CAI_AssaultBehavior );

public:
	virtual int		TranslateSchedule( int scheduleType );
	virtual bool	ShouldTakeCoverFromSound( CSound *pSound );
};

#endif // AI_BEHAVIOR_ASSAULT_MARINE_H

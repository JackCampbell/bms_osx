//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Assault behavior of the marines (ai_basemarine.cpp). Orders come from ai_goal_assault, assault_rallypoint
//			and assault_assaultpoint, see ai_behavior_assault_shared.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_assault_marine.h"
#include "soundent.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

bool CAI_MarineAssaultBehavior::ShouldTakeCoverFromSound( CSound *pSound )
{
	// Marines on an assault don't run from mortar fire (env_mortar_launcher).
	if ( pSound->SoundContext() & SOUND_CONTEXT_MORTAR )
		return false;

	return BaseClass::ShouldTakeCoverFromSound( pSound );
}

int CAI_MarineAssaultBehavior::TranslateSchedule( int scheduleType )
{
	// Marines wait in cover instead of standing on the rally or assault point.
	int nSchedule = BaseClass::TranslateSchedule( scheduleType );
	if ( nSchedule == SCHED_HOLD_RALLY_POINT )
		return GetOuter()->TranslateSchedule( SCHED_TAKE_COVER_FROM_ENEMY );
	if ( nSchedule == SCHED_HOLD_ASSAULT_POINT )
		return GetOuter()->TranslateSchedule( SCHED_TAKE_COVER_FROM_ENEMY );
	if ( nSchedule == SCHED_WAIT_AND_CLEAR )
		return GetOuter()->TranslateSchedule( SCHED_TAKE_COVER_FROM_ENEMY );

	return nSchedule;
}

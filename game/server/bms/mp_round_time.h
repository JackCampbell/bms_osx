//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Overrides and adjusts the warmup and round timers
//
//=============================================================================//

#ifndef MP_ROUND_TIME_H
#define MP_ROUND_TIME_H
#ifdef _WIN32
#pragma once
#endif

//-----------------------------------------------------------------------------
// Trace filter that ignores entities with the given name
//-----------------------------------------------------------------------------
class CTraceFilterTargetName : public CTraceFilterSimple
{
public:
	CTraceFilterTargetName( const IHandleEntity *passentity, int collisionGroup, const char *pszTargetName )
		: CTraceFilterSimple( passentity, collisionGroup ), m_pszTargetName( pszTargetName )
	{
	}

	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask );

private:
	const char *m_pszTargetName;
};

#endif // MP_ROUND_TIME_H

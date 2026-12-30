//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: attack the current threat.
//
//=============================================================================//

#ifndef AI_BOT_ATTACK_H
#define AI_BOT_ATTACK_H
#ifdef _WIN32
#pragma once
#endif

#include "BotAI.h"
#include "Path/NextBotPathFollow.h"
#include "Path/NextBotChasePath.h"
#include "nav_pathfind.h"

//---------------------------------------------------------------------------------------------
/**
 * Functor used with NavAreaBuildPath()
 */
class CDefaultBotPathCost : public IPathCost
{
public:
	CDefaultBotPathCost( CBotAI *me, RouteType routeType )
	{
		m_me = me;
		m_routeType = routeType;
		m_stepHeight = me->GetLocomotionInterface()->GetStepHeight();
		m_maxJumpHeight = me->GetLocomotionInterface()->GetMaxJumpHeight();
		m_maxDropHeight = me->GetLocomotionInterface()->GetDeathDropHeight();
	}

	virtual float operator()( CNavArea *area, CNavArea *fromArea, const CNavLadder *ladder, const CFuncElevator *elevator, float length ) const
	{
		if ( fromArea == NULL )
		{
			// first area in path, no cost
			return 0.0f;
		}
		else
		{
			if ( !m_me->GetLocomotionInterface()->IsAreaTraversable( area ) )
			{
				return -1.0f;
			}

			// compute distance traveled along path so far
			float dist;

			if ( ladder )
			{
				dist = ladder->m_length;
			}
			else if ( length > 0.0 )
			{
				dist = length;
			}
			else
			{
				dist = ( area->GetCenter() - fromArea->GetCenter() ).Length();
			}

			// check height change
			float deltaZ = fromArea->ComputeAdjacentConnectionHeightChange( area );

			if ( deltaZ >= m_stepHeight )
			{
				// Trap: 180 units, but the bots can't climb (GroundBotAILocomotion.cpp), so they can't follow
				// a path up a ledge.
				if ( deltaZ >= m_maxJumpHeight )
				{
					// too high to reach
					return -1.0f;
				}

				// jumping is slower than flat ground
				const float jumpPenalty = 6.0f;
				dist *= jumpPenalty;
			}
			else if ( deltaZ < -m_maxDropHeight )
			{
				// too far to drop
				return -1.0f;
			}

			// add a random penalty unique to this character so they choose different routes to the same place
			float preference = 1.0f;

			if ( m_routeType == DEFAULT_ROUTE )
			{
				// Every area is made 1 to 101 times as long at random, new every 10 s, so routes can be big detours.
				// this term causes the same bot to choose different routes over time,
				// but keep the same route for a period in case of repaths
				int timeMod = (int)( gpGlobals->curtime / 10.0f ) + 1;
				preference = 1.0f + 50.0f * ( 1.0f + FastCos( (float)( m_me->GetEntity()->entindex() * area->GetID() * timeMod ) ) );
			}
			else if ( m_routeType == SAFEST_ROUTE )
			{
				// Trap: with a combat intensity below 0.25 the factor is less than 1, so the bot prefers these areas.
				// avoid combat areas
#ifdef _MSC_VER
				if ( area->IsInCombat() )
#else
				if ( area->GetCombatIntensity() > 0.01f )
#endif
				{
					const float combatDangerCost = 4.0f;
					dist *= combatDangerCost * area->GetCombatIntensity();
				}
			}

			float cost = ( dist * preference );

			if ( area->HasAttributes( NAV_MESH_FUNC_COST ) )
			{
				cost *= area->ComputeFuncNavCost( m_me );
			}

			return cost + fromArea->GetCostSoFar();
		}
	}

	CBotAI *m_me;
	RouteType m_routeType;
	float m_stepHeight;
	float m_maxJumpHeight;
	float m_maxDropHeight;
};

class CBotAttack : public Action< CBotAI >
{
public:
	CBotAttack( void ) : m_chasePath( ChasePath::LEAD_SUBJECT ) { }

	virtual ActionResult< CBotAI > OnStart( CBotAI *me, Action< CBotAI > *priorAction );
	virtual ActionResult< CBotAI > Update( CBotAI *me, float interval );

#ifdef BMS_WIN32_SERVER
	virtual const char *GetName( void ) const { return "Attack"; }
#else
	virtual const char *GetName( void ) const;
#endif

	static bool IsPossible( CBotAI *me );

private:
	PathFollower m_path;
	ChasePath m_chasePath;
	CountdownTimer m_repathTimer;
};

#endif // AI_BOT_ATTACK_H

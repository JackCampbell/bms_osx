//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Vision component of the BotAI bots
//
//=============================================================================//

#ifndef BOTAIVISION_H
#define BOTAIVISION_H
#ifdef _WIN32
#pragma once
#endif

#include "NextBotVisionInterface.h"

class CBotAI;

struct CBotAIVisionParams
{
	CBotAI *m_pBot;
	float m_flDefaultFieldOfView;
	float m_flMaxVisionRange;
};

class CBotAIVision : public IVision
{
public:
	CBotAIVision( const CBotAIVisionParams &params );
	virtual ~CBotAIVision() { }

	virtual void Update( void );

	virtual void CollectPotentiallyVisibleEntities( CUtlVector< CBaseEntity * > *potentiallyVisible );
	virtual float GetMaxVisionRange( void ) const { return m_flMaxVisionRange; }
	virtual float GetMinRecognizeTime( void ) const;
	virtual bool IsIgnored( CBaseEntity *subject ) const;
	virtual bool IsVisibleEntityNoticed( CBaseEntity *subject ) const;
	virtual float GetDefaultFieldOfView( void ) const { return m_flDefaultFieldOfView; }

	void UpdatePotentiallyVisibleNPCVector( void );

private:
	CUtlVector< CHandle< CBaseCombatCharacter > > m_potentiallyVisibleNPCVector;
	CountdownTimer m_potentiallyVisibleUpdateTimer;
	CountdownTimer m_scanTimer;
	float m_flMaxVisionRange;
	float m_flDefaultFieldOfView;
};

#endif // BOTAIVISION_H

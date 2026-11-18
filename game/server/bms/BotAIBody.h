//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Body component of the BotAI bots
//
//=============================================================================//

#ifndef BOTAIBODY_H
#define BOTAIBODY_H
#ifdef _WIN32
#pragma once
#endif

#include "NextBotBodyInterface.h"

class CBotAI;

struct SBotAIBodyParams
{
	CBotAI *m_pBot;
	float m_flHullWidth;
	float m_flStandHullHeight;
	float m_flCrouchHullHeight;
	float m_flLieHullHeight;
};

class CBotAIBody : public IBody
{
public:
	CBotAIBody( const SBotAIBodyParams &params );
	virtual ~CBotAIBody();

	virtual void OnLandOnGround( CBaseEntity *ground );
	virtual void OnModelChanged( void );

	virtual void Reset( void );
	virtual void Update( void );

	virtual bool SetPosition( const Vector &pos );

	virtual bool StartActivity( Activity act, unsigned int flags = 0 );
	virtual int SelectAnimationSequence( Activity act ) const;
	virtual Activity GetActivity( void ) const { return m_currentActivity; }
	virtual bool IsActivity( Activity act ) const { return act == m_currentActivity; }
	virtual bool HasActivityType( unsigned int flags ) const { return ( m_activityFlags & flags ) ? true : false; }

	virtual float GetHullWidth( void ) const;
	virtual float GetHullHeight( void ) const;
	virtual float GetStandHullHeight( void ) const;
	virtual float GetCrouchHullHeight( void ) const;
	virtual const Vector &GetHullMins( void ) const;
	virtual const Vector &GetHullMaxs( void ) const;

	void OnYawUpdate( float flYaw );

private:
	int m_iUnknown14;
	Activity m_currentActivity;
	int m_iUnknown1C;
	unsigned int m_activityFlags;
	int m_iUnknown24;
	int m_iUnknown28;
	CountdownTimer m_timer;
	Vector m_vecUnknown38;
	float m_flHullWidth;
	float m_flLieHullHeight;
	float m_flStandHullHeight;
	float m_flCrouchHullHeight;
	int m_iUnknown54;
	mutable Vector m_hullMins;
	mutable Vector m_hullMaxs;
	Vector m_vecUnknown70;
};

#endif // BOTAIBODY_H

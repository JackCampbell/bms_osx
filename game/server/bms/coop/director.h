//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Co-op director: runs the current scenario (survival) for the
//			co-op game rules.
//
//=============================================================================//

#ifndef DIRECTOR_H
#define DIRECTOR_H
#ifdef _WIN32
#pragma once
#endif

#include "coop/idirector.h"

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
class CBlackMesaDirector final : public IDirector
{
public:
	CBlackMesaDirector();
	virtual ~CBlackMesaDirector();

	virtual void	Init( void );
	virtual void	Shutdown( void );
	virtual void	OnRoundBegin( void );
	virtual void	OnRoundEnd( void );
	virtual void	Update( float flFrameTime );
	virtual bool	GenerateSpawnLocation( ESpawnLocation eLocation, float flMaxRange, Vector &vecOrigin, QAngle &angAngles, CBaseEntity *pEntity, int nAttempts ) const;
	virtual int		GetScenarioID( void ) const;
	virtual void	DebugDraw( void );

private:
	template < class T >
	void			CreateScenario( void );

	typedef std::unique_ptr< IDirectorScenario, std::function< void( IDirectorScenario * ) > > ScenarioPtr_t;

	char			m_szUnknown04[MAX_PATH];	// cleared by the constructor, otherwise unused
	ScenarioPtr_t	m_pScenario;				// 0x108 (deleter), 0x118 (pointer); sizeof 0x11c
};

extern IDirector *g_pDirector;

#endif // DIRECTOR_H

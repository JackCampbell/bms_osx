//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Survival scenario: waves of elimination scenes picked from
//			survival_sceneselectionfile until survival_wavecount is reached.
//
//=============================================================================//

#ifndef DIRECTOR_SCENARIO_SURVIVAL_H
#define DIRECTOR_SCENARIO_SURVIVAL_H
#ifdef _WIN32
#pragma once
#endif

#include "coop/idirector.h"
#include "util_shared.h"

class CDirectorScenarioSurvival : public IDirectorScenario
{
public:
	CDirectorScenarioSurvival();
	virtual ~CDirectorScenarioSurvival();

	virtual int		GetScenarioID( void ) const;
	virtual void	Init( void );
	virtual void	Shutdown( void );
	virtual void	OnScenarioBegin( void );
	virtual void	OnScenarioEnd( void );
	virtual void	Update( float flFrameTime );
	virtual void	DebugDraw( float flX, float flY, int &nLine );

private:
	struct SceneDef
	{
		int			nSceneID;
		KeyValues	*pKeyValues;
	};

	typedef std::unique_ptr< IDirectorScene, std::function< void( IDirectorScene * ) > > ScenePtr_t;

	template < class T >
	void			CreateScene( KeyValues *pKeyValues );

	int				LoadScene( int iScene );
	void			ShutdownScene( void );
	void			OnSceneStarted( void );
	void			OnSceneCompleted( bool bSuccess );
	void			SpawnPlayerBase( void );

	CountdownTimer	m_NextWaveTimer;		// 0x04
	int				m_nWave;				// 0x10
	int				m_nWaveCount;			// 0x14
	CUtlVector< SceneDef > m_Scenes;		// 0x18
	int				m_iCurrentScene;		// 0x2c
	ScenePtr_t		m_pScene;				// 0x30 (deleter), 0x40 (pointer)
	DirectorSpawnObjectPtr_t m_pPlayerBase;	// 0x44; sizeof 0x4c
};

#endif // DIRECTOR_SCENARIO_SURVIVAL_H

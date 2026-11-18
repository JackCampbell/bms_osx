//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Elimination scene: spawn TotalCount enemies, at most MaxActive at
//			a time, one batch every SpawnRate seconds; done when all are dead.
//
//=============================================================================//

#ifndef DIRECTOR_SCENE_ELIMINATION_H
#define DIRECTOR_SCENE_ELIMINATION_H
#ifdef _WIN32
#pragma once
#endif

#include "coop/idirector.h"
#include "util_shared.h"

class CDirectorElimnationScene : public IDirectorScene
{
public:
	CDirectorElimnationScene();
	virtual ~CDirectorElimnationScene();

	virtual int		GetSceneID( void ) const;
	virtual void	Init( KeyValues *pKeyValues );
	virtual void	Shutdown( void );
	virtual int		Update( float flFrameTime );
	virtual void	DebugDraw( float flX, float flY, int &nLine );

private:
	std::unique_ptr< IDirectorSpawner > m_pSpawner;	// 0x04
	int				m_nTotalCount;				// 0x08
	int				m_nMaxActive;				// 0x0c
	int				m_nSpawnedCount;			// 0x10
	float			m_flSpawnRate;				// 0x14
	CountdownTimer	m_SpawnTimer;				// 0x18
	DirectorSpawnObjectList_t m_SpawnedObjects;	// 0x24; sizeof 0x38
};

#endif // DIRECTOR_SCENE_ELIMINATION_H

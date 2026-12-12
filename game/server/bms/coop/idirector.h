//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Interfaces of the co-op director: the director runs a scenario,
//			a scenario runs scenes, scenes spawn objects through spawners.
//
//=============================================================================//

#ifndef IDIRECTOR_H
#define IDIRECTOR_H
#ifdef _WIN32
#pragma once
#endif

#include <memory>
#include <functional>
#include "ehandle.h"
#include "utlvector.h"

class CBaseEntity;
class KeyValues;

//-----------------------------------------------------------------------------
// Something a scene spawned
//-----------------------------------------------------------------------------
#ifdef BMS_WIN32_SERVER
class NO_VTABLE IDirectorSpawnObject
#else
abstract_class IDirectorSpawnObject
#endif
{
public:
	virtual ~IDirectorSpawnObject() {}

	virtual const EHANDLE &GetEHandle( void ) const = 0;
	virtual CBaseEntity	*GetEntity( void ) const = 0;
	virtual bool		IsValid( void ) const = 0;
	virtual bool		IsAlive( void ) const = 0;
};

typedef std::shared_ptr< IDirectorSpawnObject > DirectorSpawnObjectPtr_t;
typedef CUtlVector< DirectorSpawnObjectPtr_t > DirectorSpawnObjectList_t;

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
#ifdef BMS_WIN32_SERVER
class NO_VTABLE IDirectorSpawner
#else
abstract_class IDirectorSpawner
#endif
{
public:
	virtual ~IDirectorSpawner() {}

	virtual bool	Init( KeyValues *pKeyValues ) = 0;
	virtual bool	Spawn( const Vector &vecOrigin, const QAngle &angAngles, DirectorSpawnObjectList_t &spawned ) = 0;
};

// What IDirectorScene::Update returns (names unknown)
enum EDirectorSceneResult
{
	DIRECTOR_SCENE_RUNNING = 0,
	DIRECTOR_SCENE_COMPLETED,
	DIRECTOR_SCENE_FAILED,
};

//-----------------------------------------------------------------------------
// A scene (elimination) spawns and tracks a wave of enemies
//-----------------------------------------------------------------------------
#ifdef BMS_WIN32_SERVER
class NO_VTABLE IDirectorScene
#else
abstract_class IDirectorScene
#endif
{
public:
	virtual ~IDirectorScene() {}

	virtual int		GetSceneID( void ) const = 0;
	virtual void	Init( KeyValues *pKeyValues ) = 0;
	virtual void	Shutdown( void ) = 0;
	virtual int		Update( float flFrameTime ) = 0;
	virtual void	DebugDraw( float flX, float flY, int &nLine ) = 0;
};

//-----------------------------------------------------------------------------
// A scenario (survival) is a sequence of scenes
//-----------------------------------------------------------------------------
#ifdef BMS_WIN32_SERVER
class NO_VTABLE IDirectorScenario
#else
abstract_class IDirectorScenario
#endif
{
public:
	virtual ~IDirectorScenario() {}

	virtual int		GetScenarioID( void ) const = 0;
	virtual void	Init( void ) = 0;
	virtual void	Shutdown( void ) = 0;
	virtual void	OnScenarioBegin( void ) = 0;
	virtual void	OnScenarioEnd( void ) = 0;
	virtual void	Update( float flFrameTime ) = 0;
	virtual void	DebugDraw( float flX, float flY, int &nLine ) = 0;
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// VC12 omits the base vtable stores in both CBlackMesaDirector destructors.
#ifdef BMS_WIN32_SERVER
class NO_VTABLE IDirector
#else
abstract_class IDirector
#endif
{
public:
	// Where GenerateSpawnLocation searches from (names unknown)
	enum ESpawnLocation
	{
		SPAWN_LOCATION_PLAYERS = 0,		// the last known nav area of every living player
		SPAWN_LOCATION_PLAYER_BASES,	// the nav area of every IPlayerBase
	};

	virtual ~IDirector() {}

	virtual void	Init( void ) = 0;
	virtual void	Shutdown( void ) = 0;
	virtual void	OnRoundBegin( void ) = 0;
	virtual void	OnRoundEnd( void ) = 0;
	virtual void	Update( float flFrameTime ) = 0;
	virtual bool	GenerateSpawnLocation( ESpawnLocation eLocation, float flMaxRange, Vector &vecOrigin, QAngle &angAngles, CBaseEntity *pEntity, int nAttempts ) const = 0;
	virtual int		GetScenarioID( void ) const = 0;
	virtual void	DebugDraw( void ) = 0;
};

#endif // IDIRECTOR_H

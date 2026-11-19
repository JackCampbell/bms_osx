//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Spawners a scene's KeyValues can name ("AIBot").
//
//=============================================================================//

#ifndef DIRECTOR_SPAWNERS_H
#define DIRECTOR_SPAWNERS_H
#ifdef _WIN32
#pragma once
#endif

#include "coop/idirector.h"

//-----------------------------------------------------------------------------
// Spawns a registered bot (IBotAIRegister) by entity class name.
//-----------------------------------------------------------------------------
class CDirectorAIBotSpawner final : public IDirectorSpawner
{
public:
	virtual bool	Init( KeyValues *pKeyValues );
	virtual bool	Spawn( const Vector &vecOrigin, const QAngle &angAngles, DirectorSpawnObjectList_t &spawned );

private:
	string_t		m_iszClassName = NULL_STRING;
};

namespace DirectorSpawner
{
	IDirectorSpawner *ParseSpawner( KeyValues *pKeyValues );
}

#endif // DIRECTOR_SPAWNERS_H

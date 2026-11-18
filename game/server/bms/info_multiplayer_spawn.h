//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Multiplayer spawn points
//
//=============================================================================//

#ifndef INFO_MULTIPLAYER_SPAWN_H
#define INFO_MULTIPLAYER_SPAWN_H
#ifdef _WIN32
#pragma once
#endif

class CBlackMesaPlayer;

class CInfoMultiplayerSpawn : public CBaseEntity
{
public:
	DECLARE_CLASS( CInfoMultiplayerSpawn, CBaseEntity );
	DECLARE_DATADESC();

	CInfoMultiplayerSpawn()
	{
		m_bSpawnEnabled = true;
	}

	void InputSpawnEnable( inputdata_t &inputdata );
	void InputSpawnDisable( inputdata_t &inputdata );

	bool IsSpawnEnabled();
	void OnPlayerSpawned( CBlackMesaPlayer *pPlayer );

private:
	bool m_bSpawnEnabled;
	string_t m_szItemsToGive;
};

#endif // INFO_MULTIPLAYER_SPAWN_H

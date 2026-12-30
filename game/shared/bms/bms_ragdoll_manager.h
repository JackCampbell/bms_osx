//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa ragdoll manager: per-type LRU lists of ragdolls that
//			retires the oldest ones once a type or the whole set is over budget. The client's copy looks after
//			NPC and player corpses, the server's after server ragdolls.
//
//=============================================================================//

#ifndef BMS_RAGDOLL_MANAGER_H
#define BMS_RAGDOLL_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

class CBaseAnimating;

enum eBlackMesaRagdollType
{
	BLACKMESA_RAGDOLL_GENERIC = 0,
	BLACKMESA_RAGDOLL_NPC,
	BLACKMESA_RAGDOLL_PLAYER,

	BLACKMESA_RAGDOLL_TYPE_COUNT
};

class IBlackMesaRagdollManager
{
public:
	virtual ~IBlackMesaRagdollManager() {}

	virtual int		GetRagdollCount() const = 0;
	virtual int		GetSimulatedRagdollCount() const = 0;	// moving ragdolls, but only counted in a list that is over its limit
	virtual bool	ShouldSuppressRagdollCreation( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type ) = 0;
	virtual void	AddRagdoll( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type ) = 0;
	virtual bool	RemoveRagdoll( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type ) = 0;
	virtual void	SetMaxRagdollCount( int nCount ) = 0;	// from the game_ragdoll_manager entity: replaces every limit; -1 = use the cvars
};

extern IBlackMesaRagdollManager *s_pBlackMesaRagdollManager;

#endif // BMS_RAGDOLL_MANAGER_H

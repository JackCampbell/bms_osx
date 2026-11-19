//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa ragdoll manager: per-type LRU lists of ragdolls that
//			retires the oldest ones once a type or the whole set is over budget.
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
	virtual int		GetSimulatedRagdollCount() const = 0;
	virtual bool	ShouldSuppressRagdollCreation( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type ) = 0;
	virtual void	AddRagdoll( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type ) = 0;
	virtual bool	RemoveRagdoll( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type ) = 0;
	virtual void	SetMaxRagdollCount( int nCount ) = 0;
};

extern IBlackMesaRagdollManager *s_pBlackMesaRagdollManager;

#endif // BMS_RAGDOLL_MANAGER_H

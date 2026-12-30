//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Decides what gibs, and keeps the number of gibs down. The client and the server each have their
//			own CBlackMesaGibManager (bms_gib_manager_client.cpp, bms_gib_manager_server.cpp).
//
//			Making every weapon gib:
//			- Living NPCs: CBlackMesaGibManager::ShouldGib in bms_gib_manager_server.cpp. The damage type must be
//			  in BM_DMG_GIBCORPSE (bm_sp_gamerules.h, bm_mp_gamerules.h) and must not have DMG_NEVERGIB, which
//			  te_bullet.cpp adds to every bullet except the shotgun's secondary attack.
//			- Corpses: ShouldGib in bms_gib_manager_client.cpp, called from c_bms_clientragdoll.cpp.
//			- Either way the model needs "break" pieces in its .phy file. Without them nothing gibs.
//
//=============================================================================//

#ifndef BMS_GIB_MANAGER_SHARED_H
#define BMS_GIB_MANAGER_SHARED_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "utllinkedlist.h"

class CBaseAnimating;

enum EBlackMesaGibType
{
	BM_GIB_GENERIC = 0,									// broken props, env_gibshooter
	BM_GIB_NPC,
	BM_GIB_PLAYER,

	BM_GIB_TYPE_COUNT
};

struct SBlackMesaGibCriteria
{
	CBaseEntity *m_pEntity;
	float m_flDamage;
	float m_flHealth;									// what bm_gib_on_health_below is compared with
	int m_bitsDamageType;								// DMG_* bits
};

class CBlackMesaSharedGibManager : public CAutoGameSystemPerFrame
{
public:
	CBlackMesaSharedGibManager( const char *pszName );
	virtual ~CBlackMesaSharedGibManager();

	virtual void AddGib( CBaseAnimating *pGib, int iGibType );	// starts counting it; doesn't create anything
	virtual bool ShouldGib( const SBlackMesaGibCriteria &criteria );
	virtual bool ShouldSuppressGib( CBaseAnimating *pGib, int iGibType );	// true = don't create this gib, there are too many
	virtual void RemoveGib( CBaseAnimating *pGib, int iGibType );
	virtual void PruneGibList( void );
	virtual bool ShouldRemoveGib( CHandle< CBaseAnimating > hGib, int iGibType );
	virtual void SetMaxGibCount( int iGibType, int nCount );
	virtual void SetIdealGibCount( int iGibType, int nCount );
	virtual void SetPerFrameGibRemovalCount( int iGibType, int nCount );

protected:
	CUtlLinkedList< CHandle< CBaseAnimating >, unsigned short > m_GibLists[ BM_GIB_TYPE_COUNT ];
	unsigned int m_nMaxGibCount[ BM_GIB_TYPE_COUNT ];	// new gibs are refused at this count; client only
	unsigned int m_nIdealGibCount[ BM_GIB_TYPE_COUNT ];	// above this count, gibs nobody can see are deleted
	unsigned int m_nPerFrameGibRemovalCount[ BM_GIB_TYPE_COUNT ];
};

#endif // BMS_GIB_MANAGER_SHARED_H

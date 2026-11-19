//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gib bookkeeping shared by the client and server gib managers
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
	BM_GIB_GENERIC = 0,
	BM_GIB_NPC,
	BM_GIB_PLAYER,

	BM_GIB_TYPE_COUNT
};

struct SBlackMesaGibCriteria
{
	CBaseEntity *m_pEntity;
	float m_flDamage;
	float m_flHealth;
	int m_bitsDamageType;
};

class CBlackMesaSharedGibManager : public CAutoGameSystemPerFrame
{
public:
	CBlackMesaSharedGibManager( const char *pszName );
	virtual ~CBlackMesaSharedGibManager();

	virtual void AddGib( CBaseAnimating *pGib, int iGibType );
	virtual bool ShouldGib( const SBlackMesaGibCriteria &criteria );
	virtual bool ShouldSuppressGib( CBaseAnimating *pGib, int iGibType );
	virtual void RemoveGib( CBaseAnimating *pGib, int iGibType );
	virtual void PruneGibList( void );
	virtual bool ShouldRemoveGib( CHandle< CBaseAnimating > hGib, int iGibType );
	virtual void SetMaxGibCount( int iGibType, int nCount );
	virtual void SetIdealGibCount( int iGibType, int nCount );
	virtual void SetPerFrameGibRemovalCount( int iGibType, int nCount );

protected:
	CUtlLinkedList< CHandle< CBaseAnimating >, unsigned short > m_GibLists[ BM_GIB_TYPE_COUNT ];
	unsigned int m_nMaxGibCount[ BM_GIB_TYPE_COUNT ];
	unsigned int m_nIdealGibCount[ BM_GIB_TYPE_COUNT ];
	unsigned int m_nPerFrameGibRemovalCount[ BM_GIB_TYPE_COUNT ];
};

#endif // BMS_GIB_MANAGER_SHARED_H

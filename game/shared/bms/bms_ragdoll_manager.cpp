//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa ragdoll manager: per-type LRU lists of ragdolls that
//			retires the oldest ones once a type or the whole set is over budget.
//
//=============================================================================//

#include "cbase.h"
#include "bms_ragdoll_manager.h"

#ifndef CLIENT_DLL
#include "igamesystem.h"
#include "ragdoll_shared.h"
#include "vphysics_interface.h"
#include "tier0/vprof.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

static ConVar phys_ragdoll_force_magnitude( "phys_ragdoll_force_magnitude", "1", FCVAR_REPLICATED|FCVAR_CHEAT );
static ConVar g_debug_ragdoll_removal( "g_debug_ragdoll_removal", "0", FCVAR_REPLICATED|FCVAR_CHEAT );
static ConVar g_ragdoll_max_fps( "sv_ragdoll_max_fps", "30", FCVAR_CHEAT, "Clients with framerates less than this will reduce the ideal number of ragdolls to display" );
static ConVar g_ragdoll_min_fps( "sv_ragdoll_min_fps", "10", FCVAR_CHEAT, "Clients with framerates less than this will only show 1 ragdoll of each type" );
static ConVar g_ragdoll_max_remove_per_frame( "sv_ragdoll_max_remove_per_frame", "1", 0 );
static ConVar g_ragdoll_maxcount_generic( "sv_ragdoll_max_generic", "45", FCVAR_CHEAT, "Clients will only show this many generic ragdolls" );
static ConVar g_ragdoll_maxcount_player( "sv_ragdoll_max_player", "3", FCVAR_CHEAT, "Clients will only show this many player ragdolls" );
static ConVar g_ragdoll_maxcount_npc( "sv_ragdoll_max_npc", "10", FCVAR_CHEAT, "Clients will only show this many npc ragdolls" );
static ConVar g_ragdoll_maxcount( "sv_ragdoll_max", "30", FCVAR_CHEAT, "Clients will only show this many ragdolls overall" );
static ConVar sv_ragdoll_discard_range( "sv_ragdoll_discard_range", "2000", FCVAR_CHEAT, "Discard ragdolls farther away than this" );
static ConVar sv_ragdoll_discard_interval( "sv_ragdoll_discard_interval", "10", FCVAR_CHEAT, "Discard ragdolls tick rate" );
static ConVar sv_ragdoll_delete_all_server( "sv_ragdoll_delete_all_server", "0", FCVAR_REPLICATED|FCVAR_CHEAT, "sv_ragdoll_delete_all_server" );
static ConVar sv_ragdoll_delete_all_client( "sv_ragdoll_delete_all_client", "0", FCVAR_REPLICATED|FCVAR_CHEAT, "sv_ragdoll_delete_all_client" );

static ConVar *g_pRagdolMaxByType[] =
{
	&g_ragdoll_maxcount_generic,
	&g_ragdoll_maxcount_npc,
	&g_ragdoll_maxcount_player,
	&g_ragdoll_maxcount,
};

static const char *s_szDebugRagdollNames[] =
{
	"generic",
	"npc",
	"player",
	NULL,
	NULL,
};

static bool ShouldRemoveThisRagdoll( CBaseAnimating *pRagdoll )
{
	if ( g_RagdollLVManager.IsLowViolence() )
		return true;

	if ( !pRagdoll )
	{
		Msg( "ALERT: why is Ragdoll pointer null?" );
		return false;
	}

	if ( g_pGameRules->IsMultiplayer() )
		return true;

	CBasePlayer *pPlayer = UTIL_GetLocalPlayer();

	if ( !UTIL_FindClientInPVS( pRagdoll->edict() ) )
	{
		if ( g_debug_ragdoll_removal.GetBool() )
			NDebugOverlay::Line( pRagdoll->GetAbsOrigin(), pRagdoll->GetAbsOrigin() + Vector( 0, 0, 64 ), 0, 255, 0, true, 5 );

		return true;
	}
	else if ( !pPlayer->FInViewCone( pRagdoll ) )
	{
		if ( g_debug_ragdoll_removal.GetBool() )
			NDebugOverlay::Line( pRagdoll->GetAbsOrigin(), pRagdoll->GetAbsOrigin() + Vector( 0, 0, 64 ), 0, 0, 255, true, 5 );

		return true;
	}

	return false;
}

class CBlackMesaRagdollManager : public IBlackMesaRagdollManager, public CAutoGameSystemPerFrame
{
public:
	typedef CUtlLinkedList< CHandle< CBaseAnimating >, unsigned short > RagdollList_t;

	CBlackMesaRagdollManager() : CAutoGameSystemPerFrame( "CBlackMesaRagdollManager" )
	{
		m_iMaxRagdolls = 0;
		m_iRagdollCount = 0;
	}

	// IBlackMesaRagdollManager
	virtual int		GetRagdollCount() const;
	virtual int		GetSimulatedRagdollCount() const;
	virtual bool	ShouldSuppressRagdollCreation( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type );
	virtual void	AddRagdoll( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type )
	{
		RagdollList_t &list = m_Ragdolls[type];
		RemoveRagdoll( pRagdoll, type );
		m_iRagdollCount++;
		list.AddToTail( pRagdoll );
	}
	virtual bool	RemoveRagdoll( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type );
	virtual void	SetMaxRagdollCount( int nCount );

	// CAutoGameSystemPerFrame
	virtual void	LevelInitPreEntity( void );
	virtual void	FrameUpdatePostEntityThink( void )
	{
		VPROF( "CRagdollLRURetirement::Update" );

		if ( sv_ragdoll_delete_all_server.GetBool() )
		{
			for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
			{
				RagdollList_t &list = m_Ragdolls[i];

				int next;
				for ( int j = list.Head(); j != list.InvalidIndex(); j = next )
				{
					next = list.Next( j );

					if ( !RemoveRagdoll( list[j], (eBlackMesaRagdollType)i ) )
					{
						list.Remove( j );
						m_iRagdollCount--;
					}

					UTIL_Remove( list[j] );
				}
			}

			sv_ragdoll_delete_all_server.SetValue( 0 );
			return;
		}

		m_iSimulatedRagdollCount = 0;
		m_iRemovedThisFrame = 0;

		for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
		{
			UpdateList( i, true, false );
		}

		int iMaxRagdollCount = m_iMaxRagdolls;
		if ( iMaxRagdollCount < 0 )
		{
			iMaxRagdollCount = g_ragdoll_maxcount.GetInt();
		}

		if ( m_iRagdollCount > iMaxRagdollCount )
		{
			m_iSimulatedRagdollCount = 0;
			for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
			{
				UpdateList( i, false, false );
			}

			if ( m_iRagdollCount > iMaxRagdollCount )
			{
				m_iSimulatedRagdollCount = 0;
				for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
				{
					UpdateList( i, false, true );
				}
			}
		}

		if ( g_debug_ragdoll_removal.GetBool() )
		{
			engine->Con_NPrintf( 30, "Ragdoll Manager [SERVER]\n" );
			engine->Con_NPrintf( 31, "%d simulated\n", m_iSimulatedRagdollCount );
			engine->Con_NPrintf( 32, "%d count\n", m_iRagdollCount );
			engine->Con_NPrintf( 33, "%d removed\n", m_iRemovedThisFrame );

			for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
			{
				engine->Con_NPrintf( 34 + i, "%d [%s]\n", m_Ragdolls[i].Count(), s_szDebugRagdollNames[i] );
			}
		}
	}

	void			UpdateList( int iType, bool bKeepActiveRagdolls, bool bUseGlobalMax )
	{
		VPROF( "CRagdollLRURetirement::UpdateList" );

		RagdollList_t &list = m_Ragdolls[iType];

		int iMaxRagdollCount = m_iMaxRagdolls;
		if ( g_RagdollLVManager.IsLowViolence() )
		{
			iMaxRagdollCount = 0;
			bKeepActiveRagdolls = false;
		}
		else if ( iMaxRagdollCount == -1 )
		{
			if ( bUseGlobalMax )
				iMaxRagdollCount = g_ragdoll_maxcount.GetInt();
			else
				iMaxRagdollCount = g_pRagdolMaxByType[iType]->GetInt();
		}

		if ( list.Count() <= iMaxRagdollCount )
			return;

		int i, next;

		// Compress out dead items
		for ( i = list.Head(); i != list.InvalidIndex(); i = next )
		{
			next = list.Next( i );
			if ( !list[i].Get() )
			{
				list.Remove( i );
				m_iRagdollCount--;
			}
		}

		if ( list.Count() <= iMaxRagdollCount )
			return;

		for ( i = list.Head(); i != list.InvalidIndex(); i = next )
		{
			next = list.Next( i );

			CBaseAnimating *pRagdoll = list[i].Get();
			IPhysicsObject *pObject = pRagdoll->VPhysicsGetObject();
			if ( pObject && !pObject->IsAsleep() )
			{
				m_iSimulatedRagdollCount++;
			}

			if ( ShouldRemoveThisRagdoll( list[i] ) )
			{
				RetireRagdoll( list, i );
			}

			if ( list.Count() <= iMaxRagdollCount )
				return;

			if ( m_iRemovedThisFrame >= g_ragdoll_max_remove_per_frame.GetInt() )
				return;
		}

		CUtlVector< CBasePlayer * > players;
		if ( !engine->IsDedicatedServer() )
		{
			CBasePlayer *pHost = UTIL_GetListenServerHost();
			if ( pHost )
			{
				players.AddToTail( pHost );
			}
		}

		for ( i = list.Head(); i != list.InvalidIndex() && list.Count() > iMaxRagdollCount; i = next )
		{
			if ( m_iRemovedThisFrame >= g_ragdoll_max_remove_per_frame.GetInt() )
				break;

			next = list.Next( i );

			CBaseAnimating *pRagdoll = list[i].Get();
			IPhysicsObject *pObject = pRagdoll->VPhysicsGetObject();

			if ( bKeepActiveRagdolls )
			{
				//Just ignore it until we're done burning/dissolving.
				if ( pRagdoll->GetEffectEntity() )
					continue;

				if ( pObject && !pObject->IsAsleep() )
					continue;
			}

			RetireRagdoll( list, i );
		}
	}

private:
	void			RetireRagdoll( RagdollList_t &list, int i )
	{
		list[i]->SetHealth( 0 );
		m_iRagdollCount--;
		m_iRemovedThisFrame++;
		UTIL_Remove( list[i] );
		list.Remove( i );
	}

	RagdollList_t	m_Ragdolls[ BLACKMESA_RAGDOLL_TYPE_COUNT ];
	int				m_iMaxRagdolls;
	int				m_iSimulatedRagdollCount;
	int				m_iRagdollCount;
	int				m_iRemovedThisFrame;
};

static CBlackMesaRagdollManager s_BlackMesaRagdollManager;
IBlackMesaRagdollManager *s_pBlackMesaRagdollManager = &s_BlackMesaRagdollManager;

void CBlackMesaRagdollManager::SetMaxRagdollCount( int nCount )
{
	m_iMaxRagdolls = nCount;
}

int CBlackMesaRagdollManager::GetRagdollCount() const
{
	return m_iRagdollCount;
}

int CBlackMesaRagdollManager::GetSimulatedRagdollCount() const
{
	return m_iSimulatedRagdollCount;
}

bool CBlackMesaRagdollManager::ShouldSuppressRagdollCreation( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type )
{
	return false;
}

void CBlackMesaRagdollManager::LevelInitPreEntity( void )
{
	m_iMaxRagdolls = -1;

	for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
	{
		m_Ragdolls[i].RemoveAll();
	}

	m_iRagdollCount = 0;
}

bool CBlackMesaRagdollManager::RemoveRagdoll( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type )
{
	RagdollList_t &list = m_Ragdolls[type];

	for ( int i = list.Head(); i != list.InvalidIndex(); i = list.Next( i ) )
	{
		if ( list[i] == pRagdoll )
		{
			list.Remove( i );
			m_iRagdollCount--;
			return true;
		}
	}

	return false;
}

#endif // !CLIENT_DLL

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa ragdoll manager: per-type LRU lists of ragdolls that
//			retires the oldest ones once a type or the whole set is over budget. Corpses in view and still
//			moving go last. The two halves of this file are the server's and the client's version of the same thing.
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
#ifdef CLIENT_DLL
#include "igamesystem.h"
#include "ragdoll_shared.h"
#include "vphysics_interface.h"
#include "tier0/vprof.h"
#include "iviewrender.h"
#include "view_shared.h"
#include "viewrender.h"
#include "cliententitylist.h"
#include "engine/ivdebugoverlay.h"
#endif
#line 17

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

ConVar phys_ragdoll_force_magnitude( "phys_ragdoll_force_magnitude", "1", FCVAR_REPLICATED|FCVAR_CHEAT );
ConVar g_debug_ragdoll_removal( "g_debug_ragdoll_removal", "0", FCVAR_REPLICATED|FCVAR_CHEAT );
// sv_ragdoll_max_fps and sv_ragdoll_min_fps are never read. The cl_ versions further down work.
ConVar g_ragdoll_max_fps( "sv_ragdoll_max_fps", "30", FCVAR_CHEAT, "Clients with framerates less than this will reduce the ideal number of ragdolls to display" );
ConVar g_ragdoll_min_fps( "sv_ragdoll_min_fps", "10", FCVAR_CHEAT, "Clients with framerates less than this will only show 1 ragdoll of each type" );
ConVar g_ragdoll_max_remove_per_frame( "sv_ragdoll_max_remove_per_frame", "1", 0 );
ConVar g_ragdoll_maxcount_generic( "sv_ragdoll_max_generic", "45", FCVAR_CHEAT, "Clients will only show this many generic ragdolls" );
ConVar g_ragdoll_maxcount_player( "sv_ragdoll_max_player", "3", FCVAR_CHEAT, "Clients will only show this many player ragdolls" );
ConVar g_ragdoll_maxcount_npc( "sv_ragdoll_max_npc", "10", FCVAR_CHEAT, "Clients will only show this many npc ragdolls" );
ConVar g_ragdoll_maxcount( "sv_ragdoll_max", "30", FCVAR_CHEAT, "Clients will only show this many ragdolls overall" );
// These two are only for dead multiplayer players (CBlackMesaRagdoll::PruneThink in bms_player.cpp)
ConVar sv_ragdoll_discard_range( "sv_ragdoll_discard_range", "2000", FCVAR_CHEAT, "Discard ragdolls farther away than this" );
ConVar sv_ragdoll_discard_interval( "sv_ragdoll_discard_interval", "10", FCVAR_CHEAT, "Discard ragdolls tick rate" );
ConVar sv_ragdoll_delete_all_server( "sv_ragdoll_delete_all_server", "0", FCVAR_REPLICATED|FCVAR_CHEAT, "sv_ragdoll_delete_all_server" );
ConVar sv_ragdoll_delete_all_client( "sv_ragdoll_delete_all_client", "0", FCVAR_REPLICATED|FCVAR_CHEAT, "sv_ragdoll_delete_all_client" );

ConVar *g_pRagdolMaxByType[] =
{
	&g_ragdoll_maxcount_generic,
	&g_ragdoll_maxcount_npc,
	&g_ragdoll_maxcount_player,
	&g_ragdoll_maxcount,
};

const char *s_szDebugRagdollNames[BLACKMESA_RAGDOLL_TYPE_COUNT] =
{
	"generic",
	"npc",
	"player",
};

class CBlackMesaRagdollManager : public IBlackMesaRagdollManager, public CAutoGameSystemPerFrame
{
public:
	typedef CUtlLinkedList< CHandle< CBaseAnimating >, unsigned short > RagdollList_t;

	bool ShouldRemoveThisRagdoll( CBaseAnimating *pRagdoll )
	{
		if ( g_RagdollLVManager.IsLowViolence() )
			return true;

		if ( !pRagdoll )
		{
			Msg( "ALERT: why is Ragdoll pointer null?" );
			return false;
		}

		if ( !g_pGameRules->IsMultiplayer() )
		{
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

		return true;
	}

	CBlackMesaRagdollManager( const char *pszName ) : CAutoGameSystemPerFrame( pszName )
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
		RemoveRagdoll( pRagdoll, type );
		RagdollList_t &list = m_Ragdolls[type];
		m_iRagdollCount++;
		list.AddToTail( pRagdoll );
	}
	virtual bool	RemoveRagdoll( CBaseAnimating *pRagdoll, eBlackMesaRagdollType type );
	virtual void	SetMaxRagdollCount( int nCount );

	// CAutoGameSystemPerFrame
	virtual void	LevelInitPreEntity( void );
	virtual void	FrameUpdatePostEntityThink( void )
	{
		Update( 0.0f );
	}

	void Update( float frametime )
	{
		VPROF( "CRagdollLRURetirement::Update" );

		if ( sv_ragdoll_delete_all_server.GetBool() )
		{
			for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
			{
				RagdollList_t &list = m_Ragdolls[i];

				int next;
				for ( int j = list.Head(); j < list.InvalidIndex(); j = next )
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
			int iLine = 30;
			engine->Con_NPrintf( iLine++, "Ragdoll Manager [SERVER]\n" );
			engine->Con_NPrintf( iLine++, "%d simulated\n", m_iSimulatedRagdollCount );
			engine->Con_NPrintf( iLine++, "%d count\n", m_iRagdollCount );
			engine->Con_NPrintf( iLine++, "%d removed\n", m_iRemovedThisFrame );
			for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
			{
				engine->Con_NPrintf( iLine++, "%d [%s]\n", m_Ragdolls[i].Count(), s_szDebugRagdollNames[i] );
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
			if ( !bUseGlobalMax )
				iMaxRagdollCount = g_pRagdolMaxByType[iType]->GetInt();
			else
				iMaxRagdollCount = g_ragdoll_maxcount.GetInt();
		}

		if ( list.Count() <= iMaxRagdollCount )
			return;

		int i, next;

		// Compress out dead items
		for ( i = list.Head(); i < list.InvalidIndex(); i = next )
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

		for ( i = list.Head(); i < list.InvalidIndex(); i = next )
		{
			next = list.Next( i );

			CBaseAnimating *pRagdoll = list[i].Get();
			IPhysicsObject *pObject = pRagdoll->VPhysicsGetObject();
			if ( pObject && !pObject->IsAsleep() )
			{
				m_iSimulatedRagdollCount++;
			}

			if ( ShouldRemoveThisRagdoll( list[i] ) == true )
			{
				list[i]->SetHealth( 0 );
				m_iRagdollCount--;
				m_iRemovedThisFrame++;
				UTIL_Remove( list[i] );
				list.Remove( i );
			}

			if ( list.Count() <= iMaxRagdollCount || m_iRemovedThisFrame >= g_ragdoll_max_remove_per_frame.GetInt() )
				return;
		}

		CUtlVector< CBasePlayer * > players;
		CBasePlayer *pPlayer = ( !engine->IsDedicatedServer() ) ? UTIL_GetListenServerHost() : NULL;
		if ( pPlayer )
		{
			players.AddToTail( pPlayer );
		}

		for ( i = list.Head(); i != list.InvalidIndex(); i = next )
		{
			if ( list.Count() <= iMaxRagdollCount || m_iRemovedThisFrame >= g_ragdoll_max_remove_per_frame.GetInt() )
				break;

			next = list.Next( i );

			CBaseAnimating *pRagdoll = list[i].Get();
			IPhysicsObject *pObject = pRagdoll->VPhysicsGetObject();

			if ( !bKeepActiveRagdolls || ( !pRagdoll->GetEffectEntity() && ( !pObject || pObject->IsAsleep() ) ) )
			{
				list[i]->SetHealth( 0 );
				m_iRagdollCount--;
				m_iRemovedThisFrame++;
				UTIL_Remove( list[i] );
				list.Remove( i );
			}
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

static CBlackMesaRagdollManager s_BlackMesaRagdollManager( "CBlackMesaRagdollManager" );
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
	bool bRemoved = false;
	RagdollList_t &list = m_Ragdolls[type];

	for ( int i = list.Head(); i < list.InvalidIndex(); i = list.Next( i ) )
	{
		if ( list[i] == pRagdoll )
		{
			list.Remove( i );
			bRemoved = true;
			m_iRagdollCount--;
			break;
		}
	}

	return bRemoved;
}

#else // !CLIENT_DLL

ConVar cl_ragdoll_force_multiplier( "cl_ragdoll_force_multiplier", "8", FCVAR_CLIENTDLL, "Multiplies the damage force applied to new ragdolls" );
// No effect in this game
ConVar cl_ragdoll_physics_enable( "cl_ragdoll_physics_enable", "1", FCVAR_CLIENTDLL, "Enable/disable ragdoll physics." );

ConVar phys_ragdoll_force_magnitude( "phys_ragdoll_force_magnitude", "1", FCVAR_REPLICATED|FCVAR_CHEAT );
static ConVar g_debug_ragdoll_removal( "g_debug_ragdoll_removal", "0", FCVAR_REPLICATED|FCVAR_CHEAT );
static ConVar g_ragdoll_max_fps( "cl_ragdoll_max_fps", "30", FCVAR_CHEAT, "Clients with framerates less than this will reduce the ideal number of ragdolls to display" );
static ConVar g_ragdoll_min_fps( "cl_ragdoll_min_fps", "10", FCVAR_CHEAT, "Clients with framerates less than this will only show 1 ragdoll of each type" );
static ConVar g_ragdoll_max_remove_per_frame( "cl_ragdoll_max_remove_per_frame", "1", 0 );
static ConVar g_ragdoll_maxcount_generic( "cl_ragdoll_max_generic", "45", FCVAR_CHEAT, "Clients will only show this many generic ragdolls" );
static ConVar g_ragdoll_maxcount_player( "cl_ragdoll_max_player", "3", FCVAR_CHEAT, "Clients will only show this many player ragdolls" );
static ConVar g_ragdoll_maxcount_npc( "cl_ragdoll_max_npc", "10", FCVAR_CHEAT, "Clients will only show this many npc ragdolls" );
static ConVar g_ragdoll_maxcount( "cl_ragdoll_max", "30", FCVAR_CHEAT, "Clients will only show this many ragdolls overall" );
static ConVar sv_ragdoll_delete_all_server( "sv_ragdoll_delete_all_server", "0", FCVAR_REPLICATED|FCVAR_CHEAT, "sv_ragdoll_delete_all_server" );
static ConVar sv_ragdoll_delete_all_client( "sv_ragdoll_delete_all_client", "0", FCVAR_REPLICATED|FCVAR_CHEAT, "sv_ragdoll_delete_all_client" );

static ConVar *g_pRagdolMaxByType[] =
{
	&g_ragdoll_maxcount_generic,
	&g_ragdoll_maxcount_npc,
	&g_ragdoll_maxcount_player,
	&g_ragdoll_maxcount,
};

const char *s_szDebugRagdollNames[BLACKMESA_RAGDOLL_TYPE_COUNT] =
{
	"generic",
	"npc",
	"player",
};

class CBlackMesaRagdollManager : public IBlackMesaRagdollManager, public CAutoGameSystemPerFrame
{
public:
	typedef CUtlLinkedList< CHandle< C_BaseAnimating >, unsigned short > RagdollList_t;

	CBlackMesaRagdollManager( const char *pszName ) : CAutoGameSystemPerFrame( pszName )
	{
		m_flFramerateMultiplier = 1.0f;
		m_iMaxRagdolls = 0;
		m_iRagdollCount = 0;
	}

	// IBlackMesaRagdollManager
	virtual int		GetRagdollCount() const;
	virtual int		GetSimulatedRagdollCount() const;
	virtual bool	ShouldSuppressRagdollCreation( C_BaseAnimating *pRagdoll, eBlackMesaRagdollType type );
	virtual void	AddRagdoll( C_BaseAnimating *pRagdoll, eBlackMesaRagdollType type )
	{
		RemoveRagdoll( pRagdoll, type );
		RagdollList_t &list = m_Ragdolls[type];
		m_iRagdollCount++;
		list.AddToTail( pRagdoll );
	}
	virtual bool	RemoveRagdoll( C_BaseAnimating *pRagdoll, eBlackMesaRagdollType type );
	virtual void	SetMaxRagdollCount( int nCount );

	// CAutoGameSystemPerFrame
	virtual void	LevelInitPreEntity( void );
	virtual void	Update( float frametime )
	{
		VPROF( "CRagdollLRURetirement::Update" );

		if ( sv_ragdoll_delete_all_client.GetBool() )
		{
			for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
			{
				RagdollList_t &list = m_Ragdolls[i];

				int next;
				for ( int j = list.Head(); j < list.InvalidIndex(); j = next )
				{
					next = list.Next( j );

					if ( !RemoveRagdoll( list[j], (eBlackMesaRagdollType)i ) )
					{
						list.Remove( j );
						m_iRagdollCount--;
					}

					cl_entitylist->AddToDeleteList( list[j] );
				}
			}

			sv_ragdoll_delete_all_client.SetValue( 0 );
			return;
		}

		const CViewSetup *pViewSetup = view->GetPlayerViewSetup();
		AngleVectors( pViewSetup->angles, &m_ViewPlane.normal );
		m_ViewPlane.dist = DotProduct( m_ViewPlane.normal, pViewSetup->origin ) - 24.0f;

		float flCurTime = gpGlobals->realtime;
		float flFrameTime = flCurTime - m_flLastUpdateTime;
		float flFPS;
		if ( flFrameTime > 0.0f )
			flFPS = 1.0f / flFrameTime;
		else
			flFPS = 60.0f;
		m_flLastUpdateTime = flCurTime;

		if ( m_flFPS > 23.0f && flFPS < 15.0 )
		{
			m_flFramerateMultiplier = 1.0f;
			m_flFPS = flFPS;
		}
		else
		{
			m_flFPS = flFPS;

			float flMaxFPS = g_ragdoll_max_fps.GetFloat();
			float flMinFPS = g_ragdoll_min_fps.GetFloat();
			float flClampedFPS = clamp( m_flFPS, flMinFPS, flMaxFPS );
			if ( flClampedFPS != flMaxFPS )
			{
				float flMultiplier = 1.0f - ( flMaxFPS - flClampedFPS ) / ( flMaxFPS - flMinFPS );
				if ( m_flFramerateMultiplier < flMultiplier )
					m_flFramerateMultiplier = flMultiplier;
				else
					m_flFramerateMultiplier = ( flMultiplier + m_flFramerateMultiplier ) * 0.5f;
			}
			else
			{
				m_flFramerateMultiplier = 1.0f;
			}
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

		if ( fabs( 1.0 - m_flFramerateMultiplier ) > 0.01 )
		{
			iMaxRagdollCount = RoundFloatToInt( iMaxRagdollCount * m_flFramerateMultiplier );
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
			int iLine = 20;
			engine->Con_NPrintf( iLine++, "Ragdoll Manager [CLIENT]\n" );
			engine->Con_NPrintf( iLine++, "%d simulated\n", m_iSimulatedRagdollCount );
			engine->Con_NPrintf( iLine++, "%d count\n", m_iRagdollCount );
			engine->Con_NPrintf( iLine++, "%d removed\n", m_iRemovedThisFrame );

			for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
			{
				engine->Con_NPrintf( iLine++, "%d [%s]\n", m_Ragdolls[i].Count(), s_szDebugRagdollNames[i] );
			}
		}
	}

	bool			ShouldRemoveThisRagdoll( C_BaseAnimating *pRagdoll )
	{
		if ( g_RagdollLVManager.IsLowViolence() )
			return true;

		if ( !pRagdoll )
		{
			Msg( "ALERT: why is Ragdoll pointer null?" );
			return false;
		}

		if ( !pRagdoll->m_pRagdoll )
			return false;

		Vector vMins, vMaxs;

		Vector origin = pRagdoll->m_pRagdoll->GetRagdollOrigin();
		pRagdoll->m_pRagdoll->GetRagdollBounds( vMins, vMaxs );

		Vector vecAbsMins = vMins + origin;
		Vector vecAbsMaxs = vMaxs + origin;

		if ( !FrustumCache()->IsValid() )
			return false;

		Frustum_t frustum = FrustumCache()->m_Frustums[0];
		if ( R_CullBox( vecAbsMins, vecAbsMaxs, frustum ) )
		{
			if ( g_debug_ragdoll_removal.GetBool() )
			{
				debugoverlay->AddBoxOverlay( origin, vMins, vMaxs, QAngle( 0, 0, 0 ), 0, 255, 0, 16, 5 );
				debugoverlay->AddLineOverlay( origin, origin + Vector( 0, 0, 64 ), 0, 255, 0, true, 5 );
			}
			return true;
		}

		return false;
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
			if ( !bUseGlobalMax )
				iMaxRagdollCount = g_pRagdolMaxByType[iType]->GetInt();
			else
				iMaxRagdollCount = g_ragdoll_maxcount.GetInt();
		}

		if ( iMaxRagdollCount > 0 && fabs( 1.0 - m_flFramerateMultiplier ) > 0.01 )
		{
			if ( list.Count() && g_debug_ragdoll_removal.GetBool() && C_BasePlayer::GetLocalPlayer() )
			{
				engine->Con_NPrintf( iType + 10, "ragdoll famerate multiplier is %f (%d -> %d)\n", m_flFramerateMultiplier, iMaxRagdollCount, RoundFloatToInt( iMaxRagdollCount * m_flFramerateMultiplier ) );
			}

#ifdef _MSC_VER
			iMaxRagdollCount = Max( 1, RoundFloatToInt( iMaxRagdollCount * m_flFramerateMultiplier ) );
#else
			iMaxRagdollCount = Max( RoundFloatToInt( iMaxRagdollCount * m_flFramerateMultiplier ), 1 );
#endif
		}

		if ( list.Count() <= iMaxRagdollCount )
			return;

		int i, next;

		// Compress out dead items
		for ( i = list.Head(); i < list.InvalidIndex(); i = next )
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

		for ( i = list.Head(); i < list.InvalidIndex(); i = next )
		{
			next = list.Next( i );

			C_BaseAnimating *pRagdoll = list[i].Get();
			IPhysicsObject *pObject = pRagdoll->VPhysicsGetObject();
			if ( pObject )
			{
				if ( !pObject->IsAsleep() )
					m_iSimulatedRagdollCount++;
			}

			if ( ShouldRemoveThisRagdoll( list[i] ) == true )
			{
				list[i]->m_iHealth = 0;
				m_iRagdollCount--;
				m_iRemovedThisFrame++;
				list[i]->SUB_Remove();
				list.Remove( i );
			}

			if ( list.Count() <= iMaxRagdollCount || m_iRemovedThisFrame >= g_ragdoll_max_remove_per_frame.GetInt() )
				return;
		}

		CUtlVector< C_BasePlayer * > players;
		C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
		if ( pLocalPlayer )
		{
			players.AddToTail( pLocalPlayer );
		}

		for ( i = list.Head(); i != list.InvalidIndex(); i = next )
		{
			if ( list.Count() <= iMaxRagdollCount || m_iRemovedThisFrame >= g_ragdoll_max_remove_per_frame.GetInt() )
				break;

			next = list.Next( i );

			C_BaseAnimating *pRagdoll = list[i].Get();
			IPhysicsObject *pObject = pRagdoll->VPhysicsGetObject();

			if ( !bKeepActiveRagdolls || ( !pRagdoll->GetEffectEntity() && ( !pObject || pObject->IsAsleep() ) ) )
			{
				list[i]->m_iHealth = 0;
				m_iRagdollCount--;
				m_iRemovedThisFrame++;
				list[i]->SUB_Remove();
				list.Remove( i );
			}
		}
	}

private:
	void			RetireRagdoll( RagdollList_t &list, int i )
	{
		list[i]->m_iHealth = 0;
		m_iRagdollCount--;
		m_iRemovedThisFrame++;
		list[i]->SUB_Remove();
		list.Remove( i );
	}

	RagdollList_t	m_Ragdolls[ BLACKMESA_RAGDOLL_TYPE_COUNT ];
	int				m_iMaxRagdolls;
	int				m_iSimulatedRagdollCount;
	int				m_iRagdollCount;
	int				m_iRemovedThisFrame;
	float			m_flLastUpdateTime;
	float			m_flFPS;
	float			m_flFramerateMultiplier;
	cplane_t		m_ViewPlane;
};

static CBlackMesaRagdollManager s_BlackMesaRagdollManager( "CBlackMesaRagdollManager" );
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

bool CBlackMesaRagdollManager::ShouldSuppressRagdollCreation( C_BaseAnimating *pRagdoll, eBlackMesaRagdollType type )
{
	int iMaxRagdollCount = m_iMaxRagdolls;
	if ( iMaxRagdollCount < 0 )
	{
		iMaxRagdollCount = g_ragdoll_maxcount.GetInt();
	}

	if ( fabs( 1.0 - m_flFramerateMultiplier ) > 0.01 )
	{
		iMaxRagdollCount = RoundFloatToInt( iMaxRagdollCount * m_flFramerateMultiplier );
	}

	if ( m_iRagdollCount + 1 < iMaxRagdollCount )
		return false;

	Vector vecMins, vecMaxs;
#ifdef _MSC_VER
	bool bVisible = false;
#endif
	pRagdoll->GetRenderBounds( vecMins, vecMaxs );

	const matrix3x4_t &matrix = pRagdoll->RenderableToWorldTransform();
	cplane_t &srcPlane = m_ViewPlane;

	Vector vecTranslation;
	MatrixGetColumn( matrix, 3, vecTranslation );

	Vector vecInvTranslation;
	VectorIRotate( vecTranslation, matrix, vecInvTranslation );

	cplane_t plane;
	VectorIRotate( srcPlane.normal, matrix, plane.normal );
#ifdef _MSC_VER
	plane.dist = srcPlane.dist * DotProduct( plane.normal, plane.normal ) - DotProduct( plane.normal, vecInvTranslation );
#else
	float nx = plane.normal.x, nz = plane.normal.z, ny = plane.normal.y;
	plane.dist = srcPlane.dist * ( ny * ny + nz * nz + nx * nx ) - ( nx * vecInvTranslation.x + nz * vecInvTranslation.z + ny * vecInvTranslation.y );
#endif
	plane.type = PLANE_ANYX;
	plane.signbits = SignbitsForPlane( &plane );

#ifdef _MSC_VER
	if ( BoxOnPlaneSide( vecMins, vecMaxs, &plane ) != 2 )
		bVisible = true;

	return !bVisible;
#else
	return BoxOnPlaneSide( vecMins, vecMaxs, &plane ) == 2;
#endif
}

void CBlackMesaRagdollManager::LevelInitPreEntity( void )
{
	m_flLastUpdateTime = 0.0f;
	m_flFPS = 0.0f;
	m_iMaxRagdolls = -1;

	for ( int i = 0; i < BLACKMESA_RAGDOLL_TYPE_COUNT; i++ )
	{
		m_Ragdolls[i].RemoveAll();
	}

	m_iRagdollCount = 0;
}

bool CBlackMesaRagdollManager::RemoveRagdoll( C_BaseAnimating *pRagdoll, eBlackMesaRagdollType type )
{
	bool bRemoved = false;
	RagdollList_t &list = m_Ragdolls[type];

	for ( int i = list.Head(); i < list.InvalidIndex(); i = list.Next( i ) )
	{
		if ( list[i] == pRagdoll )
		{
			list.Remove( i );
			bRemoved = true;
			m_iRagdollCount--;
			break;
		}
	}

	return bRemoved;
}

#endif // !CLIENT_DLL

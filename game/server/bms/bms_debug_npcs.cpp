//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Turns on debug overlays for the NPC named by bms_debug_npc_targetname
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CBlackMesaNPCDebugSystem : CAutoGameSystemPerFrame
{
public:
	CBlackMesaNPCDebugSystem( char const *name );
#ifdef BMS_WIN32_SERVER
	virtual ~CBlackMesaNPCDebugSystem() {}
#endif

	virtual void LevelInitPostEntity();
	virtual void LevelShutdownPostEntity();
	virtual void FrameUpdatePostEntityThink();

	bool SelectNPC( string_t iszName );

private:
	void OverlayNPCStats();

	EHANDLE m_hNPC;
};

static CBlackMesaNPCDebugSystem s_BlackMesaNPCDebugSystem( "BlackMesaNPCDebugSystem" );

void bms_debug_npc_targetname_changefn( IConVar *var, const char *pOldValue, float flOldValue )
{
	ConVar *pVar = dynamic_cast< ConVar * >( var );
	if ( pVar )
	{
		s_BlackMesaNPCDebugSystem.SelectNPC( MAKE_STRING( pVar->GetString() ) );
	}
}

static ConVar bms_debug_npc_targetname( "bms_debug_npc_targetname", "", FCVAR_CHEAT, "Set this to the name of the NPC you want to debug.", bms_debug_npc_targetname_changefn );

void CBlackMesaNPCDebugSystem::LevelShutdownPostEntity()
{
	m_hNPC = NULL;
}

void CBlackMesaNPCDebugSystem::FrameUpdatePostEntityThink()
{
	if ( !m_hNPC.IsValid() )
		return;

	if ( !m_hNPC->IsAlive() || m_hNPC->edict()->IsFree() )
	{
		m_hNPC = NULL;
		return;
	}

	m_hNPC->DrawBBoxOverlay();
	OverlayNPCStats();
}

void CBlackMesaNPCDebugSystem::LevelInitPostEntity()
{
	SelectNPC( MAKE_STRING( bms_debug_npc_targetname.GetString() ) );
}

CBlackMesaNPCDebugSystem::CBlackMesaNPCDebugSystem( char const *name ) : CAutoGameSystemPerFrame( name )
{
}

bool CBlackMesaNPCDebugSystem::SelectNPC( string_t iszName )
{
	if ( iszName != NULL_STRING )
	{
		m_hNPC = gEntList.FindEntityByName( NULL, STRING( iszName ) );
		if ( m_hNPC.IsValid() )
		{
			m_hNPC->m_debugOverlays |= OVERLAY_TEXT_BIT;
			m_hNPC->m_debugOverlays |= OVERLAY_NPC_CONDITIONS_BIT;
			m_hNPC->m_debugOverlays |= OVERLAY_NPC_ENEMIES_BIT;
			m_hNPC->m_debugOverlays |= OVERLAY_NPC_ROUTE_BIT;
			m_hNPC->m_debugOverlays |= OVERLAY_TASK_TEXT_BIT;
			m_hNPC->m_debugOverlays |= OVERLAY_NPC_FOCUS_BIT;
		}
	}

	return m_hNPC.IsValid();
}

void CBlackMesaNPCDebugSystem::OverlayNPCStats()
{
}

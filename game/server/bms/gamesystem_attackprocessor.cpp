//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Game system that ticks the registered NPC attack components
//
//=============================================================================//

#include "cbase.h"
#include "gamesystem_attackprocessor.h"
#include "attackcomponent_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CGameSystemAttackProcessor g_gameSystemAttackProcessor( "CGameSystemAttackProcessor" );

void CGameSystemAttackProcessor::FrameUpdatePostEntityThink( void )
{
	float flFrameTime = gpGlobals->frametime;

	for ( CAttackComponentBase *pComponent : m_attackComponents )
	{
		pComponent->InternalTick( flFrameTime );
	}
}

void CGameSystemAttackProcessor::OnRestore( void )
{
	for ( CAttackComponentBase *pComponent : m_attackComponents )
	{
		pComponent->MarkForRestore();
	}
}

CGameSystemAttackProcessor::CGameSystemAttackProcessor( const char *pszName ) : CAutoGameSystemPerFrame( pszName )
{
}

void CGameSystemAttackProcessor::UnRegisterAttackComponent( CAttackComponentBase *pComponent )
{
	m_attackComponents.FindAndRemove( pComponent );
}

CGameSystemAttackProcessor *GameSystemAttackProcessor( void )
{
	return &g_gameSystemAttackProcessor;
}

void CGameSystemAttackProcessor::RegisterAttackComponent( CAttackComponentBase *pComponent )
{
	m_attackComponents.AddToTail( pComponent );
}

CGameSystemAttackProcessor::~CGameSystemAttackProcessor()
{
}

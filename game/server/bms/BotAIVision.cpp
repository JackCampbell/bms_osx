//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Vision component of the BotAI bots
//
//=============================================================================//

#include "cbase.h"
#include "BotAI.h"
#include "BotAIVision.h"
#include "NextBotManager.h"
#include "entity_player_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ConVarRef NextBotBlind( "nb_blind" );

float CBotAIVision::GetMinRecognizeTime( void ) const
{
	CBotAI *me = static_cast< CBotAI * >( GetBot() );

	switch ( me->GetDifficulty() )
	{
	case 1:	return 0.5f;
	case 2:	return 0.3f;
	case 3:	return 0.2f;
	}

	return 1.0f;
}

bool CBotAIVision::IsIgnored( CBaseEntity *subject ) const
{
	CBotAI *me = static_cast< CBotAI * >( GetBot()->GetEntity() );

	if ( me->IsAttentionFocused() )
	{
		if ( !me->IsAttentionFocusedOn( subject ) )
			return false;
	}

	if ( !me->IsEnemy( subject ) )
		return false;

	return subject->IsEffectActive( EF_NODRAW );
}

bool CBotAIVision::IsVisibleEntityNoticed( CBaseEntity *subject ) const
{
	CBotAI *me = static_cast< CBotAI * >( GetBot()->GetEntity() );

	if ( me->IsAttentionFocused() )
	{
		if ( !me->IsAttentionFocusedOn( subject ) )
			return true;
	}

	if ( !me->IsEnemy( subject ) )
		return true;

	if ( subject->IsEffectActive( EF_NODRAW ) )
		return false;

	return true;
}

void CBotAIVision::Update( void )
{
	VPROF_BUDGET( "CBotAIVision::Update", "BotAI" );

	if ( m_scanTimer.IsElapsed() && !NextBotBlind.GetBool() )
	{
		IVision::Update();
	}
}

CBotAIVision::CBotAIVision( const CBotAIVisionParams &params ) : IVision( params.m_pBot ),
	m_flMaxVisionRange( params.m_flMaxVisionRange ),
	m_flDefaultFieldOfView( params.m_flDefaultFieldOfView )
{
}

void CBotAIVision::UpdatePotentiallyVisibleNPCVector( void )
{
	if ( !m_potentiallyVisibleUpdateTimer.IsElapsed() )
		return;

	m_potentiallyVisibleUpdateTimer.Start( RandomFloat( 3.0f, 4.0f ) );

	m_potentiallyVisibleNPCVector.RemoveAll();

	for ( int i = 0; i < IPlayerBaseAutoList::AutoList().Count(); ++i )
	{
		CEntityPlayerBase *pPlayerBase = static_cast< CEntityPlayerBase * >( IPlayerBaseAutoList::AutoList()[i] );
		m_potentiallyVisibleNPCVector.AddToTail( pPlayerBase );
	}

	CUtlVector< INextBot * > botVector;
	TheNextBots().CollectAllBots( &botVector );

	for ( int i = 0; i < botVector.Count(); ++i )
	{
		CBaseCombatCharacter *botEntity = botVector[i]->GetEntity();
		if ( botEntity && !botEntity->IsPlayer() )
		{
			m_potentiallyVisibleNPCVector.AddToTail( botEntity );
		}
	}
}

void CBotAIVision::CollectPotentiallyVisibleEntities( CUtlVector< CBaseEntity * > *potentiallyVisible )
{
	VPROF_BUDGET( "CBotAIVision::CollectPotentiallyVisibleEntities", "NextBot" );

	potentiallyVisible->RemoveAll();

	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *player = UTIL_PlayerByIndex( i );
		if ( player == NULL )
			continue;

		if ( FNullEnt( player->edict() ) )
			continue;

		if ( !player->IsPlayer() )
			continue;

		if ( !player->IsConnected() )
			continue;

		if ( !player->IsAlive() )
			continue;

		potentiallyVisible->AddToTail( player );
	}

	UpdatePotentiallyVisibleNPCVector();

	FOR_EACH_VEC( m_potentiallyVisibleNPCVector, it )
	{
		potentiallyVisible->AddToTail( m_potentiallyVisibleNPCVector[ it ] );
	}
}

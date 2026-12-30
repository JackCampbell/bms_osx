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

// Reaction time in seconds. The difficulty is always 1, so it is 0.5.
float CBotAIVision::GetMinRecognizeTime( void ) const
{
	CBotAI *me = static_cast< CBotAI * >( GetBot() );

	switch ( me->GetDifficulty() )
	{
#ifdef BMS_WIN32_SERVER
	case 0:	return 1.0f;
#endif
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

	if ( subject->IsEffectActive( EF_NODRAW ) )
		return true;

	return false;
}

bool CBotAIVision::IsVisibleEntityNoticed( CBaseEntity *subject ) const
{
	if ( CBotAIVision::IsIgnored( subject ) )
		return false;

	return true;
}

void CBotAIVision::Update( void )
{
	VPROF_BUDGET( "CBotAIVision::Update", "BotAI" );

	if ( !m_scanTimer.IsElapsed() || NextBotBlind.GetBool() )
		return;

	IVision::Update();
}

CBotAIVision::CBotAIVision( const CBotAIVisionParams &params ) : IVision( params.m_pBot ),
	m_flMaxVisionRange( params.m_flMaxVisionRange ),
	m_flDefaultFieldOfView( params.m_flDefaultFieldOfView )
{
}

// Besides players a bot only sees the co-op base and other bots. Ordinary NPCs only become
// known to it by hurting it (CBotMainAction::OnInjured).
void CBotAIVision::UpdatePotentiallyVisibleNPCVector( void )
{
	if ( m_potentiallyVisibleUpdateTimer.IsElapsed() )
	{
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

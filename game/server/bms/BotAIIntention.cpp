//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Intention component of the BotAI bots
//
//=============================================================================//

#include "cbase.h"
#include "BotAI.h"
#include "BotAIIntention.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CBotAIIntention::~CBotAIIntention()
{
	delete m_behavior;
}

CBotAIIntention::CBotAIIntention( CBotAI *pBot ) : IIntention( pBot )
{
	m_pBot = NULL;
	m_behavior = NULL;
}

void CBotAIIntention::Reset( void )
{
	IIntention::Reset();

	m_pBot = static_cast< CBotAI * >( GetBot()->GetEntity() );

	delete m_behavior;
	m_behavior = new Behavior< CBotAI >( InitialAction() );
}

void CBotAIIntention::Update( void )
{
	VPROF_BUDGET( "CBotAIIntention::Update", "NextBot" );

	if ( m_behavior )
		m_behavior->Update( m_pBot, GetUpdateInterval() );
}

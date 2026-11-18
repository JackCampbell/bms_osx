//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: attack the current threat.
//
//=============================================================================//

#include "cbase.h"
#include "ai_bot_attack.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotAttack::OnStart( CBotAI *me, Action< CBotAI > *priorAction )
{
	m_path.SetMinLookAheadDistance( me->GetDesiredPathLookAheadRange() );
	return Continue();
}

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotAttack::Update( CBotAI *me, float interval )
{
	return Continue();
}

//-----------------------------------------------------------------------------
const char *CBotAttack::GetName( void ) const
{
	return "Attack";
}

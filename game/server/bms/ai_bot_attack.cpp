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
bool CBotAttack::IsPossible( CBotAI *me )
{
	if ( me->GetUnknown96C() )
		return false;

	const CKnownEntity *threat = me->GetVisionInterface()->GetPrimaryKnownThreat();
	if ( !threat || threat->IsObsolete() )
		return false;

	if ( me->GetIntentionInterface()->ShouldAttack( me, threat ) == ANSWER_NO )
		return false;

	return me->IsRangeLessThan( threat->GetEntity()->GetAbsOrigin(), me->GetDesiredEngageRange() );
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

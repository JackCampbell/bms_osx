//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "ai_goalentity.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


class CAI_Goal_Throw_Prop : public CAI_GoalEntity
{
public:
	DECLARE_CLASS( CAI_Goal_Throw_Prop, CAI_GoalEntity );
	DECLARE_DATADESC();

	virtual void EnableGoal( CAI_BaseNPC* a0 );

private:
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad_lead[924 - sizeof( CAI_GoalEntity )];
#endif
	string_t	m_PropName;	// 0x39c
	// sizeof 928 (0x3a0)
};

void CAI_Goal_Throw_Prop::EnableGoal( CAI_BaseNPC *pAI )
{
	if ( !pAI )
		return;

	CBaseEntity *pProp = gEntList.FindEntityByName( NULL, STRING( m_PropName ) );
	if ( !pProp )
		return;

	variant_t value;
	value.SetEntity( pProp );
	pAI->AcceptInput( "ThrowObject", this, this, value, 0 );
}

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CAI_Goal_Throw_Prop )	// base CAI_GoalEntity
	DEFINE_KEYFIELD( m_PropName, FIELD_STRING, "PropName" ),	// +0x39c
END_DATADESC()

LINK_ENTITY_TO_CLASS( ai_goal_throw_prop, CAI_Goal_Throw_Prop );	// sizeof 928


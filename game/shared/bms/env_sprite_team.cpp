//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Sprite that is only drawn for one team
//
//=============================================================================//

#include "cbase.h"
#include "env_sprite_team.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( SpriteTeam, DT_SpriteTeam )

LINK_ENTITY_TO_CLASS( spriteteam, CSpriteTeam );

BEGIN_NETWORK_TABLE( CSpriteTeam, DT_SpriteTeam )
#ifndef CLIENT_DLL
	SendPropInt( SENDINFO( m_iOwnerEntIdx ) ),
#endif
END_NETWORK_TABLE()

#ifndef CLIENT_DLL
BEGIN_NETWORK_TABLE( CSpriteTeam, DT_SpriteTeamPredictableId )
END_NETWORK_TABLE()

BEGIN_DATADESC( CSpriteTeam )
	DEFINE_FIELD( m_iTeamNum, FIELD_INTEGER ),
	DEFINE_FIELD( m_iOwnerEntIdx, FIELD_INTEGER ),
END_DATADESC()

CSpriteTeam *CSpriteTeam::SpriteCreate( int iTeam, int iOwnerEntIdx, const char *pSpriteName, const Vector &origin, bool animate )
{
	CSpriteTeam *pSprite = CREATE_ENTITY( CSpriteTeam, "spriteteam" );
	pSprite->SpriteInit( pSpriteName, origin );
	pSprite->SetSolid( SOLID_NONE );
	UTIL_SetSize( pSprite, vec3_origin, vec3_origin );
	pSprite->SetMoveType( MOVETYPE_NONE );
	if ( animate )
		pSprite->TurnOn();

	pSprite->ChangeTeam( iTeam );
	pSprite->m_iOwnerEntIdx = iOwnerEntIdx;

	return pSprite;
}

#endif // !CLIENT_DLL

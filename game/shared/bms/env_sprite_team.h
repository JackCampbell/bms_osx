//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Sprite that everyone but its owner sees in the team's color in team games. Used by the tripmine.
//
//=============================================================================//

#ifndef ENV_SPRITE_TEAM_H
#define ENV_SPRITE_TEAM_H
#ifdef _WIN32
#pragma once
#endif

#include "Sprite.h"

#ifdef CLIENT_DLL
#define CSpriteTeam C_SpriteTeam
#endif

class CSpriteTeam : public CSprite
{
public:
	DECLARE_CLASS( CSpriteTeam, CSprite );
	DECLARE_NETWORKCLASS();
#ifdef CLIENT_DLL
	DECLARE_PREDICTABLE();

	virtual int DrawModel( int flags );
#endif
#ifndef CLIENT_DLL
	DECLARE_DATADESC();

	static CSpriteTeam *SpriteCreate( int iTeam, int iOwnerEntIdx, const char *pSpriteName, const Vector &origin, bool animate );
#endif

	CNetworkVar( int, m_iOwnerEntIdx );
};

#endif // ENV_SPRITE_TEAM_H

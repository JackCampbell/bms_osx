//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Sprite that the client does not interpolate. No code creates one; only a map could.
//
//=============================================================================//

#include "cbase.h"
#include "Sprite.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CEnv_SpriteNoInterp C_Env_SpriteNoInterp
#endif

class CEnv_SpriteNoInterp : public CSprite
{
public:
	DECLARE_CLASS( CEnv_SpriteNoInterp, CSprite );
	DECLARE_NETWORKCLASS();

#ifdef CLIENT_DLL
	virtual bool ShouldInterpolate() { return false; }
#endif
};

IMPLEMENT_NETWORKCLASS_ALIASED( Env_SpriteNoInterp, DT_Env_SpriteNoInterp )

BEGIN_NETWORK_TABLE( CEnv_SpriteNoInterp, DT_Env_SpriteNoInterp )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( env_sprite_nointerp, CEnv_SpriteNoInterp );

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Sprite that everyone but its owner sees in the team's color in team games. Used by the tripmine.
//
//=============================================================================//

#include "cbase.h"
#include "env_sprite_team.h"
#ifdef CLIENT_DLL
#include "bm_mp_teamplay_gamerules.h"
#include "c_bms_player.h"
#endif
#line 12

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( SpriteTeam, DT_SpriteTeam )

LINK_ENTITY_TO_CLASS( spriteteam, CSpriteTeam );

BEGIN_NETWORK_TABLE( CSpriteTeam, DT_SpriteTeam )
#ifdef CLIENT_DLL
	RecvPropInt( RECVINFO( m_iOwnerEntIdx ) ),
#endif
#ifndef CLIENT_DLL
	SendPropInt( SENDINFO( m_iOwnerEntIdx ) ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CSpriteTeam )
	DEFINE_PRED_FIELD( m_iTeamNum, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#endif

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

#ifdef CLIENT_DLL
int C_SpriteTeam::DrawModel( int flags )
{
	color32 clrOld = GetRenderColor();
	color32 clrDraw = clrOld;

	if ( g_pGameRules->IsMultiplayer() && g_pGameRules->IsTeamplay() && BlackMesaMPTeamplayGameRules() )
	{
		Color clrTeam( clrOld.r, clrOld.g, clrOld.b, clrOld.a );

		C_BlackMesaPlayer *pLocalPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		if ( pLocalPlayer && m_iOwnerEntIdx != pLocalPlayer->entindex() )
			BlackMesaMPTeamplayGameRules()->GetTeamColor( GetTeamNumber(), clrTeam );

		clrDraw.r = clrTeam.r();
		clrDraw.g = clrTeam.g();
		clrDraw.b = clrTeam.b();
		clrDraw.a = GetRenderColor().a;
	}

	SetRenderColor( clrDraw.r, clrDraw.g, clrDraw.b, clrDraw.a );
	int ret = BaseClass::DrawModel( flags );
	SetRenderColor( clrOld.r, clrOld.g, clrOld.b, clrOld.a );

	return ret;
}
#endif

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//
#include "cbase.h"
#include "fx.h"
#include "c_te_effect_dispatch.h"
#include "c_te_legacytempents.h"
#include "tempent.h"
#line 10
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void ShellEjectCallback( const CEffectData &data )
{
	// Use the gun angles to orient the shell
	IClientRenderable *pRenderable = data.GetRenderable();
	if ( pRenderable )
	{
		tempents->EjectBrass( data.m_vOrigin, data.m_vAngles, pRenderable->GetRenderAngles(), 0 );
	}
}

DECLARE_CLIENT_EFFECT( "ShellEject", ShellEjectCallback );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void RifleShellEjectCallback( const CEffectData &data )
{
	// Use the gun angles to orient the shell
	IClientRenderable *pRenderable = data.GetRenderable();
	if ( pRenderable )
	{
		tempents->EjectBrass( data.m_vOrigin, data.m_vAngles, pRenderable->GetRenderAngles(), 1 );
	}
}

DECLARE_CLIENT_EFFECT( "RifleShellEject", RifleShellEjectCallback );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void ShotgunShellEjectCallback( const CEffectData &data )
{
	// Use the gun angles to orient the shell
	IClientRenderable *pRenderable = data.GetRenderable();
	if ( pRenderable )
	{
		tempents->EjectBrass( data.m_vOrigin, data.m_vAngles, pRenderable->GetRenderAngles(), 2 );
	}
}

DECLARE_CLIENT_EFFECT( "ShotgunShellEject", ShotgunShellEjectCallback );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void ShellEject50CallFunTimeCallback( const CEffectData &data )
{
	IClientRenderable *pRenderable = data.GetRenderable();
	if ( pRenderable )
	{
		static const model_t *pModel = engine->LoadModel( "models/props_marines/50cal_shell.mdl" );
		if ( pModel )
		{
			Vector vecForward, vecRight, vecUp;
			AngleVectors( data.m_vAngles, &vecForward, &vecRight, &vecUp );

			QAngle ang;
			VectorAngles( -vecUp, ang );

			Vector vecVel = vecForward * random->RandomFloat( 130.0f, 180.0f )
				+ vecRight * random->RandomFloat( -30.0f, 30.0f )
				+ vecUp * random->RandomFloat( -30.0f, 30.0f );

			C_LocalTempEntity *pTemp = tempents->SpawnTempModel( pModel, data.m_vOrigin, data.m_vAngles, vecVel, 10.0f, FTENT_NEVERDIE );
			if ( pTemp )
			{
				pTemp->m_vecTempEntAngVelocity[0] = random->RandomFloat( -1024.0f, 1024.0f );
				pTemp->m_vecTempEntAngVelocity[1] = random->RandomFloat( -1024.0f, 1024.0f );
				pTemp->m_vecTempEntAngVelocity[2] = random->RandomFloat( -1024.0f, 1024.0f );

				pTemp->hitSound = BOUNCE_SHELL;
				pTemp->SetGravity( 0.4f );
				pTemp->m_flSpriteScale = 10.0f;
				pTemp->flags = ( FTENT_COLLIDEWORLD | FTENT_FADEOUT | FTENT_GRAVITY | FTENT_ROTATE | FTENT_HITSOUND );

				pTemp->SetRenderMode( kRenderNormal );
				pTemp->tempent_renderamt = 255;
			}
		}
	}
}

DECLARE_CLIENT_EFFECT( "ShellEject50CallFunTime", ShellEject50CallFunTimeCallback );



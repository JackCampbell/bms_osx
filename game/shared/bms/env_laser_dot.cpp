//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Laser dot of the RPG (rockets steer to it) and of the func_tow launcher (for show: TOWs fly straight)
//
//=============================================================================//

#include "cbase.h"
#include "env_laser_dot.h"
#ifdef CLIENT_DLL
#include "view.h"
#include "beamdraw.h"
#include "model_types.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL
BEGIN_DATADESC( CEnvLaserDot )
	DEFINE_FIELD( m_vecNormal, FIELD_VECTOR ),
	DEFINE_FIELD( m_hTargetEnt, FIELD_EHANDLE ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CEnvLaserDot, DT_EnvLaserDot )
END_SEND_TABLE()

IMPLEMENT_AUTO_LIST( iRocketTargetAutoList );

LINK_ENTITY_TO_CLASS( env_laser_dot, CEnvLaserDot );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEnvLaserDot::Precache( void )
{
	PrecacheModel( "sprites/redglow1.vmt" );
}

//-----------------------------------------------------------------------------
// Purpose: Moves the dot. Called by the weapon or launcher that owns it.
//-----------------------------------------------------------------------------
void CEnvLaserDot::Update( CBaseEntity *pTarget, const Vector &vecOrigin, const Vector &vecNormal )
{
	SetAbsOrigin( vecOrigin );
	m_vecNormal = vecNormal;
	m_hTargetEnt = pTarget;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEnvLaserDot *CEnvLaserDot::Create( const Vector &origin, CBaseEntity *pOwner )
{
	CEnvLaserDot *pLaserDot = (CEnvLaserDot *)CBaseEntity::Create( "env_laser_dot", origin, vec3_angle );

	if ( pLaserDot != NULL )
	{
		pLaserDot->SetMoveType( MOVETYPE_NONE );
		pLaserDot->AddSolidFlags( FSOLID_NOT_SOLID );
		pLaserDot->AddEffects( EF_NOSHADOW );
		pLaserDot->SetOwnerEntity( pOwner );
		pLaserDot->AddEFlags( EFL_FORCE_CHECK_TRANSMIT );
		UTIL_SetSize( pLaserDot, -Vector( 4, 4, 4 ), Vector( 4, 4, 4 ) );
	}

	return pLaserDot;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEnvLaserDot::CEnvLaserDot()
{
	m_vecNormal.Init();
	m_hTargetEnt = NULL;
}
#endif // !CLIENT_DLL

#ifdef CLIENT_DLL
#define CEnvLaserDot C_EnvLaserDot

BEGIN_DATADESC( CEnvLaserDot )
END_DATADESC()
#undef CEnvLaserDot

IMPLEMENT_CLIENTCLASS( C_EnvLaserDot, DT_EnvLaserDot, CEnvLaserDot )
BEGIN_RECV_TABLE( C_EnvLaserDot, DT_EnvLaserDot )
END_RECV_TABLE()

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool C_EnvLaserDot::ShouldDraw( void )
{
	if ( IsEffectActive( EF_NODRAW ) )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool C_EnvLaserDot::IsTransparent( void )
{
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void C_EnvLaserDot::OnDataChanged( DataUpdateType_t updateType )
{
	if ( updateType == DATA_UPDATE_CREATED )
	{
		m_hSpriteMaterial.Init( "sprites/redglow1.vmt", TEXTURE_GROUP_CLIENT_EFFECTS );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void C_EnvLaserDot::Update( C_BaseEntity *pTarget, const Vector &vecOrigin, const Vector &vecNormal )
{
	SetAbsOrigin( vecOrigin );
	m_vecNormal = vecNormal;
	m_hTargetEnt = pTarget;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// The dot is not drawn at its networked position: each client traces again from the owner's current view, so it
// does not lag behind. Rockets still follow the server's position.
int C_EnvLaserDot::DrawModel( int flags )
{
	if ( flags & ( STUDIO_SHADOWDEPTHTEXTURE | STUDIO_SSAODEPTHTEXTURE | 0x06000000 ) )
		return 0;

	C_BaseEntity *pOwner = GetOwnerEntity();
	if ( pOwner == NULL )
		return 0;

	Vector vecAttachment;
	QAngle angles;
	Vector vecDir, vecEndPos;
	float flScale = 8.0f;

	if ( !pOwner->IsDormant() )
	{
		C_BasePlayer *pPlayer = pOwner->IsPlayer() ? ToBasePlayer( pOwner ) : NULL;
		if ( pPlayer && pPlayer->IsLocalPlayer() )
		{
			vecAttachment = CurrentViewOrigin();
			vecDir = CurrentViewForward();
		}
		else
		{
			if ( pOwner->GetAttachment( pOwner->LookupAttachment( "laser" ), vecAttachment, angles ) )
			{
				AngleVectors( angles, &vecDir );
			}
			else
			{
				vecAttachment = pOwner->EyePosition();
				AngleVectors( pOwner->EyeAngles(), &vecDir );
			}
		}

		trace_t tr;
		UTIL_TraceLine( vecAttachment, vecAttachment + ( vecDir * MAX_TRACE_LENGTH ), MASK_SHOT, pOwner, COLLISION_GROUP_NONE, &tr );

		VectorMA( tr.endpos, -4.0f, vecDir, vecEndPos );

		if ( pPlayer && pOwner->IsPlayer() )
			flScale = RemapVal( ( vecEndPos - vecAttachment ).Length(), 0.0f, 256.0f, 8.0f, 16.0f );
	}
	else
	{
		vecAttachment = GetAbsOrigin();
		vecEndPos = GetAbsOrigin();
	}

	CMatRenderContextPtr pRenderContext( materials );
	pRenderContext->Bind( m_hSpriteMaterial, this );

	color32 color = { 255, 255, 255, (byte)RandomInt( 128, 255 ) };
	float flFlutter = RandomFloat( 0.9f, 1.1f );
	DrawSprite( vecEndPos, flScale * flFlutter, flScale * flFlutter, color );

	return 1;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
C_EnvLaserDot::C_EnvLaserDot()
{
	m_vecNormal.Init();
	m_hTargetEnt = NULL;
	m_hSpriteMaterial = NULL;
}
#endif // CLIENT_DLL

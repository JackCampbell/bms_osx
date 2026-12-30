//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gargantua flame thrower: the gargantua_flame particles as long as sk_gargantua_flame_length,
//			scorch marks on walls and two dynamic lights. The cl_gargflame_* light settings are read when a
//			flame starts, only the two offsets every frame. skill.cfg makes the lights far stronger than here.
//
//=============================================================================//

#include "cbase.h"
#include "particles_new.h"
#include "decals.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_gargflame_spotL_on( "cl_gargflame_spotL_on", "1", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_spotL_col_R( "cl_gargflame_spotL_col_R", "0", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_spotL_col_G( "cl_gargflame_spotL_col_G", "128", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_spotL_col_B( "cl_gargflame_spotL_col_B", "255", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_spotL_intensity( "cl_gargflame_spotL_intensity", "10000", FCVAR_CLIENTDLL, "" );	// shipped: 96000 (skill.cfg)
ConVar cl_gargflame_spotL_range( "cl_gargflame_spotL_range", "256", FCVAR_CLIENTDLL, "" );	// shipped: 768 (skill.cfg)
ConVar cl_gargflame_spotL_outer_angle( "cl_gargflame_spotL_outer_angle", "70", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_spotL_inner_angle( "cl_gargflame_spotL_inner_angle", "45", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_spotL_offset( "cl_gargflame_spotL_offset", "0 0 0", FCVAR_CLIENTDLL );
ConVar cl_gargflame_pointL_on( "cl_gargflame_pointL_on", "1", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_pointL_col_R( "cl_gargflame_pointL_col_R", "0", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_pointL_col_G( "cl_gargflame_pointL_col_G", "128", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_pointL_col_B( "cl_gargflame_pointL_col_B", "255", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_pointL_intensity( "cl_gargflame_pointL_intensity", "10000", FCVAR_CLIENTDLL, "" );	// shipped: 32000 (skill.cfg)
ConVar cl_gargflame_pointL_range( "cl_gargflame_pointL_range", "256", FCVAR_CLIENTDLL, "" );
ConVar cl_gargflame_pointL_offset( "cl_gargflame_pointL_offset", "0 0 0", FCVAR_CLIENTDLL );

class C_EnvGargantuaFlame : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_EnvGargantuaFlame, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_EnvGargantuaFlame()
	{
		m_pSpotLight = NULL;
		m_pPointLight = NULL;
	}

	virtual ~C_EnvGargantuaFlame()
	{
		StopFlame();
	}

	virtual void ClientThink( void );
	virtual void Spawn( void );
	virtual void UpdateOnRemove( void );
	virtual void NotifyShouldTransmit( ShouldTransmitState_t state );

private:
	void StopFlame( void )
	{
		if ( m_pFlame )
		{
			m_pFlame->StopEmission();
			m_pFlame->SetControlPointEntity( 0, NULL );
			m_pFlame->SetControlPointEntity( 1, NULL );
			m_pFlame = NULL;
		}
	}

	float m_flNextDecalTime;
	CNewParticleEffect *m_pFlame;
	newCodeLight_Spot_t *m_pSpotLight;
	newCodeLight_Point_t *m_pPointLight;

	static int s_nScorchDecal;
};

int C_EnvGargantuaFlame::s_nScorchDecal;

IMPLEMENT_CLIENTCLASS_DT( C_EnvGargantuaFlame, DT_EnvGargantuaFlame, CEnvGargantuaFlame )
END_RECV_TABLE()

void C_EnvGargantuaFlame::ClientThink( void )
{
	static ConVarRef sk_gargantua_flame_length( "sk_gargantua_flame_length" );

	if ( !GetBaseEntity() )
	{
		SetNextClientThink( CLIENT_THINK_NEVER );
		return;
	}

	Vector vecForward, vecRight, vecUp;
	AngleVectors( GetAbsAngles(), &vecForward, &vecRight, &vecUp );

	if ( m_pSpotLight )
	{
		Vector vecOffset;
		float flOffset[3];
		UTIL_StringToFloatArray( flOffset, 3, cl_gargflame_spotL_offset.GetString() );
		vecOffset.x = flOffset[0];
		vecOffset.y = flOffset[1];
		vecOffset.z = flOffset[2];
		// Trap: multiplies axis by axis. Only an offset with three equal numbers moves the light along the flame.
		CodeSpotLightSetOriginAngles( m_pSpotLight, GetAbsOrigin() + vecForward * vecOffset, GetAbsAngles() );
	}

	if ( m_pPointLight )
	{
		float flOffset[3];
		UTIL_StringToFloatArray( flOffset, 3, cl_gargflame_pointL_offset.GetString() );
		Vector vecOffset( flOffset[0], flOffset[1], flOffset[2] );
		CodeLightSetOrigin( m_pPointLight, GetAbsOrigin() + vecForward * vecOffset );
	}

	if ( !m_pFlame )
	{
		m_pFlame = ParticleProp()->Create( "gargantua_flame", PATTACH_ABSORIGIN_FOLLOW, 0 );
		if ( !m_pFlame )
		{
			SetNextClientThink( CLIENT_THINK_NEVER );
			return;
		}
	}

	trace_t tr;
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecForward * sk_gargantua_flame_length.GetFloat(), MASK_SOLID_BRUSHONLY, GetBaseEntity(), COLLISION_GROUP_NONE, &tr );

	m_pFlame->SetControlPoint( 0, tr.startpos );
	m_pFlame->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
	m_pFlame->SetControlPoint( 1, tr.endpos );
	m_pFlame->SetControlPointOrientation( 0, -vecForward, -vecRight, vecUp );

	if ( tr.DidHit() && gpGlobals->curtime > m_flNextDecalTime )
	{
		tr.m_pEnt->AddDecal( tr.startpos, tr.endpos, tr.endpos, tr.hitbox, s_nScorchDecal, true, tr );
		m_flNextDecalTime = gpGlobals->curtime + 0.1f;
	}
}

void C_EnvGargantuaFlame::Spawn( void )
{
	BaseClass::Spawn();

	if ( cl_gargflame_spotL_on.GetBool() )
	{
		newCodeLight_Spot_t *pSpot = g_NewRenderer.CreateCodeSpotLight( 1 );
		if ( pSpot )
		{
			m_pSpotLight = pSpot;
			CodeSpotLightActive( pSpot ) = true;
			CodeSpotLightUnknown60( pSpot ) = 2;
			CodeSpotLightSetOriginAngles( pSpot, GetAbsOrigin(), GetAbsAngles() );
			CodeSpotLightColor( pSpot ).x = GammaToLinearFullRange( cl_gargflame_spotL_col_R.GetFloat() / 255.0f );
			CodeSpotLightColor( pSpot ).y = GammaToLinearFullRange( cl_gargflame_spotL_col_G.GetFloat() / 255.0f );
			CodeSpotLightColor( pSpot ).z = GammaToLinearFullRange( cl_gargflame_spotL_col_B.GetFloat() / 255.0f );
			CodeSpotLightIntensity( pSpot ) = cl_gargflame_spotL_intensity.GetFloat();
			CodeSpotLightRange( pSpot ) = cl_gargflame_spotL_range.GetFloat();
			CodeSpotLightOuterAngle( pSpot ) = DEG2RAD( cl_gargflame_spotL_outer_angle.GetFloat() );
			CodeSpotLightInnerAngle( pSpot ) = DEG2RAD( cl_gargflame_spotL_inner_angle.GetFloat() );
			CodeSpotLightUnknown4c( pSpot ) = 2.0f;
			CodeSpotLightStyle( pSpot ) = 0;
			pSpot->m_nQualityLevel = 2;
			g_NewRenderer.AddCodeSpotLight( pSpot );

			Vector vecOffset;
			float flOffset[3];
			UTIL_StringToFloatArray( flOffset, 3, cl_gargflame_spotL_offset.GetString() );
			vecOffset.x = flOffset[0];
			vecOffset.y = flOffset[1];
			vecOffset.z = flOffset[2];
			CodeSpotLightSetOriginAngles( pSpot, GetAbsOrigin() + vecOffset, GetAbsAngles() );
		}
	}

	if ( cl_gargflame_pointL_on.GetBool() )
	{
		newCodeLight_Point_t *pPoint = g_NewRenderer.CreateCodePointLight( 1 );
		if ( pPoint )
		{
			m_pPointLight = pPoint;
			pPoint->m_bActive = true;
			pPoint->m_nUnknown34[1] = 2;
			pPoint->m_vecColor.x = GammaToLinearFullRange( cl_gargflame_pointL_col_R.GetFloat() / 255.0f );
			pPoint->m_vecColor.y = GammaToLinearFullRange( cl_gargflame_pointL_col_G.GetFloat() / 255.0f );
			pPoint->m_vecColor.z = GammaToLinearFullRange( cl_gargflame_pointL_col_B.GetFloat() / 255.0f );
			pPoint->m_flMaxDist = cl_gargflame_pointL_intensity.GetFloat();
			pPoint->m_flRange = cl_gargflame_pointL_range.GetFloat();
			CodeLightStyle( pPoint ) = 0;
			pPoint->m_nQualityLevel = 2;
			g_NewRenderer.AddCodeLight( pPoint );

			Vector vecOffset;
			float flOffset[3];
			UTIL_StringToFloatArray( flOffset, 3, cl_gargflame_pointL_offset.GetString() );
			vecOffset.x = flOffset[0];
			vecOffset.y = flOffset[1];
			vecOffset.z = flOffset[2];
			CodeLightSetOrigin( pPoint, GetAbsOrigin() + vecOffset );
		}
	}
}

void C_EnvGargantuaFlame::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();

	if ( m_pSpotLight )
	{
		g_NewRenderer.RemoveCodeSpotLight( m_pSpotLight );
		g_NewRenderer.FreeCodeSpotLight( m_pSpotLight );
		m_pSpotLight = NULL;
	}

	if ( m_pPointLight )
	{
		g_NewRenderer.RemoveCodeLight( m_pPointLight );
		g_NewRenderer.FreeCodePointLight( m_pPointLight );
		m_pPointLight = NULL;
	}
}

void C_EnvGargantuaFlame::NotifyShouldTransmit( ShouldTransmitState_t state )
{
	BaseClass::NotifyShouldTransmit( state );

	if ( state == SHOULDTRANSMIT_END )
	{
		if ( m_pFlame )
		{
			m_pFlame->StopEmission();
			m_pFlame->SetControlPointEntity( 0, NULL );
			m_pFlame->SetControlPointEntity( 1, NULL );
			m_pFlame = NULL;
		}
	}
	else if ( state == SHOULDTRANSMIT_START )
	{
		m_flNextDecalTime = gpGlobals->curtime;
		s_nScorchDecal = decalsystem->GetDecalIndexForName( "Scorch" );
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

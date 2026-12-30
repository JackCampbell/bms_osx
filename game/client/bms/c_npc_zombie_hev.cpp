//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: HEV zombie's flashlight (code spot light plus an optional shadowed
//			point light where the beam hits)
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ZOMBIE_HEV_FLASHLIGHT_INTENSITY	3500.0f
#define ZOMBIE_HEV_FLASHLIGHT_RANGE		2350.0f

// Only for zombies whose map keyvalue FlashLight_Shadows is on: 0 = no shadows, 1 = spot light shadows, 2 = also a
// shadowed point light where the beam lands. The 2nd_ cvars are for that point light. Read when the light is created.
ConVar sk_zombie_hev_flashlight_shadow( "sk_zombie_hev_flashlight_shadow", "1", FCVAR_CHEAT );
ConVar sk_zombie_hev_flashlight_2nd_intensity_multiplier( "sk_zombie_hev_flashlight_2nd_intensity_multiplier", "0.75", FCVAR_CHEAT );
ConVar sk_zombie_hev_flashlight_2nd_pos_offset( "sk_zombie_hev_flashlight_2nd_pos_offset", "2.0f", FCVAR_CHEAT );

class C_NPC_Zombie_Hev : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Zombie_Hev, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	C_NPC_Zombie_Hev()
	{
		m_pSpotLight = NULL;
		m_pPointLight = NULL;
		m_nEnableFlashLightShadows = 0;
	}

	virtual ~C_NPC_Zombie_Hev()
	{
		SetNextClientThink( CLIENT_THINK_NEVER );
		DestroyLights();
	}

	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void ClientThink( void );

	void DestroyLights( void );

private:
	newCodeLight_Spot_t *m_pSpotLight;
	newCodeLight_Point_t *m_pPointLight;
	int m_flashlightStatusNetwork;
	int m_nEnableFlashLightShadows;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Zombie_Hev, DT_NPC_Zombie_Hev, CNPC_Zombie_Hev )
	RecvPropInt( RECVINFO( m_flashlightStatusNetwork ) ),
	RecvPropInt( RECVINFO( m_nEnableFlashLightShadows ) ),
END_RECV_TABLE()

void C_NPC_Zombie_Hev::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

void C_NPC_Zombie_Hev::ClientThink( void )
{
	if ( !m_flashlightStatusNetwork )
	{
		if ( m_pSpotLight )
			m_pSpotLight->m_bActive = false;
		if ( m_pPointLight )
			m_pSpotLight->m_bActive = false;

		BaseClass::ClientThink();
		return;
	}

	if ( m_pSpotLight )
		m_pSpotLight->m_bActive = true;
	// Both of these tests set the spot light again, so the point light (mode 2) stays on when the flashlight is off.
	if ( m_pPointLight )
		m_pSpotLight->m_bActive = true;

	if ( !m_pSpotLight )
	{
		m_pSpotLight = g_NewRenderer.CreateCodeSpotLight( 0 );
		if ( m_pSpotLight )
		{
			m_pSpotLight->m_bActive = true;
			m_pSpotLight->m_nUnknown60 = 2;
			m_pSpotLight->m_vecColor.x = GammaToLinearFullRange( 1.0f );
			m_pSpotLight->m_vecColor.y = GammaToLinearFullRange( 1.0f );
			m_pSpotLight->m_vecColor.z = GammaToLinearFullRange( 1.0f );
			m_pSpotLight->m_flMaxDist = ZOMBIE_HEV_FLASHLIGHT_INTENSITY;	// despite its name, the brightness
			m_pSpotLight->m_flRange = ZOMBIE_HEV_FLASHLIGHT_RANGE;
			CodeSpotLightUnknown34( m_pSpotLight ) = 1.0f;
			m_pSpotLight->m_flOuterAngle = DEG2RAD( 60.0f );
			m_pSpotLight->m_flInnerAngle = DEG2RAD( 30.0f );
			m_pSpotLight->m_flUnknown4c = 2.0f;

			if ( m_nEnableFlashLightShadows && sk_zombie_hev_flashlight_shadow.GetInt() > 0 )
			{
				CodeSpotLightEnableShadow( m_pSpotLight );
				m_pSpotLight->m_Face.m_flNearZ = 10.0f;
			}

			g_NewRenderer.AddCodeSpotLight( m_pSpotLight );

			if ( m_nEnableFlashLightShadows && sk_zombie_hev_flashlight_shadow.GetInt() == 2 )
			{
				m_pPointLight = g_NewRenderer.CreateCodePointLight( 0 );
				if ( m_pPointLight )
				{
					m_pPointLight->m_bActive = true;
					m_pPointLight->m_nUnknown34[1] = 2;
					m_pPointLight->m_vecColor.x = GammaToLinearFullRange( 1.0f );
					m_pPointLight->m_vecColor.y = GammaToLinearFullRange( 1.0f );
					m_pPointLight->m_vecColor.z = GammaToLinearFullRange( 1.0f );
					m_pPointLight->m_flMaxDist = sk_zombie_hev_flashlight_2nd_intensity_multiplier.GetFloat() * ZOMBIE_HEV_FLASHLIGHT_INTENSITY;
					m_pPointLight->m_flRange = ZOMBIE_HEV_FLASHLIGHT_RANGE;
					CodeLightUnknown34( m_pPointLight ) = 0.1f;
					CodeLightEnableShadows( m_pPointLight );
					g_NewRenderer.AddCodeLight( m_pPointLight );
				}
			}
		}
	}
	else
	{
		Vector vecOrigin;
		QAngle angAngles;
		GetAttachment( LookupAttachment( "flashlight" ), vecOrigin, angAngles );
		CodeSpotLightSetOriginAngles( m_pSpotLight, vecOrigin, angAngles );

		if ( m_pPointLight )
		{
			Vector vecEnd = vecOrigin + m_pSpotLight->m_vecDirection * m_pSpotLight->m_flRange;

			trace_t tr;
			UTIL_TraceHull( vecOrigin, vecEnd, Vector( -1.5f, -1.5f, -1.5f ), Vector( 1.5f, 1.5f, 1.5f ), MASK_SOLID | MASK_VISIBLE_AND_NPCS, NULL, &tr );

			if ( tr.DidHit() )
			{
				float flDist = MAX( 0.01f, ( tr.endpos - vecOrigin ).Length() - sk_zombie_hev_flashlight_2nd_pos_offset.GetFloat() );
				CodeLightSetOrigin( m_pPointLight, vecOrigin + m_pSpotLight->m_vecDirection * flDist );
			}
		}
	}

	BaseClass::ClientThink();
}

void C_NPC_Zombie_Hev::DestroyLights( void )
{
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

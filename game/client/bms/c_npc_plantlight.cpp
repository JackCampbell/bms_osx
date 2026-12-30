//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen light plant (glow sprite and code light)
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "beamdraw.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Colour and flicker style come from the light presets named below, brightness from the server (key Intensity).
class C_NPC_PlantLight final : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_PlantLight, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	C_NPC_PlantLight();
	virtual ~C_NPC_PlantLight();

	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual int DrawModel( int flags );

private:
	void SetupLight( void )
	{
		if ( m_iPlantType == 0 )
		{
			g_NewRenderer.GetLightPreset( "PlantLight.Light", (color32 *)&m_LightColor, NULL, &m_nLightStyle );
			m_flGlowScale = 0.2f;						// Sprite size / 64
		}
		else
		{
			g_NewRenderer.GetLightPreset( "PlantLightStalker.Light", (color32 *)&m_LightColor, NULL, &m_nLightStyle );
			m_flGlowScale = 0.3f;
		}

		m_pLight = g_NewRenderer.CreateCodePointLight( 1 );
		if ( m_pLight )
		{
			m_pLight->m_bActive = true;
			m_pLight->m_nUnknown34[1] = 2;
			m_pLight->m_vecColor.x = GammaToLinearFullRange( m_LightColor.r() / 255.0f );
			m_pLight->m_vecColor.y = GammaToLinearFullRange( m_LightColor.g() / 255.0f );
			m_pLight->m_vecColor.z = GammaToLinearFullRange( m_LightColor.b() / 255.0f );
			// Despite its name this member is the brightness; m_flRange is the distance
			m_pLight->m_flMaxDist = m_intensityCurrent;
			CodeLightStyle( m_pLight ) = m_nLightStyle;
			m_pLight->m_flRange = random->RandomInt( 64, 128 );	// Random per plant, in units
			g_NewRenderer.AddCodeLight( m_pLight );
		}

		m_GlowMaterial.Init( "particle/particle_glow_04_additive", TEXTURE_GROUP_OTHER );
	}

	newCodeLight_Point_t *m_pLight;
	Color m_LightColor;
	int m_nLightStyle;
	CMaterialReference m_GlowMaterial;
	int m_iPlantType;
	float m_intensityCurrent;
	float m_intensityTargeted;
	float m_flGlowScale;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_PlantLight, DT_NPC_PlantLight, CNPCPlantLight )
	RecvPropFloat( RECVINFO( m_intensityCurrent ) ),
	RecvPropFloat( RECVINFO( m_intensityTargeted ) ),
	RecvPropInt( RECVINFO( m_iPlantType ) ),
END_RECV_TABLE()

C_NPC_PlantLight::C_NPC_PlantLight() : m_pLight( NULL )
{
}

C_NPC_PlantLight::~C_NPC_PlantLight()
{
	if ( m_pLight )
	{
		g_NewRenderer.RemoveCodeLight( m_pLight );
		g_NewRenderer.FreeCodePointLight( m_pLight );
	}
}

void C_NPC_PlantLight::OnDataChanged( DataUpdateType_t updateType )
{
	if ( updateType == DATA_UPDATE_CREATED )
	{
		SetupLight();
	}

	BaseClass::OnDataChanged( updateType );
}

int C_NPC_PlantLight::DrawModel( int flags )
{
#ifdef _MSC_VER
	if ( BaseClass::DrawModel( flags ) && m_lifeState == LIFE_ALIVE && IsBoneAccessAllowed() )
#else
	if ( BaseClass::DrawModel( flags ) && IsAlive() && IsBoneAccessAllowed() )
#endif
	{
		Vector vecLight;
#ifdef _MSC_VER
		C_BaseAnimating::GetAttachment( C_BaseAnimating::LookupAttachment( "light" ), vecLight );
#else
		GetAttachment( LookupAttachment( "light" ), vecLight );
#endif

		if ( m_pLight )
		{
#ifdef _MSC_VER
			CodeLightSetOrigin( m_pLight, vecLight + RandomVector( 4.0f, 4.0f ) );
#else
			Vector vecJitter( rand() % 1, rand() % 1, rand() % 1 );
			CodeLightSetOrigin( m_pLight, vecLight + vecJitter + Vector( 4, 4, 4 ) );
#endif
			m_pLight->m_flMaxDist = m_intensityCurrent;
		}

		if ( m_intensityCurrent > 0 )
		{
			CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
			pRenderContext->Bind( m_GlowMaterial, this );

			color32 color;
			color.r = m_LightColor.r();
			color.g = m_LightColor.g();
			color.b = m_LightColor.b();
			color.a = RemapVal( m_intensityCurrent, 0.0f, m_intensityTargeted, 0.0f, 255.0f );
			DrawSprite( vecLight, m_flGlowScale * 64.0f, m_flGlowScale * 64.0f, color );
		}
	}

	return 0;
}

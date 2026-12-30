//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Interloper barrel (pod light with cookie and shadows). Color is the map's "PodLightColor"; brightness and
//			flicker come from the preset "PropXenIntBarrel" in cfg/dynlightscript.txt.
//
//=============================================================================//

#include "cbase.h"
#include "recvproxy_color.h"
#include "c_physicsprop.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_intbarrel_dlights_mode( "cl_intbarrel_dlights_mode", "3", 0, "0:OFF 1:ON 2:CookiesON 3:DynamicShadowsON - Lights/Cookies/Shadows will only TurnON if they are activated in hammer on particular pods. \nThis is just a global override for testing. \n" );
ConVar cl_intbarrel_dlights_nearZ( "cl_intbarrel_dlights_nearZ", "64", 0, "" );
ConVar cl_intbarrel_dlights_range( "cl_intbarrel_dlights_range", "1000", 0, "" );

class C_XenIntBarrel : public C_PhysicsProp
{
public:
	DECLARE_CLASS( C_XenIntBarrel, C_PhysicsProp );
	DECLARE_CLIENTCLASS();

	C_XenIntBarrel();

	virtual void OnRestore( void );
	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void Spawn( void );
	virtual void UpdateVisibility( void );
	virtual void CreateLightEffects( void );
	virtual void UpdateOnRemove( void );
	virtual void ClientThink( void );

	void UpdateLightColor( void );

private:
	newCodeLight_Point_t *m_pLight;
	Color m_LightColor;
	float m_flLightIntensity;
	int m_nLightStyle;
	bool m_bEnablePodLight;
	bool m_bEnableShadows;
	color32 m_PodLightColor32;
};

IMPLEMENT_CLIENTCLASS_DT( C_XenIntBarrel, DT_XenIntBarrel, CXenIntBarrel )
	RecvPropBool( RECVINFO( m_bEnablePodLight ) ),
	RecvPropBool( RECVINFO( m_bEnableShadows ) ),
	RecvPropInt( RECVINFO( m_PodLightColor32 ), 0, RecvProxy_Int32ToColor32 ),
END_RECV_TABLE()

C_XenIntBarrel::C_XenIntBarrel()
{
	m_pLight = NULL;
	m_bEnablePodLight = true;
	m_bEnableShadows = false;
	g_NewRenderer.GetLightPreset( "PropXenIntBarrel", (color32 *)&m_LightColor, &m_flLightIntensity, &m_nLightStyle );
}

void C_XenIntBarrel::UpdateLightColor( void )
{
	m_LightColor = Color( m_PodLightColor32.r, m_PodLightColor32.g, m_PodLightColor32.b, m_PodLightColor32.a );
	if ( m_pLight )
	{
		m_pLight->m_vecColor.x = GammaToLinearFullRange( m_LightColor.r() / 255.0f );
		m_pLight->m_vecColor.y = GammaToLinearFullRange( m_LightColor.g() / 255.0f );
		m_pLight->m_vecColor.z = GammaToLinearFullRange( m_LightColor.b() / 255.0f );
	}
}

void C_XenIntBarrel::OnRestore( void )
{
	BaseClass::OnRestore();

	OnDataChanged( DATA_UPDATE_CREATED );
	OnDataChanged( DATA_UPDATE_DATATABLE_CHANGED );
}

void C_XenIntBarrel::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( m_pLight )
	{
		if ( !m_bEnablePodLight )
		{
			g_NewRenderer.RemoveCodeLight( m_pLight );
			g_NewRenderer.FreeCodePointLight( m_pLight );
			m_pLight = NULL;
		}
		else
		{
			UpdateLightColor();
		}
	}
	else if ( m_bEnablePodLight )
	{
		CreateLightEffects();
	}
}

void C_XenIntBarrel::Spawn( void )
{
	BaseClass::Spawn();

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

void C_XenIntBarrel::UpdateVisibility( void )
{
	BaseClass::UpdateVisibility();

	if ( m_pLight )
	{
		m_pLight->m_bActive = ( IsVisible() && !IsEffectActive( EF_NODRAW ) ) ? true : false;
	}
}

void C_XenIntBarrel::CreateLightEffects( void )
{
	if ( !cl_intbarrel_dlights_mode.GetInt() )
		return;

	BaseClass::CreateLightEffects();

	if ( m_pLight || !m_bEnablePodLight )
		return;

	m_pLight = g_NewRenderer.CreateCodePointLight( 2 );
	if ( !m_pLight )
		return;

	m_pLight->m_bActive = true;
	m_pLight->m_nUnknown34[1] = 2;
	UpdateLightColor();
	// m_flMaxDist is the brightness, whatever its name says. The distance is m_flRange below.
	m_pLight->m_flMaxDist = m_flLightIntensity;
	CodeLightStyle( m_pLight ) = m_nLightStyle;

	if ( cl_intbarrel_dlights_mode.GetInt() > 1 )
	{
		m_pLight->m_bHasCookie = true;
		m_pLight->m_CookieTexture.Init( materials->FindTexture( "lights/lightcookie_intbarrel.vtf", TEXTURE_GROUP_CLIENT_EFFECTS ) );
	}

	m_pLight->m_flRange = cl_intbarrel_dlights_range.GetFloat();

	int nShadowType = ( g_NewRenderer.NumFreeMediumShadowSlots() > 20 ) ? 1 : 0;
	if ( m_bEnableShadows && cl_intbarrel_dlights_mode.GetInt() > 2 )
	{
		CodeLightEnableShadows( m_pLight );
		for ( int i = 0; i < 6; i++ )
		{
			m_pLight->m_Faces[i].m_flNearZ = cl_intbarrel_dlights_nearZ.GetFloat();
			m_pLight->m_Faces[i].m_nShadowRes = nShadowType;
		}
	}

	g_NewRenderer.AddCodeLight( m_pLight );
}

void C_XenIntBarrel::UpdateOnRemove( void )
{
	if ( m_pLight )
	{
		g_NewRenderer.RemoveCodeLight( m_pLight );
		g_NewRenderer.FreeCodePointLight( m_pLight );
		m_pLight = NULL;
	}

	BaseClass::UpdateOnRemove();
}

void C_XenIntBarrel::ClientThink( void )
{
	BaseClass::ClientThink();

	if ( IsVisible() && m_pLight )
	{
		Vector vecUp;
		GetVectors( NULL, NULL, &vecUp );
		Vector vecOrigin = GetAbsOrigin() + vecUp * 64.0f;
		CodeLightSetOrigin( m_pLight, vecOrigin );
		VMatrix matLight = SetupMatrixOrgAngles( vecOrigin, GetAbsAngles() );
		matLight.InverseGeneral( m_pLight->m_matCookie );
	}
}

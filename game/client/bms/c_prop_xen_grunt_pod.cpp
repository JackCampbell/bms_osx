//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen grunt pods (pod light with cookie and shadows). Color is the map's "PodLightColor"; brightness and
//			flicker come from the preset "PropXenGruntPod" in cfg/dynlightscript.txt.
//
//=============================================================================//

#include "cbase.h"
#include "recvproxy_color.h"
#include "c_physicsprop.h"
#include "c_props.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_agruntpod_dlights_mode( "cl_agruntpod_dlights_mode", "3", 0, "0:OFF 1:ON 2:CookiesON 3:DynamicShadowsON - Lights/Cookies/Shadows will only TurnON if they are activated in hammer on particular pods. \nThis is just a global override for testing. \n" );
ConVar cl_agruntpod_dlights_nearZ( "cl_agruntpod_dlights_nearZ", "64", 0, "" );
ConVar cl_agruntpod_dlights_range( "cl_agruntpod_dlights_range", "1000", 0, "" );

#define DECLARE_XEN_GRUNT_POD( className, baseClassName )						\
class className : public baseClassName											\
{																				\
public:																			\
	DECLARE_CLASS( className, baseClassName );									\
	DECLARE_CLIENTCLASS();														\
																				\
	className();																\
																				\
	virtual void OnRestore( void );												\
	virtual void OnDataChanged( DataUpdateType_t updateType );					\
	virtual void Spawn( void );													\
	virtual void UpdateVisibility( void );										\
	virtual void CreateLightEffects( void );									\
	virtual void UpdateOnRemove( void );										\
	virtual void ClientThink( void );											\
																				\
	void UpdateLightColor( void );												\
																				\
private:																		\
	newCodeLight_Point_t *m_pLight;												\
	Color m_LightColor;															\
	float m_flLightIntensity;													\
	int m_nLightStyle;															\
	bool m_bEnablePodLight;														\
	bool m_bEnableShadows;														\
	color32 m_PodLightColor32;													\
};

DECLARE_XEN_GRUNT_POD( C_XenGruntPod, C_PhysicsProp )
DECLARE_XEN_GRUNT_POD( C_DynamicXenGruntPod, C_DynamicProp )

IMPLEMENT_CLIENTCLASS_DT( C_XenGruntPod, DT_XenGruntPod, CXenGruntPod )
	RecvPropBool( RECVINFO( m_bEnablePodLight ) ),
	RecvPropBool( RECVINFO( m_bEnableShadows ) ),
	RecvPropInt( RECVINFO( m_PodLightColor32 ), 0, RecvProxy_Int32ToColor32 ),
END_RECV_TABLE()

#define IMPLEMENT_XEN_GRUNT_POD_CTOR( className )								\
className::className()															\
{																				\
	m_pLight = NULL;															\
	m_bEnablePodLight = true;													\
	m_bEnableShadows = false;													\
	g_NewRenderer.GetLightPreset( "PropXenGruntPod", (color32 *)&m_LightColor, &m_flLightIntensity, &m_nLightStyle ); \
}																				\
																				\
void className::UpdateLightColor( void )										\
{																				\
	m_LightColor = Color( m_PodLightColor32.r, m_PodLightColor32.g, m_PodLightColor32.b, m_PodLightColor32.a ); \
	if ( m_pLight )																\
	{																			\
		m_pLight->m_vecColor.x = GammaToLinearFullRange( m_LightColor.r() / 255.0f ); \
		m_pLight->m_vecColor.y = GammaToLinearFullRange( m_LightColor.g() / 255.0f ); \
		m_pLight->m_vecColor.z = GammaToLinearFullRange( m_LightColor.b() / 255.0f ); \
	}																			\
}

IMPLEMENT_XEN_GRUNT_POD_CTOR( C_XenGruntPod )

IMPLEMENT_CLIENTCLASS_DT( C_DynamicXenGruntPod, DT_DynamicXenGruntPod, CDynamicXenGruntPod )
	RecvPropBool( RECVINFO( m_bEnablePodLight ) ),
	RecvPropBool( RECVINFO( m_bEnableShadows ) ),
	RecvPropInt( RECVINFO( m_PodLightColor32 ), 0, RecvProxy_Int32ToColor32 ),
END_RECV_TABLE()

IMPLEMENT_XEN_GRUNT_POD_CTOR( C_DynamicXenGruntPod )

#define IMPLEMENT_XEN_GRUNT_POD_ONRESTORE( className )							\
void className::OnRestore( void )												\
{																				\
	BaseClass::OnRestore();														\
																				\
	OnDataChanged( DATA_UPDATE_CREATED );										\
	OnDataChanged( DATA_UPDATE_DATATABLE_CHANGED );								\
}

IMPLEMENT_XEN_GRUNT_POD_ONRESTORE( C_XenGruntPod )
IMPLEMENT_XEN_GRUNT_POD_ONRESTORE( C_DynamicXenGruntPod )

#define IMPLEMENT_XEN_GRUNT_POD_ONDATACHANGED( className )						\
void className::OnDataChanged( DataUpdateType_t updateType )					\
{																				\
	BaseClass::OnDataChanged( updateType );										\
																				\
	if ( m_pLight )																\
	{																			\
		if ( !m_bEnablePodLight )												\
		{																		\
			g_NewRenderer.RemoveCodeLight( m_pLight );							\
			g_NewRenderer.FreeCodePointLight( m_pLight );						\
			m_pLight = NULL;													\
		}																		\
		else																	\
		{																		\
			UpdateLightColor();													\
		}																		\
	}																			\
	else if ( m_bEnablePodLight )												\
	{																			\
		CreateLightEffects();													\
	}																			\
}

IMPLEMENT_XEN_GRUNT_POD_ONDATACHANGED( C_XenGruntPod )
IMPLEMENT_XEN_GRUNT_POD_ONDATACHANGED( C_DynamicXenGruntPod )

#define IMPLEMENT_XEN_GRUNT_POD_SPAWN( className )								\
void className::Spawn( void )													\
{																				\
	BaseClass::Spawn();															\
																				\
	SetNextClientThink( CLIENT_THINK_ALWAYS );									\
}

IMPLEMENT_XEN_GRUNT_POD_SPAWN( C_XenGruntPod )
IMPLEMENT_XEN_GRUNT_POD_SPAWN( C_DynamicXenGruntPod )

#define IMPLEMENT_XEN_GRUNT_POD_UPDATEVISIBILITY( className )					\
void className::UpdateVisibility( void )										\
{																				\
	BaseClass::UpdateVisibility();												\
																				\
	if ( m_pLight )																\
	{																			\
		m_pLight->m_bActive = ( IsVisible() && !IsEffectActive( EF_NODRAW ) ) ? true : false;	\
	}																			\
}

IMPLEMENT_XEN_GRUNT_POD_UPDATEVISIBILITY( C_XenGruntPod )
IMPLEMENT_XEN_GRUNT_POD_UPDATEVISIBILITY( C_DynamicXenGruntPod )

void C_XenGruntPod::CreateLightEffects( void )
{
	if ( !cl_agruntpod_dlights_mode.GetInt() )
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
	m_pLight->m_flMaxDist = m_flLightIntensity;
	CodeLightStyle( m_pLight ) = m_nLightStyle;

	if ( cl_agruntpod_dlights_mode.GetInt() > 1 )
	{
		m_pLight->m_bHasCookie = true;
		m_pLight->m_CookieTexture.Init( materials->FindTexture( "lights/lightcookie_agruntpod.vtf", TEXTURE_GROUP_CLIENT_EFFECTS ) );
	}

	m_pLight->m_flRange = cl_agruntpod_dlights_range.GetFloat();

	int nHigh = g_NewRenderer.NumFreeMediumShadowSlots() > 20 ? 1 : 0;
	if ( m_bEnableShadows && cl_agruntpod_dlights_mode.GetInt() > 2 )
	{
		CodeLightEnableShadows( m_pLight );
		for ( int i = 0; i < 6; i++ )
		{
			m_pLight->m_Faces[i].m_flNearZ = cl_agruntpod_dlights_nearZ.GetFloat();
			m_pLight->m_Faces[i].m_nShadowRes = nHigh;
		}
	}

	g_NewRenderer.AddCodeLight( m_pLight );
}

void C_DynamicXenGruntPod::CreateLightEffects( void )
{
	if ( !cl_agruntpod_dlights_mode.GetInt() )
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
	m_pLight->m_flMaxDist = m_flLightIntensity;
	CodeLightStyle( m_pLight ) = m_nLightStyle;
	m_pLight->m_bHasCookie = true;
	m_pLight->m_CookieTexture.Init( materials->FindTexture( "lights/lightcookie_agruntpod.vtf", TEXTURE_GROUP_CLIENT_EFFECTS ) );

	if ( cl_agruntpod_dlights_mode.GetInt() > 1 )
	{
		m_pLight->m_bHasCookie = true;
		m_pLight->m_CookieTexture.Init( materials->FindTexture( "lights/lightcookie_agruntpod.vtf", TEXTURE_GROUP_CLIENT_EFFECTS ) );
	}

	m_pLight->m_flRange = cl_agruntpod_dlights_range.GetFloat();

	int nHigh = g_NewRenderer.NumFreeMediumShadowSlots() > 20 ? 1 : 0;
	if ( m_bEnableShadows && cl_agruntpod_dlights_mode.GetInt() > 2 )
	{
		CodeLightEnableShadows( m_pLight );
		for ( int i = 0; i < 6; i++ )
		{
			m_pLight->m_Faces[i].m_flNearZ = cl_agruntpod_dlights_nearZ.GetFloat();
			m_pLight->m_Faces[i].m_nShadowRes = nHigh;
		}
	}

	g_NewRenderer.AddCodeLight( m_pLight );
}

#define IMPLEMENT_XEN_GRUNT_POD_UPDATEONREMOVE( className )						\
void className::UpdateOnRemove( void )											\
{																				\
	if ( m_pLight )																\
	{																			\
		g_NewRenderer.RemoveCodeLight( m_pLight );								\
		g_NewRenderer.FreeCodePointLight( m_pLight );							\
		m_pLight = NULL;														\
	}																			\
																				\
	BaseClass::UpdateOnRemove();												\
}

IMPLEMENT_XEN_GRUNT_POD_UPDATEONREMOVE( C_XenGruntPod )
IMPLEMENT_XEN_GRUNT_POD_UPDATEONREMOVE( C_DynamicXenGruntPod )

#define IMPLEMENT_XEN_GRUNT_POD_CLIENTTHINK( className )						\
void className::ClientThink( void )												\
{																				\
	BaseClass::ClientThink();													\
																				\
	if ( IsVisible() && m_pLight )												\
	{																			\
		Vector vecUp;															\
		GetVectors( NULL, NULL, &vecUp );										\
		Vector vecOrigin = GetAbsOrigin() + vecUp * 64.0f;						\
		CodeLightSetOrigin( m_pLight, vecOrigin );								\
		VMatrix matLight = SetupMatrixOrgAngles( vecOrigin, GetAbsAngles() );	\
		matLight.InverseGeneral( m_pLight->m_matCookie );						\
	}																			\
}

IMPLEMENT_XEN_GRUNT_POD_CLIENTTHINK( C_XenGruntPod )
IMPLEMENT_XEN_GRUNT_POD_CLIENTTHINK( C_DynamicXenGruntPod )

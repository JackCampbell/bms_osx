//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Alien controller (brain glow light and material proxy)
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "functionproxy.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define XONTROLLER_GLOW_FADE_TIME		2.5f

class C_NPC_Xontroller : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Xontroller, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	C_NPC_Xontroller()
	{
		m_bIsGlowing = false;
		m_bWasGlowing = false;
		m_flGlowChangeTime = -16384.0f;
		m_pLight = NULL;
		m_vecLightColor.Init( 1.0f, 0.5f, 0.25f );
		m_flLightIntensity = 4096.0f;
		m_nLightStyle = 0;
	}

	virtual void UpdateOnRemove( void );
	virtual void ClientThink( void );
	virtual void OnDataChanged( DataUpdateType_t updateType );

#ifdef _MSC_VER
	float GetGlowFraction( void );
#else
	float GetGlowFraction( void )
	{
		float flMin = IsAlive() ? 0.0625f : 0.0f;
		float flCurTime = gpGlobals->curtime;

		float flFraction;
		if ( m_bIsGlowing )
		{
			flFraction = flCurTime - m_flGlowChangeTime;
		}
		else
		{
			flFraction = ( m_flGlowChangeTime + XONTROLLER_GLOW_FADE_TIME ) - flCurTime;
		}

		flFraction /= XONTROLLER_GLOW_FADE_TIME;
		if ( flFraction < flMin )
		{
			flFraction = flMin;
		}
		else if ( flFraction > 1.0f )
		{
			flFraction = 1.0f;
		}

		return flFraction;
	}
#endif

private:
	bool m_bIsGlowing;
	bool m_bWasGlowing;
	float m_flGlowChangeTime;
	newCodeLight_Point_t *m_pLight;
	Vector m_vecLightColor;
	float m_flLightIntensity;
	int m_nLightStyle;

	friend class CMaterialProxyControllerCharge;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Xontroller, DT_NPC_Xontroller, CNPC_Xontroller )
	RecvPropBool( RECVINFO( m_bIsGlowing ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( npc_xontroller, C_NPC_Xontroller );

void C_NPC_Xontroller::UpdateOnRemove( void )
{
	if ( m_pLight )
	{
		g_NewRenderer.RemoveCodeLight( m_pLight );
		g_NewRenderer.FreeCodePointLight( m_pLight );
		m_pLight = NULL;
	}
}

void C_NPC_Xontroller::ClientThink( void )
{
	if ( !m_pLight )
		return;

	Vector vecBrain = GetAbsOrigin();
	GetAttachment( "brain", vecBrain );
	m_pLight->m_flMaxDist = m_flLightIntensity * GetGlowFraction();
	m_pLight->m_flRange = m_flLightIntensity * 0.375f * GetGlowFraction();
	CodeLightSetOrigin( m_pLight, vecBrain );
}

//-----------------------------------------------------------------------------
// Purpose: Glow of the controller's brain while it charges
//-----------------------------------------------------------------------------
class CMaterialProxyControllerCharge : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );
};

void CMaterialProxyControllerCharge::OnBind( void *pC_BaseEntity )
{
	C_BaseAnimating *pAnimating = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
#ifdef _MSC_VER
	if ( pAnimating && FClassnameIs( pAnimating, "npc_xontroller" ) )
	{
		SetFloatResult( static_cast< C_NPC_Xontroller * >( pAnimating )->GetGlowFraction() );
		return;
	}
#else
	if ( pAnimating )
	{
		if ( FClassnameIs( pAnimating, "npc_xontroller" ) )
		{
			C_NPC_Xontroller *pXontroller = static_cast< C_NPC_Xontroller * >( pAnimating );
			float flMin = pXontroller->IsAlive() ? 0.0625f : 0.0f;
			float flCurTime = gpGlobals->curtime;
			float flFraction;
			if ( pXontroller->m_bIsGlowing )
				flFraction = flCurTime - pXontroller->m_flGlowChangeTime;
			else
				flFraction = ( pXontroller->m_flGlowChangeTime + XONTROLLER_GLOW_FADE_TIME ) - flCurTime;
			flFraction /= XONTROLLER_GLOW_FADE_TIME;
			if ( flFraction < flMin )
				flFraction = flMin;
			else if ( flFraction > 1.0f )
				flFraction = 1.0f;
			SetFloatResult( flFraction );
			return;
		}
	}
#endif
	SetFloatResult( 0.0f );
}

void C_NPC_Xontroller::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	float flCurTime = gpGlobals->curtime;
#ifdef _MSC_VER
	if ( m_bIsGlowing != m_bWasGlowing )
	{
		m_bWasGlowing = m_bIsGlowing;
		m_flGlowChangeTime = flCurTime;
	}
#else
	if ( m_bWasGlowing != m_bIsGlowing )
	{
		m_flGlowChangeTime = flCurTime;
		m_bWasGlowing = m_bIsGlowing;
	}
#endif

	if ( !m_pLight )
	{
		m_pLight = g_NewRenderer.CreateCodePointLight( 1 );
		if ( m_pLight )
		{
			Color color;
			g_NewRenderer.GetLightPreset( "Controller.BrainGlow", (color32 *)&color, &m_flLightIntensity, &m_nLightStyle );
			m_vecLightColor.x = GammaToLinearFullRange( color.r() / 255.0f );
			m_vecLightColor.y = GammaToLinearFullRange( color.g() / 255.0f );
			m_vecLightColor.z = GammaToLinearFullRange( color.b() / 255.0f );

			m_pLight->m_bActive = true;
			m_pLight->m_nUnknown34[1] = 2;
			m_pLight->m_vecColor = m_vecLightColor;
			m_pLight->m_flMaxDist = m_flLightIntensity * GetGlowFraction();
			m_pLight->m_flRange = m_flLightIntensity * 0.375f * GetGlowFraction();
			CodeLightUnknown34( m_pLight ) = 0.125f;
			CodeLightStyle( m_pLight ) = m_nLightStyle;
			g_NewRenderer.AddCodeLight( m_pLight );
		}
	}

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

#ifdef _MSC_VER
float C_NPC_Xontroller::GetGlowFraction( void )
{
	float flMin = IsAlive() ? 0.0625f : 0.0f;
	float flCurTime = gpGlobals->curtime;
	float flFraction = m_bIsGlowing
		? ( flCurTime - m_flGlowChangeTime )
		: ( ( m_flGlowChangeTime - flCurTime ) + XONTROLLER_GLOW_FADE_TIME );
	flFraction /= XONTROLLER_GLOW_FADE_TIME;
	return flFraction < flMin ? flMin : ( flFraction > 1.0f ? 1.0f : flFraction );
}
#endif

EXPOSE_INTERFACE( CMaterialProxyControllerCharge, IMaterialProxy, "ControllerCharge" IMATERIAL_PROXY_INTERFACE_VERSION );

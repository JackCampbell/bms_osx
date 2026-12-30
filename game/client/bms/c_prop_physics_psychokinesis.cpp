//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Physics props held by psychokinesis: glow state and the material
//			proxy that ramps the glow in and out.
//
//=============================================================================//

#include "cbase.h"
#include "c_physicsprop.h"
#include "functionproxy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// The server switches the glow on when the prop is lifted and off when the throw is over
// (attackcomponent_psychokinesis.cpp). It takes 1.25 s to come and go.
class C_PropPhysicsPsychokinesis : public C_PhysicsProp
{
public:
	DECLARE_CLASS( C_PropPhysicsPsychokinesis, C_PhysicsProp );
	DECLARE_CLIENTCLASS();

	C_PropPhysicsPsychokinesis()
	{
		m_bIsGlowing = false;
		m_bWasGlowing = false;
		m_flGlowChangeTime = -16384.0f;
	}

	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void ClientThink() {}
	virtual void UpdateOnRemove() {}

#ifdef _MSC_VER
	__declspec(noinline)
#endif
	float GetChargeAmount() const
	{
		float flCurTime = gpGlobals->curtime;
		float flCharge;
		if ( m_bIsGlowing )
		{
			flCharge = flCurTime - m_flGlowChangeTime;
		}
		else
		{
			flCharge = ( m_flGlowChangeTime - flCurTime ) + 1.25f;
		}

		return Clamp( flCharge * 0.8f, 0.0f, 1.0f );
	}

	bool	m_bIsGlowing;
	bool	m_bWasGlowing;
	float	m_flGlowChangeTime;
};

IMPLEMENT_CLIENTCLASS_DT( C_PropPhysicsPsychokinesis, DT_PropPhysicsPsychokinesis, CPropPhysicsPsychokinesis )
	RecvPropBool( RECVINFO( m_bIsGlowing ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( prop_physics_psychokinesis, C_PropPhysicsPsychokinesis );

// Material proxy "PsychokinesisCharge": 0 to 1 times "scale". Works on prop_physics_psychokinesis only.
class CMaterialProxyPsychokinesisCharge : public CResultProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( void *pC_BaseEntity );

private:
	float m_flScale;
};

EXPOSE_INTERFACE( CMaterialProxyPsychokinesisCharge, IMaterialProxy, "PsychokinesisCharge" IMATERIAL_PROXY_INTERFACE_VERSION );

void CMaterialProxyPsychokinesisCharge::OnBind( void *pC_BaseEntity )
{
	C_BaseAnimating *pAnimating = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
	if ( !pAnimating || !FClassnameIs( pAnimating, "prop_physics_psychokinesis" ) )
	{
		SetFloatResult( 0.0f );
		return;
	}

	C_PropPhysicsPsychokinesis *pProp = static_cast< C_PropPhysicsPsychokinesis * >( pAnimating );
	SetFloatResult( pProp->GetChargeAmount() * m_flScale );
}

void C_PropPhysicsPsychokinesis::OnDataChanged( DataUpdateType_t updateType )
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

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

bool CMaterialProxyPsychokinesisCharge::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	m_flScale = pKeyValues->GetFloat( "scale", 1.0f );
	return CResultProxy::Init( pMaterial, pKeyValues );
}

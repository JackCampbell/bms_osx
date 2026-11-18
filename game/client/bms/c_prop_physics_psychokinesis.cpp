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
#if 0 // NamesMatch( const char *, const char * ) is in c_baseentity.h
FORCEINLINE bool NamesMatch( const char *pszQuery, const char *pszNameToMatch )
{
	if ( !pszNameToMatch )
		return ( !pszQuery || *pszQuery == 0 || *pszQuery == '*' );

	// If the pointers are identical, we're identical
	if ( pszNameToMatch == pszQuery )
		return true;

	while ( *pszNameToMatch && *pszQuery )
	{
		unsigned char cName = *pszNameToMatch;
		unsigned char cQuery = *pszQuery;
		// simple ascii case conversion
		if ( cName == cQuery )
			;
		else if ( cName - 'A' <= (unsigned char)'Z' - 'A' && cName - 'A' + 'a' == cQuery )
			;
		else if ( cName - 'a' <= (unsigned char)'z' - 'a' && cName - 'a' + 'A' == cQuery )
			;
		else
			break;
		++pszNameToMatch;
		++pszQuery;
	}

	if ( *pszQuery == 0 && *pszNameToMatch == 0 )
		return true;

	if ( *pszQuery == '*' )
		return true;

	return false;
}
#endif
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

	bool	m_bIsGlowing;
	bool	m_bWasGlowing;
	float	m_flGlowChangeTime;
};

IMPLEMENT_CLIENTCLASS_DT( C_PropPhysicsPsychokinesis, DT_PropPhysicsPsychokinesis, CPropPhysicsPsychokinesis )
	RecvPropBool( RECVINFO( m_bIsGlowing ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( prop_physics_psychokinesis, C_PropPhysicsPsychokinesis );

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
	if ( !pAnimating || !NamesMatch( "prop_physics_psychokinesis", pAnimating->GetClassname() ) )
	{
		SetFloatResult( 0.0f );
		return;
	}

	C_PropPhysicsPsychokinesis *pProp = static_cast< C_PropPhysicsPsychokinesis * >( pAnimating );

	float flCurTime = gpGlobals->curtime;
	float flCharge;
	if ( pProp->m_bIsGlowing )
	{
		flCharge = flCurTime - pProp->m_flGlowChangeTime;
	}
	else
	{
		flCharge = ( pProp->m_flGlowChangeTime + 1.25f ) - flCurTime;
	}

	flCharge = MAX( MIN( flCharge * 0.8f, 1.0f ), 0.0f );
	SetFloatResult( flCharge * m_flScale );
}

void C_PropPhysicsPsychokinesis::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	float flCurTime = gpGlobals->curtime;
	if ( m_bWasGlowing != m_bIsGlowing )
	{
		m_flGlowChangeTime = flCurTime;
		m_bWasGlowing = m_bIsGlowing;
	}

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

bool CMaterialProxyPsychokinesisCharge::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	m_flScale = pKeyValues->GetFloat( "scale", 1.0f );
	return CResultProxy::Init( pMaterial, pKeyValues );
}

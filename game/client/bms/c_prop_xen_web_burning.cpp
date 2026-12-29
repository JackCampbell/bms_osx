//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the burnable Xen web.
//
//=============================================================================//

#include "cbase.h"
#include "c_props.h"
#include "c_prop_xen_web_burning.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_PropWebBurnable : public C_DynamicProp
{
public:
	DECLARE_CLASS( C_PropWebBurnable, C_DynamicProp );
	DECLARE_CLIENTCLASS();

	C_PropWebBurnable();
	virtual ~C_PropWebBurnable() {}

private:
	float			m_fBurnFactor;
};

IMPLEMENT_CLIENTCLASS_DT( C_PropWebBurnable, DT_PropWebBurnable, CPropWebBurnable )
	RecvPropFloat( RECVINFO( m_fBurnFactor ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( prop_web_burnable, C_PropWebBurnable );

EXPOSE_INTERFACE( CMaterialProxyWebBurnFactor, IMaterialProxy, "WebBurnFactorProxy" IMATERIAL_PROXY_INTERFACE_VERSION );

C_PropWebBurnable::C_PropWebBurnable()
{
	m_fBurnFactor = 0.0f;
}

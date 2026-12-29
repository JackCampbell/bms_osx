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

	float GetBurnFactor() const { return m_fBurnFactor; }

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

#if defined( _M_IX86 )
void CMaterialProxyWebBurnFactor::OnBind( void *pC_BaseEntity )
{
	if ( BindArgToEntity( pC_BaseEntity ) )
	{
		C_BaseAnimating *pEntity = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
		if ( pEntity )
		{
			if ( FClassnameIs( pEntity, "prop_web_burnable" ) )
			{
				SetFloatResult( static_cast<C_PropWebBurnable *>( pEntity )->GetBurnFactor() );
				return;
			}
			Warning( "MaterialProxyWebBurnFactor::OnBind - BaseEntity NULL ?? \n" );
		}
		else
		{
			Warning( "MaterialProxyWebBurnFactor::OnBind - pEntity NULL ?? \n" );
		}

		SetFloatResult( 0.0f );
	}
	else
	{
		Warning( "MaterialProxyWebBurnFactor::OnBind - BaseEntity NULL ?? \n" );
	}
}
#endif

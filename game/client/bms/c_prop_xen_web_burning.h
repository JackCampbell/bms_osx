//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Burn factor material proxy shared by burnable webs and the Nihilanth's shield.
//
//=============================================================================//

#ifndef C_PROP_XEN_WEB_BURNING_H
#define C_PROP_XEN_WEB_BURNING_H
#ifdef _WIN32
#pragma once
#endif

#include "functionproxy.h"
#include "c_props.h"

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

// "WebBurnFactorProxy" in a .vmt: writes how far the web has burnt, 0 to 1, to the proxy's resultVar.
class CMaterialProxyWebBurnFactor : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity )
	{
#if defined( _MSC_VER ) || defined( OSX )
		if ( BindArgToEntity( pC_BaseEntity ) )
		{
			C_BaseAnimating *pEntity = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
			if ( pEntity )
			{
				if ( pEntity->ClassMatches( "prop_web_burnable" ) )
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
#else
#ifdef PLATFORM_64BITS
		if ( !BindArgToEntity( pC_BaseEntity ) )
			return;
#endif
		C_BaseAnimating *pAnimating = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
		if ( pAnimating && FClassnameIs( pAnimating, "prop_nihi_shield" ) )
			return;
		SetFloatResult( 0.0f );
#endif
	}
};

#endif // C_PROP_XEN_WEB_BURNING_H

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

class CMaterialProxyWebBurnFactor : public CResultProxy
{
public:
#if defined( _M_IX86 )
	virtual void OnBind( void *pC_BaseEntity );
#else
	virtual void OnBind( void *pC_BaseEntity )
	{
		C_BaseAnimating *pAnimating = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
		if ( pAnimating && FClassnameIs( pAnimating, "prop_nihi_shield" ) )
			return;

		SetFloatResult( 0.0f );
	}
#endif
};

#endif // C_PROP_XEN_WEB_BURNING_H

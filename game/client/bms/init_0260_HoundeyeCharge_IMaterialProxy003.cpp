//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Houndeye charge-up material proxy.
//
//=============================================================================//

#include "cbase.h"
#include "functionproxy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CProxyHoundeyeCharge : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );
};

void CProxyHoundeyeCharge::OnBind( void *pC_BaseEntity )
{
	C_BaseAnimating *pAnimating = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
	if ( pAnimating->GetSequenceActivity( pAnimating->GetSequence() ) != ACT_RANGE_ATTACK1 )
	{
		SetFloatResult( 0.0f );
		return;
	}

	SetFloatResult( sin( M_PI * ( ( pAnimating->GetCycle() - 0.2f ) / ( 0.85f - 0.2f ) ) ) );
}

EXPOSE_INTERFACE( CProxyHoundeyeCharge, IMaterialProxy, "HoundeyeCharge" IMATERIAL_PROXY_INTERFACE_VERSION );

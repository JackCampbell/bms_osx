//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxy HoundeyeCharge: glow during the attack animation. Parameter: resultVar.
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
	if ( pAnimating->GetSequenceActivity( pAnimating->GetSequence() ) == ACT_RANGE_ATTACK1 )
	{
		// 0 at 20% of the animation, 1 in the middle, 0 again at 85%. Not clamped: the result is negative
		// before and after that (down to -0.82 in the first frame).
		float flFrac = RemapVal( pAnimating->GetCycle(), 0.2f, 0.85f, 0.0f, 1.0f );
		SetFloatResult( sin( M_PI * flFrac ) );
		return;
	}
	SetFloatResult( 0.0f );
}

EXPOSE_INTERFACE( CProxyHoundeyeCharge, IMaterialProxy, "HoundeyeCharge" IMATERIAL_PROXY_INTERFACE_VERSION );

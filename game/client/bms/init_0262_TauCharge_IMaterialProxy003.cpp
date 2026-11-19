//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Tau cannon charge material proxy.
//
//=============================================================================//

#include "cbase.h"
#include "functionproxy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CTauCharge : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );
};

void CTauCharge::OnBind( void *pC_BaseEntity )
{
	// TODO: retail reads C_BlackMesaBaseWeapon vtable slot 479 (a float the tau cannon overrides
	// with a client-only member at +0xae0) from dynamic_cast<C_BlackMesaBaseWeapon *>( pPlayer->GetActiveWeapon() );
	// that virtual is not declared in bms_weapon_base.h yet.
	SetFloatResult( 0.0f );
}

EXPOSE_INTERFACE( CTauCharge, IMaterialProxy, "TauCharge" IMATERIAL_PROXY_INTERFACE_VERSION );

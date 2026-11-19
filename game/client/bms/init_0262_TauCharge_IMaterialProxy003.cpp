//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Tau cannon charge material proxy.
//
//=============================================================================//

#include "cbase.h"
#include "functionproxy.h"
#include "bms_weapon_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CTauCharge : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );
};

void CTauCharge::OnBind( void *pC_BaseEntity )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer )
	{
		C_BaseCombatWeapon *pWeapon = pPlayer->GetActiveWeapon();
		if ( pWeapon )
		{
			C_BlackMesaBaseWeapon *pBMWeapon = dynamic_cast< C_BlackMesaBaseWeapon * >( pWeapon );
			if ( pBMWeapon )
			{
				SetFloatResult( pBMWeapon->GetChargeLevel() );
				return;
			}
		}
	}

	SetFloatResult( 0.0f );
}

EXPOSE_INTERFACE( CTauCharge, IMaterialProxy, "TauCharge" IMATERIAL_PROXY_INTERFACE_VERSION );

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxy FlashyWeapon: 1 at the start of the view model's primary or secondary attack
//			animation, falling to 0 at its end; otherwise 0. Parameter: resultVar.
//			Only for animated models: OnBind does not check for others and would crash.
//
//=============================================================================//

#include "cbase.h"
#include "functionproxy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CFlashyWeapon : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );
};

void CFlashyWeapon::OnBind( void *pC_BaseEntity )
{
	if ( !pC_BaseEntity )
	{
		SetFloatResult( 0.0f );
		return;
	}

	C_BaseAnimating *pAnimating = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
	Activity activity = pAnimating->GetSequenceActivity( pAnimating->GetSequence() );
	if ( activity == ACT_VM_PRIMARYATTACK || activity == ACT_VM_SECONDARYATTACK )
	{
		SetFloatResult( 1.0f - pAnimating->GetCycle() );
	}
	else
	{
		SetFloatResult( 0.0f );
	}
}

EXPOSE_INTERFACE( CFlashyWeapon, IMaterialProxy, "FlashyWeapon" IMATERIAL_PROXY_INTERFACE_VERSION );

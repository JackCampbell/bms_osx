//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxy: the female assassin's cloak blend, for the NPC itself and for the
//			weapons it holds.
//
//=============================================================================//

#include "cbase.h"
#include "functionproxy.h"
#include "c_basecombatweapon.h"
#include "c_npc_human_assassin.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CProxyAssassinCloak : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );

private:
	float GetCloakBlend( C_BaseAnimating *pAnimating );
};

float CProxyAssassinCloak::GetCloakBlend( C_BaseAnimating *pAnimating )
{
	C_NPC_Human_Assassin *pAssassin = NULL;
	if ( pAnimating->IsNPC() )
	{
		pAssassin = dynamic_cast< C_NPC_Human_Assassin * >( pAnimating );
	}
	else
	{
		C_BaseCombatWeapon *pWeapon = dynamic_cast< C_BaseCombatWeapon * >( pAnimating );
		if ( pWeapon )
		{
			pAssassin = dynamic_cast< C_NPC_Human_Assassin * >( pWeapon->GetOwner() );
		}
	}

	if ( pAssassin )
		return pAssassin->GetCloakBlend();

	float flResult = 0.0f;
	return flResult;
}

void CProxyAssassinCloak::OnBind( void *pC_BaseEntity )
{
	if ( !pC_BaseEntity )
	{
		SetFloatResult( 0.0f );
		return;
	}

	C_BaseAnimating *pAnimating = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
	if ( !pAnimating || pAnimating->IsPlayer() )
	{
		SetFloatResult( 0.0f );
		return;
	}

	SetFloatResult( GetCloakBlend( pAnimating ) );
}

EXPOSE_INTERFACE( CProxyAssassinCloak, IMaterialProxy, "AssassinCloak" IMATERIAL_PROXY_INTERFACE_VERSION );

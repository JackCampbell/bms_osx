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
};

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

	if ( !pAnimating->IsNPC() )
	{
		C_NPC_Human_Assassin *pAssassin = NULL;
		C_BaseCombatWeapon *pWeapon = dynamic_cast< C_BaseCombatWeapon * >( pAnimating );
		if ( pWeapon )
		{
			C_BaseCombatCharacter *pOwner = pWeapon->GetOwner();
			if ( pOwner )
			{
				pAssassin = dynamic_cast< C_NPC_Human_Assassin * >( pOwner );
			}
		}

		SetFloatResult( pAssassin ? pAssassin->GetCloakBlend() : 0.0f );
		return;
	}

	C_NPC_Human_Assassin *pAssassin = dynamic_cast< C_NPC_Human_Assassin * >( pAnimating );
	SetFloatResult( pAssassin ? pAssassin->GetCloakBlend() : 0.0f );
}

EXPOSE_INTERFACE( CProxyAssassinCloak, IMaterialProxy, "AssassinCloak" IMATERIAL_PROXY_INTERFACE_VERSION );

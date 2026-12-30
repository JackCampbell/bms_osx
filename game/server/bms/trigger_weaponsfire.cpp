//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Trigger touched by grenades and ragdolls. The entity is called trigger_weaponfire. The usual spawnflags and
//			the filter key are ignored.
//
//=============================================================================//

#include "cbase.h"
#include "triggers.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CTriggerWeaponFire : public CTriggerMultiple
{
public:
	DECLARE_CLASS( CTriggerWeaponFire, CBaseTrigger );
	DECLARE_DATADESC();

	virtual bool PassesTriggerFilters( CBaseEntity *pOther )
	{
		// Thrown grenades and projectiles. Bullets never touch triggers.
		if ( pOther->GetFlags() & FL_GRENADE )
			return true;

		if ( FClassnameIs( pOther, "physics_prop_ragdoll" ) || FClassnameIs( pOther, "prop_ragdoll" ) )
			return true;

		return false;
	}
};

BEGIN_DATADESC( CTriggerWeaponFire )
END_DATADESC()

LINK_ENTITY_TO_CLASS( trigger_weaponfire, CTriggerWeaponFire );

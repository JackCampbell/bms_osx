//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Damage filter that passes damage from attackers or inflictors of a class. With neither spawnflag set
//			nothing passes. Only for damage: used as a trigger's filter it lets everything through.
//
//=============================================================================//

#include "cbase.h"
#include "filters.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_FILTER_DAMAGE_CLASS_ATTACKER		1			// who did it, such as npc_human_grunt
#define SF_FILTER_DAMAGE_CLASS_INFLICTOR	2			// what hit, such as the grenade itself

class FilterDamageClass : public CBaseFilter
{
	DECLARE_CLASS( FilterDamageClass, CBaseFilter );
	DECLARE_DATADESC();

public:
	bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity );

	bool PassesDamageFilterImpl( const CTakeDamageInfo &info )
	{
		if ( m_iszClass != NULL_STRING )
		{
			if ( info.GetAttacker() && HasSpawnFlags( SF_FILTER_DAMAGE_CLASS_ATTACKER ) )
			{
				if ( info.GetAttacker()->ClassMatches( STRING( m_iszClass ) ) )
					return true;
			}

			if ( info.GetInflictor() && HasSpawnFlags( SF_FILTER_DAMAGE_CLASS_INFLICTOR ) )
			{
				if ( info.GetInflictor()->ClassMatches( STRING( m_iszClass ) ) )
					return true;
			}
		}

		return false;
	}

	string_t m_iszClass;
};

LINK_ENTITY_TO_CLASS( filter_damage_class, FilterDamageClass );

BEGIN_DATADESC( FilterDamageClass )
	DEFINE_KEYFIELD( m_iszClass, FIELD_STRING, "filterclass" ),
END_DATADESC()

bool FilterDamageClass::PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity )
{
	return true;
}

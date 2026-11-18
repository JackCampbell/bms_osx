//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Damage filter that passes damage from attackers or inflictors of a class
//
//=============================================================================//

#include "cbase.h"
#include "filters.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_FILTER_DAMAGE_CLASS_ATTACKER		1
#define SF_FILTER_DAMAGE_CLASS_INFLICTOR	2

class FilterDamageClass : public CBaseFilter
{
	DECLARE_CLASS( FilterDamageClass, CBaseFilter );
	DECLARE_DATADESC();

public:
	bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity );

	bool PassesDamageFilterImpl( const CTakeDamageInfo &info )
	{
		if ( m_iszClass == NULL_STRING )
			return false;

		CBaseEntity *pAttacker = info.GetAttacker();
		if ( pAttacker && HasSpawnFlags( SF_FILTER_DAMAGE_CLASS_ATTACKER ) && pAttacker->ClassMatches( m_iszClass ) )
			return true;

		CBaseEntity *pInflictor = info.GetInflictor();
		if ( pInflictor && HasSpawnFlags( SF_FILTER_DAMAGE_CLASS_INFLICTOR ) && pInflictor->ClassMatches( m_iszClass ) )
			return true;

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

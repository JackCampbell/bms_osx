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

static FORCEINLINE bool NamesMatch( const char *pszQuery, string_t nameToMatch )
{
	// If the pointers are identical, we're identical
	if ( pszQuery == *( (const char **)&nameToMatch ) )
		return true;

	if ( nameToMatch == NULL_STRING )
		return (!pszQuery || *pszQuery == 0 || *pszQuery == '*');

	const char *pszNameToMatch = STRING(nameToMatch);

	while ( *pszNameToMatch && *pszQuery )
	{
		unsigned char cName = *pszNameToMatch;
		unsigned char cQuery = *pszQuery;
		// simple ascii case conversion
		if ( cName == cQuery )
			;
		else if ( cName - 'A' <= (unsigned char)'Z' - 'A' && cName - 'A' + 'a' == cQuery )
			;
		else if ( cName - 'a' <= (unsigned char)'z' - 'a' && cName - 'a' + 'A' == cQuery )
			;
		else
			break;
		++pszNameToMatch;
		++pszQuery;
	}

	if ( *pszQuery == 0 && *pszNameToMatch == 0 )
		return true;

	// @TODO (toml 03-18-03): Perhaps support real wildcards. Right now, only thing supported is trailing *
	if ( *pszQuery == '*' )
		return true;

	return false;
}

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
		if ( pAttacker && HasSpawnFlags( SF_FILTER_DAMAGE_CLASS_ATTACKER ) && NamesMatch( STRING( m_iszClass ), pAttacker->m_iClassname ) )
			return true;

		CBaseEntity *pInflictor = info.GetInflictor();
		if ( pInflictor && HasSpawnFlags( SF_FILTER_DAMAGE_CLASS_INFLICTOR ) && NamesMatch( STRING( m_iszClass ), pInflictor->m_iClassname ) )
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

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Filter that passes entities with any of the given FL_ flags set
//
//=============================================================================//

#include "cbase.h"
#include "filters.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class FilterActivatorFlag : public CBaseFilter
{
	DECLARE_CLASS( FilterActivatorFlag, CBaseFilter );
	DECLARE_DATADESC();

public:
	bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity );

	int m_nFlag;
};

LINK_ENTITY_TO_CLASS( filter_activator_flag, FilterActivatorFlag );

BEGIN_DATADESC( FilterActivatorFlag )
	DEFINE_KEYFIELD( m_nFlag, FIELD_INTEGER, "flag" ),
END_DATADESC()

bool FilterActivatorFlag::PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity )
{
	return ( pEntity->GetFlags() & m_nFlag ) != 0;
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Parents one named entity to another: ParentEntities "<parent name> <child name>".
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_LOGIC_PARENT_FIRE_ONCE	1					// removes itself after the first success
#define SF_LOGIC_PARENT_TELEPORT	2					// first moves the child onto the parent's origin and angles

class CLogicParent : public CLogicalEntity
{
public:
	DECLARE_CLASS( CLogicParent, CLogicalEntity );
	DECLARE_DATADESC();

	void InputParentEntities( inputdata_t &inputdata )
	{
		char *pszParams = (char *)inputdata.value.String();

		// Trap: strtok cuts the map's own copy of the text in two, so the same output only works the first time.
		char *pszParentName = strtok( pszParams, " " );
		CBaseEntity *pParent = gEntList.FindEntityByName( NULL, pszParentName );
		char *pszChildName = strtok( NULL, " " );
		CBaseEntity *pChild = gEntList.FindEntityByName( NULL, pszChildName );
		if ( !pChild || !pParent )
			return;

		if ( m_spawnflags & SF_LOGIC_PARENT_TELEPORT )
		{
			pChild->Teleport( &pParent->GetAbsOrigin(), &pParent->GetAbsAngles(), NULL );
		}

		pChild->SetParent( pParent );

		m_OnFired.FireOutput( inputdata.pActivator, this );

		if ( HasSpawnFlags( SF_LOGIC_PARENT_FIRE_ONCE ) )
		{
			UTIL_Remove( this );
		}
	}

private:
	COutputEvent m_OnFired;
};

LINK_ENTITY_TO_CLASS( logic_parent, CLogicParent );

BEGIN_DATADESC( CLogicParent )
	DEFINE_INPUTFUNC( FIELD_STRING, "ParentEntities", InputParentEntities ),
	DEFINE_OUTPUT( m_OnFired, "OnFired" ),
END_DATADESC()

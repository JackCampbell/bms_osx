//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Map entity that lets level designers tweak the multiplayer rules
//
//=============================================================================//

#include "cbase.h"
#include "bm_mp_gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class EntityMpGameRules : public CPointEntity
{
public:
	DECLARE_CLASS( EntityMpGameRules, CPointEntity );
	DECLARE_DATADESC();

	void EnableCanisterDrops( inputdata_t &inputdata );
	void DisableCanisterDrops( inputdata_t &inputdata );
	void SetPointsPerFrag( inputdata_t &inputdata );
};

BEGIN_DATADESC( EntityMpGameRules )
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableCanisterDrops", EnableCanisterDrops ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableCanisterDrops", DisableCanisterDrops ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetPointsPerFrag", SetPointsPerFrag ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( game_mp_gamerules, EntityMpGameRules );

void EntityMpGameRules::EnableCanisterDrops( inputdata_t &inputdata )
{
	BlackMesaMPGameRules()->SetDropCanistersOnDeath( true );
}

void EntityMpGameRules::SetPointsPerFrag( inputdata_t &inputdata )
{
	int nPoints = inputdata.value.Int();
	BlackMesaMPGameRules()->m_nPointsPerFrag = nPoints;
}

void EntityMpGameRules::DisableCanisterDrops( inputdata_t &inputdata )
{
	BlackMesaMPGameRules()->SetDropCanistersOnDeath( false );
}

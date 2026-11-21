//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Nihilanth's portals.
//
//=============================================================================//

#include "cbase.h"
#include "c_npc_nihi_portals.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_NihiPortalsBase, DT_NihiPortalsBase, CNihiPortalsBase )
	RecvPropInt( RECVINFO( m_nState ) ),
	RecvPropFloat( RECVINFO( m_fTimeToActivate ) ),
	RecvPropFloat( RECVINFO( m_fTimeToDie ) ),
	RecvPropBool( RECVINFO( m_bLightNeeded ) ),
END_RECV_TABLE()

C_NihiPortalsBase::C_NihiPortalsBase()
{
	m_nState = 0;
	m_bLightNeeded = false;
	m_fTimeToActivate = 0.0f;
	m_fTimeToDie = 0.0f;
}

C_NihiPortalsBase::~C_NihiPortalsBase()
{
}

void C_NihiPortalsBase::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );
}

void C_NihiPortalsBase::Spawn( void )
{
	BaseClass::Spawn();
}

int C_NihiPortalsBase::DrawModel( int flags )
{
	return 0;
}

int C_NihiPortalsBase::DrawPortal( int flags )
{
	return BaseClass::DrawModel( flags );
}

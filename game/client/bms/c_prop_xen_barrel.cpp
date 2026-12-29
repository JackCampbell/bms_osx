//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Xen explosive barrel.
//
//=============================================================================//

#include "cbase.h"
#include "c_props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_XenBarrel : public C_DynamicProp
{
public:
	DECLARE_CLASS( C_XenBarrel, C_DynamicProp );
	DECLARE_CLIENTCLASS();

	C_XenBarrel();
	virtual ~C_XenBarrel() {}

	virtual void	Spawn( void );

private:
	int				m_tMyState;
};

IMPLEMENT_CLIENTCLASS_DT( C_XenBarrel, DT_XenBarrel, CXenBarrel )
	RecvPropInt( RECVINFO( m_tMyState ) ),
END_RECV_TABLE()

C_XenBarrel::C_XenBarrel()
{
}

void C_XenBarrel::Spawn( void )
{
	BaseClass::Spawn();
}

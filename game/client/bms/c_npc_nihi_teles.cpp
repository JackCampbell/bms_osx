//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Nihilanth's teleport portals and the props
//			they swallow (drawn through the portal with the stencil buffer).
//
//=============================================================================//

#include "cbase.h"
#include "c_npc_nihi_portals.h"
#include "c_breakableprop.h"
#include "materialsystem/imaterialsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_NihiPortalsTeleProp : public C_NihiPortalsBase
{
public:
	DECLARE_CLASS( C_NihiPortalsTeleProp, C_NihiPortalsBase );
	DECLARE_CLIENTCLASS();

	C_NihiPortalsTeleProp();
	virtual ~C_NihiPortalsTeleProp() {}

	virtual void	Spawn( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual int		DrawModel( int flags );
	virtual int		DrawPortal( int flags );

private:
	bool			m_bHoldingTeleprop;
};

IMPLEMENT_CLIENTCLASS_DT( C_NihiPortalsTeleProp, DT_NihiPortalsTeleProp, CNihiPortalsTeleProp )
	RecvPropBool( RECVINFO( m_bHoldingTeleprop ) ),
END_RECV_TABLE()

class C_PhysicsProp_Teleprop : public C_BreakableProp
{
public:
	DECLARE_CLASS( C_PhysicsProp_Teleprop, C_BreakableProp );
	DECLARE_CLIENTCLASS();

	C_PhysicsProp_Teleprop();
	virtual ~C_PhysicsProp_Teleprop() {}

	virtual void	Precache( void );
	virtual void	Spawn( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual int		DrawModel( int flags );

private:
	bool			m_bLightNeeded;
	int				m_nTeleState;
	CHandle<C_NihiPortalsBase> m_hMyPortalHandle;
};

IMPLEMENT_CLIENTCLASS_DT( C_PhysicsProp_Teleprop, DT_PhysicsProp_Teleprop, CPhysicsProp_Teleprop )
	RecvPropBool( RECVINFO( m_bLightNeeded ) ),
	RecvPropInt( RECVINFO( m_nTeleState ) ),
	RecvPropEHandle( RECVINFO( m_hMyPortalHandle ) ),
END_RECV_TABLE()

C_NihiPortalsTeleProp::C_NihiPortalsTeleProp()
{
	m_bHoldingTeleprop = false;
}

C_PhysicsProp_Teleprop::C_PhysicsProp_Teleprop()
{
	m_bLightNeeded = false;
	m_nTeleState = 0;
}

void C_NihiPortalsTeleProp::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );
}

void C_NihiPortalsTeleProp::Spawn( void )
{
	BaseClass::Spawn();
}

int C_NihiPortalsTeleProp::DrawModel( int flags )
{
#ifdef _MSC_VER
	if ( m_bHoldingTeleprop )
		return BaseClass::DrawModel( flags );

	CMatRenderContextPtr pRenderContext( materials );
	pRenderContext->OverrideDepthEnable( true, true );
	int nResult = DrawPortal( flags );
	pRenderContext->OverrideDepthEnable( false, true );
	return nResult;
#else
	if ( !m_bHoldingTeleprop )
	{
		CMatRenderContextPtr pRenderContext( materials );
		pRenderContext->OverrideDepthEnable( true, true );
		int nResult = DrawPortal( flags );
		pRenderContext->OverrideDepthEnable( false, true );
		return nResult;
	}

	return BaseClass::DrawModel( flags );
#endif
}

int C_NihiPortalsTeleProp::DrawPortal( int flags )
{
	return BaseClass::DrawPortal( flags );
}

void C_PhysicsProp_Teleprop::Precache( void )
{
	BaseClass::Precache();
}

void C_PhysicsProp_Teleprop::Spawn( void )
{
	BaseClass::Spawn();
}

void C_PhysicsProp_Teleprop::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );
}

int C_PhysicsProp_Teleprop::DrawModel( int flags )
{
	int nResult = 0;
	if ( m_nTeleState == 0 )
	{
		Warning( "PhysicsProp_Teleprop: State 0 ?? This should not happen. Undefined Behaviour. \n" );
		return -1;
	}
	else if ( m_nTeleState == 1 )
	{
		CMatRenderContextPtr pRenderContext( materials );

		// Mark the portal's surface in the stencil buffer
		pRenderContext->ClearBuffers( false, false, true );
		m_hMyPortalHandle->DrawPortal( flags );

		// Draw the prop only where the portal is
		pRenderContext->SetStencilEnable( true );
		pRenderContext->SetStencilReferenceValue( 0 );
		pRenderContext->SetStencilCompareFunction( STENCILCOMPARISONFUNCTION_EQUAL );
		pRenderContext->SetStencilPassOperation( STENCILOPERATION_KEEP );
		pRenderContext->SetStencilZFailOperation( STENCILOPERATION_KEEP );
		pRenderContext->SetStencilFailOperation( STENCILOPERATION_KEEP );
		pRenderContext->SetStencilTestMask( 0xFFFFFFFF );
		pRenderContext->SetStencilWriteMask( 0 );

		nResult = BaseClass::DrawModel( flags );

		pRenderContext->SetStencilEnable( false );
		pRenderContext->ClearBuffers( false, false, true );

		// Draw the portal again over the prop
		pRenderContext->OverrideColorWriteEnable( true, false );
		pRenderContext->OverrideDepthEnable( true, true );
		m_hMyPortalHandle->DrawPortal( flags );
		pRenderContext->OverrideColorWriteEnable( false, true );
		pRenderContext->OverrideDepthEnable( false, true );
	}
	else
	{
		nResult = BaseClass::DrawModel( flags );
	}

	return nResult;
}

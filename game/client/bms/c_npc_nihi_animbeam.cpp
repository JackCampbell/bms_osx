//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Nihilanth's animated beam model (scaled per axis).
//
//=============================================================================//

#include "cbase.h"
#include "c_baseanimating.h"
#include "mathlib/vmatrix.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_NihiAnimeBeam : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_NihiAnimeBeam, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

	C_NihiAnimeBeam();
	virtual ~C_NihiAnimeBeam() {}

	virtual void	Spawn( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual bool	ShouldDraw( void );
	virtual int		DrawModel( int flags );
	virtual void	GetRenderBounds( Vector& theMins, Vector& theMaxs );
	virtual void	ApplyBoneMatrixTransform( matrix3x4_t& transform );

private:
	int				m_nState;
	float			m_fChargeUpFactor;
	float			m_fDamageLength;
	float			m_fRadiusMdlX;
	float			m_fRadiusMdlY;
	float			m_fRadiusMdlZ;
};

IMPLEMENT_CLIENTCLASS_DT( C_NihiAnimeBeam, DT_NihiAnimeBeam, CNihiAnimeBeam )
	RecvPropInt( RECVINFO( m_nState ) ),
	RecvPropFloat( RECVINFO( m_fChargeUpFactor ) ),
	RecvPropFloat( RECVINFO( m_fDamageLength ) ),
	RecvPropFloat( RECVINFO( m_fRadiusMdlX ) ),
	RecvPropFloat( RECVINFO( m_fRadiusMdlY ) ),
	RecvPropFloat( RECVINFO( m_fRadiusMdlZ ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( nihianimbeam, C_NihiAnimeBeam );

C_NihiAnimeBeam::C_NihiAnimeBeam()
{
	m_nState = 0;
	m_fDamageLength = 0.0f;
	m_fChargeUpFactor = 0.0f;
	m_fRadiusMdlX = 1.0f;
	m_fRadiusMdlY = 1.0f;
	m_fRadiusMdlZ = 1.0f;
}

void C_NihiAnimeBeam::ApplyBoneMatrixTransform( matrix3x4_t& transform )
{
	BaseClass::ApplyBoneMatrixTransform( transform );

	VMatrix matScale = SetupMatrixScale( Vector( m_fRadiusMdlX, m_fRadiusMdlY, m_fRadiusMdlZ ) );
	transform = ( VMatrix( transform ) * matScale ).As3x4();

	UpdateVisibility();
}

void C_NihiAnimeBeam::GetRenderBounds( Vector& theMins, Vector& theMaxs )
{
	BaseClass::GetRenderBounds( theMins, theMaxs );

	theMins.x *= m_fRadiusMdlX;
	theMins.y *= m_fRadiusMdlY;
	theMins.z *= m_fRadiusMdlZ;
	theMaxs.x *= m_fRadiusMdlX;
	theMaxs.y *= m_fRadiusMdlY;
	theMaxs.z *= m_fRadiusMdlZ;
}

void C_NihiAnimeBeam::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );
}

bool C_NihiAnimeBeam::ShouldDraw( void )
{
	if ( m_nState == 2 )
		return BaseClass::ShouldDraw();

	return false;
}

void C_NihiAnimeBeam::Spawn( void )
{
	BaseClass::Spawn();
}

int C_NihiAnimeBeam::DrawModel( int flags )
{
	if ( m_nState == 2 )
		return BaseClass::DrawModel( flags );

	return 0;
}

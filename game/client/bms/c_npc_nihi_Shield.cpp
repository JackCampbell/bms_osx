//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Nihilanth's shields and energy balls.
//
//=============================================================================//

#include "cbase.h"
#include "recvproxy_color.h"
#include "c_baseanimating.h"
#include "c_props.h"
#include "c_prop_xen_web_burning.h"
#include "particle_property.h"
#include "particles_new.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define NIHI_SHIELD_MAX_IMPACTS		32

//-----------------------------------------------------------------------------
// Purpose: The Nihilanth's crystal-powered shield
//-----------------------------------------------------------------------------
class C_PropNihilanthShield : public C_DynamicProp
{
public:
	DECLARE_CLASS( C_PropNihilanthShield, C_DynamicProp );
	DECLARE_CLIENTCLASS();

	C_PropNihilanthShield();
	virtual ~C_PropNihilanthShield() {}

	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual int		DrawModel( int flags );

private:
	Vector			m_arrImpactPoints[NIHI_SHIELD_MAX_IMPACTS];
	float			m_arrImpactFactor[NIHI_SHIELD_MAX_IMPACTS];
	int				m_nImpactCount;
	float			m_fHPFactorShield;
};

IMPLEMENT_CLIENTCLASS_DT( C_PropNihilanthShield, DT_PropNihilanthShield, CPropNihilanthShield )
	RecvPropInt( RECVINFO( m_nImpactCount ) ),
	RecvPropFloat( RECVINFO( m_fHPFactorShield ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_arrImpactPoints ), RecvPropVector( RECVINFO( m_arrImpactPoints[ 0 ] ) ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_arrImpactFactor ), RecvPropFloat( RECVINFO( m_arrImpactFactor[ 0 ] ) ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( prop_nihi_shield, C_PropNihilanthShield );

EXPOSE_INTERFACE( CMaterialProxyWebBurnFactor, IMaterialProxy, "ShieldBurnFactorProxy" IMATERIAL_PROXY_INTERFACE_VERSION );

//-----------------------------------------------------------------------------
// Purpose: The shield in front of the Nihilanth's mouth
//-----------------------------------------------------------------------------
class C_Nihilanth_Shield_Front : public C_DynamicProp
{
public:
	DECLARE_CLASS( C_Nihilanth_Shield_Front, C_DynamicProp );
	DECLARE_CLIENTCLASS();

	C_Nihilanth_Shield_Front();
	virtual ~C_Nihilanth_Shield_Front() {}

	virtual void	Spawn( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual int		DrawModel( int flags );

private:
	color32			m_tShieldColor;
	color32			m_tShieldColorFire;
	bool			m_bPrepToFire;
	float			m_fPrepToFireRadius;
	Vector			m_arrImpactPoints[NIHI_SHIELD_MAX_IMPACTS];
	float			m_arrImpactFactor[NIHI_SHIELD_MAX_IMPACTS];
	int				m_arrImpactDmgType[NIHI_SHIELD_MAX_IMPACTS];
	int				m_nImpactCount;
};

IMPLEMENT_CLIENTCLASS_DT( C_Nihilanth_Shield_Front, DT_PropNihilanthShield_Front, CNihilanth_Shield_Front )
	RecvPropInt( RECVINFO( m_tShieldColor ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_tShieldColorFire ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropBool( RECVINFO( m_bPrepToFire ) ),
	RecvPropFloat( RECVINFO( m_fPrepToFireRadius ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_arrImpactPoints ), RecvPropVector( RECVINFO( m_arrImpactPoints[ 0 ] ) ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_arrImpactFactor ), RecvPropFloat( RECVINFO( m_arrImpactFactor[ 0 ] ) ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_arrImpactDmgType ), RecvPropInt( RECVINFO( m_arrImpactFactor[ 0 ] ) ) ),
	RecvPropInt( RECVINFO( m_nImpactCount ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( prop_nihi_shield_front, C_Nihilanth_Shield_Front );

ConVar sk_nihi_vs_col_shock( "sk_nihi_vs_col_shock", "107 184 255 255", 0 );
ConVar sk_nihi_vs_col_fire( "sk_nihi_vs_col_fire", "255 64 10 255", 0 );

//-----------------------------------------------------------------------------
// Purpose: The Nihilanth's energy balls
//-----------------------------------------------------------------------------
class C_NihiBallz : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_NihiBallz, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

	C_NihiBallz();
	virtual ~C_NihiBallz() {}

	virtual void	Spawn( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual void	ReceiveMessage( int classID, bf_read &msg );
	virtual void	GetRenderBounds( Vector& theMins, Vector& theMaxs );
	virtual void	ApplyBoneMatrixTransform( matrix3x4_t& transform );

private:
	float			m_fMyRadius;
	int				m_nNumShockwaves;
	int				m_iShockwavesIndex;
	int				m_nBallTypeNum;
	int				m_iLeftHandAttachment;
	int				m_iRightHandAttachment;
	int				m_iBrainAttachment;
	int				m_iBrainAttachment2;
};

IMPLEMENT_CLIENTCLASS_DT( C_NihiBallz, DT_NihiBallz, CNihiBallz )
	RecvPropFloat( RECVINFO( m_fMyRadius ) ),
	RecvPropInt( RECVINFO( m_nNumShockwaves ) ),
	RecvPropInt( RECVINFO( m_iShockwavesIndex ) ),
	RecvPropInt( RECVINFO( m_nBallTypeNum ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( nihi_ballz, C_NihiBallz );

#define NIHIBALL_TYPE_SCALED_FIRST	9
#define NIHIBALL_TYPE_SCALED_LAST	10

void C_Nihilanth_Shield_Front::Spawn( void )
{
	BaseClass::Spawn();
}

void C_NihiBallz::Spawn( void )
{
	BaseClass::Spawn();

	m_iLeftHandAttachment = LookupAttachment( "Hand_L" );
	m_iRightHandAttachment = LookupAttachment( "Hand_R" );
	m_iBrainAttachment = LookupAttachment( "brain" );
	m_iBrainAttachment2 = LookupAttachment( "brain" );
}

void C_NihiBallz::ApplyBoneMatrixTransform( matrix3x4_t& transform )
{
	BaseClass::ApplyBoneMatrixTransform( transform );

	if ( m_nBallTypeNum != NIHIBALL_TYPE_SCALED_FIRST && m_nBallTypeNum != NIHIBALL_TYPE_SCALED_LAST )
		return;

	VectorScale( transform[0], m_fMyRadius, transform[0] );
	VectorScale( transform[1], m_fMyRadius, transform[1] );
	VectorScale( transform[2], m_fMyRadius, transform[2] );
	UpdateVisibility();
}

C_NihiBallz::C_NihiBallz()
{
	m_fMyRadius = 0.0f;
	m_nNumShockwaves = 0;
	m_iShockwavesIndex = 0;
}

void C_NihiBallz::ReceiveMessage( int classID, bf_read &msg )
{
	// Is the message for a sub-class?
	if ( classID != GetClientClass()->m_ClassID )
	{
		BaseClass::ReceiveMessage( classID, msg );
		return;
	}

	int messageType = msg.ReadByte();
	switch ( messageType )
	{
	case 0:
		{
			int nIndex = msg.ReadLong();
			C_BaseEntity *pEnt = ClientEntityList().GetBaseEntityFromHandle( ClientEntityList().EntIndexToHandle( nIndex ) );
			if ( !pEnt )
				break;

			Vector vecEndPos;
			msg.ReadBitVec3Coord( vecEndPos );

			for ( int i = 0; i < 2; i++ )
			{
				int nAttachment = ( i ) ? m_iLeftHandAttachment : m_iRightHandAttachment;

				Vector vecStart;
				QAngle vecAngles;
				GetAttachment( nAttachment, vecStart, vecAngles );

				Vector vecForward;
				vecForward = vecEndPos - vecStart;
				vecForward.NormalizeInPlace();

				Vector vecRight, vecUp;
				VectorVectors( vecForward, vecRight, vecUp );

				CNewParticleEffect *pEffect = ParticleProp()->Create( "nihilanth_beamswipe", PATTACH_POINT_FOLLOW, nAttachment );
				if ( pEffect )
				{
					pEffect->SetControlPoint( 0, vecStart );
					pEffect->SetControlPoint( 1, vecEndPos );
					pEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
					pEffect->SetControlPointOrientation( 1, -vecForward, -vecRight, -vecUp );
				}
				else
				{
					DevMsg( "NIHI BeamSWIPE Beams Effect creation failure!\n" );
				}
			}
		}
		break;
	}
}

int C_PropNihilanthShield::DrawModel( int flags )
{
	static ConVarRef sk_nihi_shield_impact_solid_angle_threshold( "sk_nihi_shield_impact_solid_angle_threshold" );
	float flCosThreshold = cosf( DEG2RAD( sk_nihi_shield_impact_solid_angle_threshold.GetFloat() ) );

	CMatRenderContextPtr pRenderContext( materials );

	GPU_NIHI_SHIELD_DATA_t state;
	memset( &state, 0, sizeof( state ) );

	float flHP = m_fHPFactorShield;
	Vector4D vecRed( 1.0f, 0.0f, 0.0f, 1.0f );
	Vector4D vecYellow( 1.0f, 1.0f, 0.0f, 1.0f );
	Vector4D vecBlue( 0.0f, 0.0f, 1.0f, 1.0f );
	Vector4D vecColor = Lerp( clamp( ( flHP - 0.5f ) * 2.0f, 0.0f, 1.0f ), vecYellow, vecBlue );
	if ( flHP < 0.5f )
		vecColor = Lerp( clamp( flHP * 2.0f, 0.0f, 1.0f ), vecRed, vecYellow );
	state.m_vecData0 = vecColor;

	Vector &vecOrigin = state.m_vecParams;
	vecOrigin = GetAbsOrigin();

	state.m_vecData1.x = flCosThreshold;
	int nCount = m_nImpactCount;
	for ( int i = 0; i < nCount; i++ )
	{
		Vector vecPoint = m_arrImpactPoints[i];
		Vector vecDir = m_arrImpactPoints[i];
		VectorNormalize( vecDir );
		state.m_vecData2[i] = Vector4D( vecPoint.y, -vecPoint.x, vecPoint.z, m_arrImpactFactor[i] );
	}
	state.m_vecData1.w = nCount;

	pRenderContext->SetNihiShieldState( state );
	return BaseClass::DrawModel( flags );
}

int C_Nihilanth_Shield_Front::DrawModel( int flags )
{
	static ConVarRef sk_nihi_vs_impact_max_rad( "sk_nihi_vs_impact_max_rad" );

	CMatRenderContextPtr pRenderContext( materials );

	GPU_NIHI_SHIELD_DATA_t state;
	memset( &state, 0, sizeof( state ) );

	state.bSkipImpactPoints = m_bPrepToFire;
	state.m_vecData0 = Vector4D( m_tShieldColor.r / 255.0f, m_tShieldColor.g / 255.0f, m_tShieldColor.b / 255.0f, m_tShieldColor.a / 255.0f );
	state.m_vecData1.z = sk_nihi_vs_impact_max_rad.GetFloat();
	state.m_vecData1.w = m_fPrepToFireRadius;

	state.m_vecParams = Vector( m_tShieldColorFire.r / 255.0f, m_tShieldColorFire.g / 255.0f, m_tShieldColorFire.b / 255.0f ) * 2.0f;
	state.m_flParamsW = m_tShieldColorFire.a / 255.0f;
	int nCount = m_nImpactCount > 20 ? 20 : m_nImpactCount;

	color32 colFire;
	UTIL_StringToColor32( &colFire, sk_nihi_vs_col_fire.GetString() );
	Vector4D vecFire( colFire.r / 255.0f, colFire.g / 255.0f, colFire.b / 255.0f, 1.0f );

	color32 colShock;
	UTIL_StringToColor32( &colShock, sk_nihi_vs_col_shock.GetString() );
	Vector4D vecShock( colShock.r / 255.0f, colShock.g / 255.0f, colShock.b / 255.0f, 1.0f );

	for ( int i = 0; i < nCount; i++ )
	{
		Vector vecPoint = m_arrImpactPoints[i];
		Vector vecDir = m_arrImpactPoints[i];
		VectorNormalize( vecDir );
#ifdef _MSC_VER
		state.m_vecData2[i] = Vector4D( vecPoint.y, -vecPoint.x, vecPoint.z, m_arrImpactFactor[i] * sk_nihi_vs_impact_max_rad.GetFloat() );
#else
		state.m_vecData2[i].Init( vecPoint.y, -vecPoint.x, vecPoint.z, m_arrImpactFactor[i] * sk_nihi_vs_impact_max_rad.GetFloat() );
#endif
		state.m_vecData3[i] = ( m_arrImpactDmgType[i] == 0 ) ? vecFire : vecShock;
	}

	pRenderContext->SetNihiShieldState( state );
	return BaseClass::DrawModel( flags );
}

C_PropNihilanthShield::C_PropNihilanthShield()
{
	V_memset( m_arrImpactPoints, 0, sizeof( m_arrImpactPoints ) );
	V_memset( m_arrImpactFactor, 0, sizeof( m_arrImpactFactor ) );
	m_nImpactCount = 0;
	m_fHPFactorShield = 1.0f;
}

C_Nihilanth_Shield_Front::C_Nihilanth_Shield_Front()
{
	m_tShieldColor.r = 255;
	m_tShieldColor.g = 255;
	m_tShieldColor.b = 255;
	m_tShieldColor.a = 255;
	m_tShieldColorFire.r = 255;
	m_tShieldColorFire.g = 255;
	m_tShieldColorFire.b = 255;
	m_tShieldColorFire.a = 255;
	m_bPrepToFire = false;
	m_fPrepToFireRadius = 0.0f;
	V_memset( m_arrImpactPoints, 0, sizeof( m_arrImpactPoints ) );
	V_memset( m_arrImpactFactor, 0, sizeof( m_arrImpactFactor ) );
	V_memset( m_arrImpactDmgType, 0, sizeof( m_arrImpactDmgType ) );
	m_nImpactCount = 0;
}

void C_PropNihilanthShield::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );
}

void C_Nihilanth_Shield_Front::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );
}

void C_NihiBallz::GetRenderBounds( Vector& theMins, Vector& theMaxs )
{
	BaseClass::GetRenderBounds( theMins, theMaxs );

	if ( m_nBallTypeNum != NIHIBALL_TYPE_SCALED_FIRST && m_nBallTypeNum != NIHIBALL_TYPE_SCALED_LAST )
		return;

	theMins.x *= m_fMyRadius;
	theMins.y *= m_fMyRadius;
	theMins.z *= m_fMyRadius;
	theMaxs.x *= m_fMyRadius;
	theMaxs.y *= m_fMyRadius;
	theMaxs.z *= m_fMyRadius;
}

void C_NihiBallz::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xog (Xen fog) entities: the map-wide fog and its volumes. This only collects the settings;
//			newpostprocess.cpp draws the fog and allows at most 32 volumes, the 33rd is a fatal error.
//
//=============================================================================//

#include "cbase.h"
#include "recvproxy_color.h"
#include "c_newxog.h"
#include "newpostprocess.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_NewXogGlobal, DT_NewXogGlobal, CNewXogGlobal )
	RecvPropBool( RECVINFO( m_bLEditorSelected ) ),
	RecvPropBool( RECVINFO( m_bEnabled ) ),
	RecvPropInt( RECVINFO( m_iXogType ) ),
	RecvPropInt( RECVINFO( m_skyColorTop ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropFloat( RECVINFO( m_skyBlendFactor ) ),
	RecvPropInt( RECVINFO( m_iColorMode ) ),
	RecvPropInt( RECVINFO( m_colorTop ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_colorBottom ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropString( RECVINFO( texName ) ),
	RecvPropFloat( RECVINFO( m_distStart ) ),
	RecvPropFloat( RECVINFO( m_distEnd ) ),
	RecvPropFloat( RECVINFO( m_distDensity ) ),
	RecvPropFloat( RECVINFO( m_opacityOffsetTop ) ),
	RecvPropFloat( RECVINFO( m_opacityOffsetBottom ) ),
	RecvPropFloat( RECVINFO( m_htZStart ) ),
	RecvPropFloat( RECVINFO( m_htZEnd ) ),
	RecvPropFloat( RECVINFO( m_htZColStart ) ),
	RecvPropFloat( RECVINFO( m_htZColEnd ) ),
	RecvPropVector( RECVINFO( m_noise1ScrollSpeed ) ),
	RecvPropVector( RECVINFO( m_noise1Tiling ) ),
	RecvPropVector( RECVINFO( m_noise2ScrollSpeed ) ),
	RecvPropVector( RECVINFO( m_noise2Tiling ) ),
	RecvPropFloat( RECVINFO( m_noiseContrast ) ),
	RecvPropFloat( RECVINFO( m_noiseMultiplier ) ),
	RecvPropBool( RECVINFO( m_bSceneBoundsReady ) ),
	RecvPropVector( RECVINFO( m_vecSceneBounds_Min ) ),
	RecvPropVector( RECVINFO( m_vecSceneBounds_Max ) ),
	RecvPropString( RECVINFO( xogName ) ),
END_RECV_TABLE()

C_NewXogGlobal::C_NewXogGlobal() : m_bEnabled( true ), m_iXogType( XOG_TYPE_GLOBAL )
{
	{ color32 c = { 255, 255, 255, 1 }; m_skyColorTop = c; }
	m_skyBlendFactor = 0.0f;
	m_iColorMode = XOG_COLOR_TOP_BOTTOM;
	{ color32 c = { 255, 255, 255, 1 }; m_colorTop = c; }
	{ color32 c = { 255, 255, 255, 1 }; m_colorBottom = c; }
	m_distStart = 10.0f;
	m_distEnd = 0.0002f;
	m_distDensity = 2.0f;
	m_opacityOffsetTop = 0.0f;
	m_opacityOffsetBottom = 0.0f;
	m_htZStart = 10.0f;
	m_htZEnd = 0.0002f;
	m_htZColStart = 2.0f;
	m_htZColEnd = 2.0f;
	m_noise1ScrollSpeed = vec3_origin;
	m_noise1Tiling = vec3_origin;
	m_noise2ScrollSpeed = vec3_origin;
	m_noise2Tiling = vec3_origin;
	m_noiseContrast = 2.0f;
	m_noiseMultiplier = 2.0f;
	m_bSceneBoundsReady = false;
	m_vecSceneBounds_Min = vec3_origin;
	m_vecSceneBounds_Max = vec3_origin;
}

void C_NewXogGlobal::Spawn( void )
{
	BaseClass::Spawn();
	SetSolid( SOLID_NONE );
	SetRenderMode( kRenderNone );
}

void C_NewXogGlobal::Activate( void )
{
	BaseClass::Activate();
}

void C_NewXogGlobal::Release( void )
{
	if ( m_iXogType == XOG_TYPE_GLOBAL || m_iXogType == XOG_TYPE_GLOBAL_HEIGHT )
		g_NewPostProcess.RemoveXogGlobal( this );
	else
		g_NewPostProcess.RemoveXogSkyOnly( this );

	BaseClass::Release();
}

void C_NewXogGlobal::ClientThink( void )
{
	BaseClass::ClientThink();
}

void C_NewXogGlobal::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );

	if ( type == DATA_UPDATE_CREATED )
	{
		// The gradient texture is only loaded here, so a map can't swap it later.
		switch ( m_iColorMode )
		{
		case XOG_COLOR_GRADIENT_TEXTURE:
		case XOG_COLOR_GRADIENT_CUBEMAP:
			if ( !m_GradTexture.IsValid() )
			{
				m_GradTexture.Init( materials->FindTexture( texName, TEXTURE_GROUP_CLIENT_EFFECTS ) );
			}
			break;
		}

		if ( m_iXogType == XOG_TYPE_GLOBAL || m_iXogType == XOG_TYPE_GLOBAL_HEIGHT )
			g_NewPostProcess.SetXogGlobal( this );
		else
			g_NewPostProcess.SetXogSkyOnly( this );
	}
}

int C_NewXogGlobal::GetXogParams( NewXogParams_t *pParams )
{
	if ( !m_bEnabled )
		return -1;

	pParams->m_nType = ( m_iXogType > XOG_TYPE_GLOBAL_HEIGHT ) ? XOG_TYPE_SKYONLY : m_iXogType;

	if ( m_bSceneBoundsReady )
	{
		pParams->m_vecCenter = ( m_vecSceneBounds_Max + m_vecSceneBounds_Min ) * 0.5f;
		// 20 percent bigger than the scene
		pParams->m_vecExtents = ( m_vecSceneBounds_Max - m_vecSceneBounds_Min ) * 0.6f;
	}
	else
	{
		pParams->m_vecCenter = vec3_origin;
		pParams->m_vecExtents = vec3_origin;
	}

	pParams->m_nColorMode = m_iColorMode;
	switch ( m_iColorMode )
	{
	case XOG_COLOR_GRADIENT_TEXTURE:
	case XOG_COLOR_GRADIENT_CUBEMAP:
		if ( !m_GradTexture.IsValid() )
		{
			DevMsg( "Fog grad Texture Invalid \n" );
			pParams->m_nColorMode = XOG_COLOR_TOP_BOTTOM;
		}
		break;
	default:
		pParams->m_nColorMode = XOG_COLOR_TOP_BOTTOM;
		break;
	}

	pParams->m_vColorTop.x = GammaToLinearFullRange( m_colorTop.r * ( 1.0f / 255.0f ) );
	pParams->m_vColorTop.y = GammaToLinearFullRange( m_colorTop.g * ( 1.0f / 255.0f ) );
	pParams->m_vColorTop.z = GammaToLinearFullRange( m_colorTop.b * ( 1.0f / 255.0f ) );
	pParams->m_vColorBottom.x = GammaToLinearFullRange( m_colorBottom.r * ( 1.0f / 255.0f ) );
	pParams->m_vColorBottom.y = GammaToLinearFullRange( m_colorBottom.g * ( 1.0f / 255.0f ) );
	pParams->m_vColorBottom.z = GammaToLinearFullRange( m_colorBottom.b * ( 1.0f / 255.0f ) );
	pParams->m_vSkyColor.x = GammaToLinearFullRange( m_skyColorTop.r * ( 1.0f / 255.0f ) );
	pParams->m_vSkyColor.y = GammaToLinearFullRange( m_skyColorTop.g * ( 1.0f / 255.0f ) );
	pParams->m_vSkyColor.z = GammaToLinearFullRange( m_skyColorTop.b * ( 1.0f / 255.0f ) );

	pParams->m_vSkyParams.w = m_skyBlendFactor;
	pParams->m_nReserved = 0;
	pParams->m_vDistParams.x = m_distStart;
	pParams->m_vDistParams.y = m_distEnd;
	pParams->m_vDistParams.z = m_distDensity;
	pParams->m_vColorBottom.w = m_opacityOffsetTop;
	pParams->m_vDistParams.w = m_opacityOffsetBottom;
	pParams->m_vHeightParams.x = m_htZStart;
	pParams->m_vHeightParams.y = m_htZEnd;
	pParams->m_vHeightParams.z = m_htZColStart;
	pParams->m_vHeightParams.w = m_htZColEnd;
	pParams->m_vNoise1Speed.x = m_noise1ScrollSpeed.x;
	pParams->m_vNoise1Speed.y = m_noise1ScrollSpeed.y;
	pParams->m_vNoise1Speed.z = m_noise1ScrollSpeed.z;
	pParams->m_vNoise1Tiling.x = m_noise1Tiling.x;
	pParams->m_vNoise1Tiling.y = m_noise1Tiling.y;
	pParams->m_vNoise1Tiling.z = m_noise1Tiling.z;
	pParams->m_vNoise2Speed.x = m_noise2ScrollSpeed.x;
	pParams->m_vNoise2Speed.y = m_noise2ScrollSpeed.y;
	pParams->m_vNoise2Speed.z = m_noise2ScrollSpeed.z;
	pParams->m_vNoise2Tiling.x = m_noise2Tiling.x;
	pParams->m_vNoise2Tiling.y = m_noise2Tiling.y;
	pParams->m_vNoise2Tiling.z = m_noise2Tiling.z;
	pParams->m_vNoise1Speed.w = fabs( m_noiseContrast );
	pParams->m_vNoise1Tiling.w = m_noiseMultiplier;

	return 1;
}

CTextureReference C_NewXogGlobal::GetGradTexture()
{
	return m_GradTexture;
}


IMPLEMENT_CLIENTCLASS_DT_NOBASE( C_NewXogVolume, DT_NewXogVolume, CNewXogVolume )
	RecvPropDataTable( "baseclass", 0, 0, C_BaseEntity::m_pClassRecvTable, DataTableRecvProxy_StaticDataTable ),
	RecvPropBool( RECVINFO( m_bLEditorSelected ) ),
	RecvPropBool( RECVINFO( m_bEnabled ) ),
	RecvPropInt( RECVINFO( m_iXogType ) ),
	RecvPropInt( RECVINFO( m_iColorMode ) ),
	RecvPropInt( RECVINFO( m_colorTop ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_colorBottom ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropString( RECVINFO( texName ) ),
	RecvPropFloat( RECVINFO( m_distStart ) ),
	RecvPropFloat( RECVINFO( m_distEnd ) ),
	RecvPropFloat( RECVINFO( m_distDensity ) ),
	RecvPropFloat( RECVINFO( m_opacityOffsetTop ) ),
	RecvPropFloat( RECVINFO( m_opacityOffsetBottom ) ),
	RecvPropFloat( RECVINFO( m_htZStart ) ),
	RecvPropFloat( RECVINFO( m_htZEnd ) ),
	RecvPropFloat( RECVINFO( m_htZColStart ) ),
	RecvPropFloat( RECVINFO( m_htZColEnd ) ),
	RecvPropVector( RECVINFO( m_noise1ScrollSpeed ) ),
	RecvPropVector( RECVINFO( m_noise1Tiling ) ),
	RecvPropVector( RECVINFO( m_noise2ScrollSpeed ) ),
	RecvPropVector( RECVINFO( m_noise2Tiling ) ),
	RecvPropFloat( RECVINFO( m_noiseContrast ) ),
	RecvPropFloat( RECVINFO( m_noiseMultiplier ) ),
	RecvPropBool( RECVINFO( m_bSceneBoundsReady ) ),
	RecvPropVector( RECVINFO( m_vecSceneBounds_Min ) ),
	RecvPropVector( RECVINFO( m_vecSceneBounds_Max ) ),
	RecvPropString( RECVINFO( xogName ) ),
	RecvPropBool( RECVINFO( m_bEnableVol_Height ) ),
END_RECV_TABLE()

C_NewXogVolume::C_NewXogVolume() : m_bEnabled( true ), m_iXogType( 0 )
{
	m_iColorMode = XOG_COLOR_TOP_BOTTOM;
	{ color32 c = { 255, 255, 255, 1 }; m_colorTop = c; }
	{ color32 c = { 255, 255, 255, 1 }; m_colorBottom = c; }
	m_distStart = 10.0f;
	m_distEnd = 0.0002f;
	m_distDensity = 2.0f;
	m_opacityOffsetTop = 0.0f;
	m_opacityOffsetBottom = 0.0f;
	m_htZStart = 10.0f;
	m_htZEnd = 0.0002f;
	m_htZColStart = 2.0f;
	m_htZColEnd = 2.0f;
	m_noise1ScrollSpeed = vec3_origin;
	m_noise1Tiling = vec3_origin;
	m_noise2ScrollSpeed = vec3_origin;
	m_noise2Tiling = vec3_origin;
	m_noiseContrast = 2.0f;
	m_noiseMultiplier = 2.0f;
	m_bSceneBoundsReady = false;
	m_vecSceneBounds_Min = vec3_origin;
	m_vecSceneBounds_Max = vec3_origin;
	m_bDrawnThisFrame = false;
	m_bEnableVol_Height = false;
}

void C_NewXogVolume::Spawn( void )
{
	BaseClass::Spawn();
	SetSolid( SOLID_NONE );
	SetRenderMode( kRenderNone );
}

void C_NewXogVolume::Activate( void )
{
	BaseClass::Activate();
}

void C_NewXogVolume::Release( void )
{
	g_NewPostProcess.RemoveXogVolume( this );
	BaseClass::Release();
}

void C_NewXogVolume::ClientThink( void )
{
	BaseClass::ClientThink();
}

void C_NewXogVolume::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );

	if ( type == DATA_UPDATE_CREATED )
	{
		switch ( m_iColorMode )
		{
		case XOG_COLOR_GRADIENT_TEXTURE:
		case XOG_COLOR_GRADIENT_CUBEMAP:
			if ( !m_GradTexture.IsValid() )
			{
				m_GradTexture.Init( materials->FindTexture( texName, TEXTURE_GROUP_CLIENT_EFFECTS ) );
			}
			break;
		}

		g_NewPostProcess.AddXogVolume( this );
	}
}

int C_NewXogVolume::GetXogParams( NewXogParams_t *pParams )
{
	if ( !m_bEnabled || !m_bDrawnThisFrame )
		return -1;

	pParams->m_nType = ( m_iXogType > 0 ) ? XOG_TYPE_VOLUME_HEIGHT : XOG_TYPE_VOLUME;
	pParams->m_bEnableVolHeight = m_bEnableVol_Height;
	pParams->m_vecCenter = GetAbsOrigin();

	Vector vecExtents = CollisionProp()->OBBSize() * 0.5f;
	pParams->m_vecExtents = vecExtents;
	pParams->m_vVolumeCenter.AsVector3D() = pParams->m_vecCenter;
	pParams->m_vVolumeExtents.AsVector3D() = pParams->m_vecExtents;

	QAngle angles = GetAbsAngles();

	MatrixSetIdentity( pParams->m_matVolume );
	MatrixSetIdentity( pParams->m_matView );
	MatrixSetIdentity( pParams->m_matProj );

	VMatrix matVolume;
	MatrixSetIdentity( matVolume );
	// The entity's angles are ignored: a fog volume is always lined up with the world axes.
	matVolume = matVolume.Scale( pParams->m_vecExtents * 2.0f );
	matVolume.SetTranslation( pParams->m_vecCenter );
	pParams->m_matVolume = matVolume;
	if ( !pParams->m_matVolume.InverseGeneral( pParams->m_matVolumeInv ) )
	{
		MatrixSetIdentity( pParams->m_matVolumeInv );
	}

	pParams->m_nColorMode = m_iColorMode;
	switch ( m_iColorMode )
	{
	case XOG_COLOR_GRADIENT_TEXTURE:
	case XOG_COLOR_GRADIENT_CUBEMAP:
		if ( !m_GradTexture.IsValid() )
		{
			DevMsg( "Fog grad Texture Invalid \n" );
			pParams->m_nColorMode = XOG_COLOR_TOP_BOTTOM;
		}
		break;
	default:
		pParams->m_nColorMode = XOG_COLOR_TOP_BOTTOM;
		break;
	}

	pParams->m_vColorTop.x = GammaToLinearFullRange( m_colorTop.r * ( 1.0f / 255.0f ) );
	pParams->m_vColorTop.y = GammaToLinearFullRange( m_colorTop.g * ( 1.0f / 255.0f ) );
	pParams->m_vColorTop.z = GammaToLinearFullRange( m_colorTop.b * ( 1.0f / 255.0f ) );
	pParams->m_vColorBottom.x = GammaToLinearFullRange( m_colorBottom.r * ( 1.0f / 255.0f ) );
	pParams->m_vColorBottom.y = GammaToLinearFullRange( m_colorBottom.g * ( 1.0f / 255.0f ) );
	pParams->m_vColorBottom.z = GammaToLinearFullRange( m_colorBottom.b * ( 1.0f / 255.0f ) );

	pParams->m_nReserved = 0;
	pParams->m_vDistParams.x = m_distStart;
	pParams->m_vDistParams.y = m_distEnd;
	pParams->m_vDistParams.z = m_distDensity;
	pParams->m_vColorBottom.w = m_opacityOffsetTop;
	pParams->m_vDistParams.w = m_opacityOffsetBottom;
	pParams->m_vHeightParams.x = m_htZStart;
	pParams->m_vHeightParams.y = m_htZEnd;
	pParams->m_vHeightParams.z = m_htZColStart;
	pParams->m_vHeightParams.w = m_htZColEnd;
	pParams->m_vNoise1Speed.AsVector3D() = m_noise1ScrollSpeed;
	pParams->m_vNoise1Tiling.AsVector3D() = m_noise1Tiling;
	pParams->m_vNoise2Speed.AsVector3D() = m_noise2ScrollSpeed;
	pParams->m_vNoise2Tiling.AsVector3D() = m_noise2Tiling;
	pParams->m_vNoise1Speed.w = m_noiseContrast;
	pParams->m_vNoise1Tiling.w = m_noiseMultiplier;

	m_bDrawnThisFrame = false;
	return 1;
}

CTextureReference C_NewXogVolume::GetGradTexture()
{
	return m_GradTexture;
}

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "cbase.h"
#include "c_point_camera.h"
#include "toolframework/itoolframework.h"
#include "toolframework_client.h"
#include "tier1/KeyValues.h"
#include "rendertexture.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_PointCamera, DT_PointCamera, CPointCamera )
	RecvPropFloat( RECVINFO( m_FOV ) ), 
	RecvPropFloat( RECVINFO( m_Resolution ) ), 
	RecvPropInt( RECVINFO( m_bFogEnable ) ),
	RecvPropInt( RECVINFO( m_FogColor ) ),
	RecvPropFloat( RECVINFO( m_flFogStart ) ), 
	RecvPropFloat( RECVINFO( m_flFogEnd ) ), 
	RecvPropFloat( RECVINFO( m_flFogMaxDensity ) ), 
	RecvPropInt( RECVINFO( m_bActive ) ),
	RecvPropInt( RECVINFO( m_bUseScreenAspectRatio ) ),
	RecvPropInt( RECVINFO( m_nFrameRate ) ),
END_RECV_TABLE()

C_EntityClassList<C_PointCamera> g_PointCameraList;
template<> C_PointCamera *C_EntityClassList<C_PointCamera>::m_pClassList = NULL;

C_PointCamera* GetPointCameraList()
{
	return g_PointCameraList.m_pClassList;
}

C_PointCamera::C_PointCamera()
{
	m_bActive = false;
	m_bFogEnable = false;
	m_nLastRenderTime = 0;

	g_PointCameraList.Insert( this );
}

C_PointCamera::~C_PointCamera()
{
	g_PointCameraList.Remove( this );
}

bool C_PointCamera::ShouldDraw()
{
	return false;
}

void C_PointCamera::PostRender( const CViewSetup &view, VPlane *pFrustum )
{
}

bool C_PointCamera::ShouldRenderScene()
{
	return true;
}

ITexture *C_PointCamera::GetRenderTarget()
{
	return GetCameraTexture();
}

void C_PointCamera::MarkRendered()
{
	m_nLastRenderTime = Plat_USTime();
}

bool C_PointCamera::ShouldRenderThisFrame()
{
	if ( m_nFrameRate )
	{
		if ( Plat_USTime() - m_nLastRenderTime < 1000000ull / m_nFrameRate )
			return false;
	}
	return true;
}

void C_PointCamera::PreRender( const CViewSetup &view, VPlane *pFrustum )
{
	if ( !C_BasePlayer::GetLocalPlayer() )
		return;

	CMatRenderContextPtr pRenderContext( materials );
	VMatrix matView, matProj;
	pRenderContext->GetMatrix( MATERIAL_PROJECTION, &matProj );
	pRenderContext->GetMatrix( MATERIAL_VIEW, &matView );
	MatrixMultiply( matProj, matView, m_matViewProj );
}

float C_PointCamera::GetFOV()
{
	return m_FOV;
}

float C_PointCamera::GetResolution()
{
	return m_Resolution;
}

bool C_PointCamera::IsFogEnabled()
{
	return m_bFogEnable;
}

void C_PointCamera::GetFogColor( unsigned char &r, unsigned char &g, unsigned char &b )
{
	r = m_FogColor.r;
	g = m_FogColor.g;
	b = m_FogColor.b;
}

float C_PointCamera::GetFogStart()
{
	return m_flFogStart;
}

float C_PointCamera::GetFogEnd()
{
	return m_flFogEnd;
}

float C_PointCamera::GetFogMaxDensity()
{
	return m_flFogMaxDensity;
}

bool C_PointCamera::IsActive()
{
	return m_bActive;
}

Vector PointCameraScreenToWorldDir( const vrect_t &rect, C_PointCamera *pCamera )
{
	if ( !pCamera )
		return vec3_origin;

	float x = ( 2.0f * rect.x ) / ( rect.width - 1 ) - 1.0f;
	float y = 1.0f - ( 2.0f * rect.y ) / ( rect.height - 1 );

	VMatrix matInvViewProj;
	MatrixInverseGeneral( pCamera->GetViewProjectionMatrix(), matInvViewProj );

	const VMatrix &m = matInvViewProj;
	float flInvNearW = 1.0f / ( m[3][0] * x + m[3][1] * y + m[3][3] );
	float flInvFarW = 1.0f / ( m[3][0] * x + m[3][1] * y + m[3][2] + m[3][3] );

	Vector vecNear, vecFar;
	vecNear.x = ( m[0][0] * x + m[0][1] * y + m[0][3] ) * flInvNearW;
	vecNear.y = ( m[1][0] * x + m[1][1] * y + m[1][3] ) * flInvNearW;
	vecNear.z = ( m[2][0] * x + m[2][1] * y + m[2][3] ) * flInvNearW;
	vecFar.x = ( m[0][0] * x + m[0][1] * y + m[0][2] + m[0][3] ) * flInvFarW;
	vecFar.y = ( m[1][0] * x + m[1][1] * y + m[1][2] + m[1][3] ) * flInvFarW;
	vecFar.z = ( m[2][0] * x + m[2][1] * y + m[2][2] + m[2][3] ) * flInvFarW;

	Vector vecDir = vecFar - vecNear;
	VectorNormalize( vecDir );
	return vecDir;
}


void C_PointCamera::GetToolRecordingState( KeyValues *msg )
{
	BaseClass::GetToolRecordingState( msg );

	unsigned char r, g, b;
	static MonitorRecordingState_t state;
	state.m_bActive = IsActive() && !IsDormant();
	state.m_flFOV = GetFOV();
	state.m_bFogEnabled = IsFogEnabled();
	state.m_flFogStart = GetFogStart();
	state.m_flFogEnd = GetFogEnd();
	GetFogColor( r, g, b );
	state.m_FogColor.SetColor( r, g, b, 255 );
					  
	msg->SetPtr( "monitor", &state );
}



//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Refractive "pinch" sprite that grows over a set time.
//
//=============================================================================//

#include "cbase.h"
#include "view_scene.h"
#include "fx_interpvalue.h"
#include "c_pixel_visibility.h"
#include "materialsystem/imaterialvar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern void DrawSpriteTangentSpace( const Vector &vecOrigin, float flWidth, float flHeight, color32 color );

class C_Env_Pinch : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_Env_Pinch, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	virtual bool ShouldDraw() { return true; }
	virtual int DrawModel( int flags );
	virtual void ReceiveMessage( int classID, bf_read &msg );

private:
	float				m_flEndSize;
	float				m_flEndTime;
	CInterpolatedValue	m_RefractAmount;
	CInterpolatedValue	m_Scale;
	pixelvis_handle_t	m_queryHandle;
};

IMPLEMENT_CLIENTCLASS_DT( C_Env_Pinch, DT_Env_Pinch, CEnv_Pinch )
END_RECV_TABLE()

int C_Env_Pinch::DrawModel( int flags )
{
	if ( gpGlobals->curtime > m_flEndTime )
		return 1;

	CMatRenderContextPtr pRenderContext( materials );
	pRenderContext->Flush();
	UpdateRefractTexture();

	IMaterial *pMat = materials->FindMaterial( "effects/strider_pinch_dudv", TEXTURE_GROUP_CLIENT_EFFECTS );

	pixelvis_queryparams_t params;
	params.Init( GetAbsOrigin(), 4.0f );

	IMaterialVar *pVar = pMat->FindVar( "$refractamount", NULL );
	pVar->SetFloatValue( PixelVisibility_FractionVisible( params, &m_queryHandle ) * m_RefractAmount.Interp( gpGlobals->curtime ) );

	pRenderContext->Bind( pMat, (IClientRenderable*)this );

	float sin1 = sinf( gpGlobals->curtime * 10 );
	float sin2 = sinf( gpGlobals->curtime );
	float scale = m_Scale.Interp( gpGlobals->curtime );

	float scaleY = ( sin1 * sin2 ) * m_flEndSize * 1.1f;
	float scaleX = ( sin2 * sin2 ) * m_flEndSize * 1.1f;

	static color32 white = { 255, 255, 255, 180 };
	DrawSpriteTangentSpace( GetAbsOrigin(), scale + scaleX, scale + scaleY, white );

	return 1;
}

void C_Env_Pinch::ReceiveMessage( int classID, bf_read &msg )
{
	if ( classID != GetClientClass()->m_ClassID )
	{
		BaseClass::ReceiveMessage( classID, msg );
		return;
	}

	if ( msg.ReadByte() == 0 )
	{
		// Trap: stopping does the opposite. The pinch never ends and stays at its final size.
		m_flEndTime = FLT_MAX;
		return;
	}

	float flTimer = msg.ReadFloat();
	float flStartSize = msg.ReadFloat();
	float flEndSize = msg.ReadFloat();

	m_flEndSize = flEndSize;
	m_Scale.Init( flStartSize, flEndSize, flTimer, INTERP_SPLINE );
	m_RefractAmount.Init( 0.0f, 0.1f, flTimer * 0.75f, INTERP_SPLINE );
	m_flEndTime = flTimer + gpGlobals->curtime;
}

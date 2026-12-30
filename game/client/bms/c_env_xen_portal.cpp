//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen portal effect. What players see is XenPortalFxCallback below: particles, zap lines and a
//			green light. The refracting sprite of C_Env_XenPortalEffect never appears, because the server
//			never sends the message that starts it.
//
//=============================================================================//

#include "cbase.h"
#include "fx_interpvalue.h"
#include "materialsystem/imaterialvar.h"
#include "c_pixel_visibility.h"
#include "view.h"
#include "view_scene.h"
#include "IEffects.h"
#include "c_te_effect_dispatch.h"
#include "particle_property.h"
#include "particles_new.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern void DrawSpriteTangentSpace( const Vector &vecOrigin, float flWidth, float flHeight, color32 color );

#define XENPORTAL_START		1
#define XENPORTAL_DURATION	1.8f

class C_Env_XenPortalEffect : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_Env_XenPortalEffect, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_Env_XenPortalEffect( void )
	{
		m_vecPortalOrigin.Invalidate();
		m_FXCoreScale.SetAbsolute( 0.0f );
		m_FXCoreAlpha.SetAbsolute( 0.0f );
		m_flDieTime = 0.0f;
	}

	virtual bool ShouldDraw( void )
	{
		return gpGlobals->curtime < m_flDieTime;
	}

	virtual int DrawModel( int flags )
	{
		if ( !ShouldDraw() )
			return 1;

		if ( PixelVisibility_IsAvailable() )
		{
			if ( !m_vecPortalOrigin.IsValid() )
			{
				m_vecPortalOrigin = GetRenderOrigin();
			}

			CMatRenderContextPtr pRenderContext( materials );
			pRenderContext->Flush();
			UpdateRefractTexture();

			IMaterial *pMat = materials->FindMaterial( "effects/strider_pinch_dudv", TEXTURE_GROUP_CLIENT_EFFECTS );

			pixelvis_queryparams_t params;
			params.Init( m_vecPortalOrigin, 4.0f );

			IMaterialVar *pVar = pMat->FindVar( "$refractamount", NULL );
			pVar->SetFloatValue( PixelVisibility_FractionVisible( params, &m_queryHandle ) * m_FXCoreAlpha.Interp( gpGlobals->curtime ) );

			pRenderContext->Bind( pMat, (IClientRenderable*)this );

			float sin1 = sinf( gpGlobals->curtime * 10 );
			float sin2 = sinf( gpGlobals->curtime );

			float scale = m_FXCoreScale.Interp( gpGlobals->curtime );
			float scaleY = ( sin1 * sin2 ) * 32.0f;
			float scaleX = ( sin2 * sin2 ) * 32.0f;

			static color32 white = { 255, 255, 255, 180 };
			DrawSpriteTangentSpace( m_vecPortalOrigin, scale + scaleX, scale + scaleY, white );
		}

		return 1;
	}

	virtual void ReceiveMessage( int classID, bf_read &msg )
	{
		if ( classID != GetClientClass()->m_ClassID )
		{
			// Message is for subclass
			BaseClass::ReceiveMessage( classID, msg );
			return;
		}

		int messageType = msg.ReadByte();
		switch( messageType )
		{
		case XENPORTAL_START:
			{
				float flScale = msg.ReadLong() * 4.0f;
				m_FXCoreScale.Init( flScale, flScale * 0.3333f, XENPORTAL_DURATION, INTERP_SPLINE );
				m_FXCoreAlpha.Init( 0.0f, 0.1f, 1.35f, INTERP_SPLINE );
				msg.ReadBitVec3Coord( m_vecPortalOrigin );
				m_flDieTime = gpGlobals->curtime + 1.8;
			}
			break;
		}
	}

private:
	Vector				m_vecPortalOrigin;
	CInterpolatedValue	m_FXCoreAlpha;
	CInterpolatedValue	m_FXCoreScale;
	float				m_flDieTime;
	pixelvis_handle_t	m_queryHandle;
};

IMPLEMENT_CLIENTCLASS_DT( C_Env_XenPortalEffect, DT_Env_XenPortalEffect, CEnv_XenPortalEffect )
END_RECV_TABLE()

ConVar cl_envportal_light_on( "cl_envportal_light_on", "1", FCVAR_CLIENTDLL, "" );
ConVar cl_envportal_light_col_R( "cl_envportal_light_col_R", "32", FCVAR_CLIENTDLL, "" );	// shipped: 170 (skill.cfg)
ConVar cl_envportal_light_col_G( "cl_envportal_light_col_G", "255", FCVAR_CLIENTDLL, "" );
ConVar cl_envportal_light_col_B( "cl_envportal_light_col_B", "32", FCVAR_CLIENTDLL, "" );	// shipped: 80 (skill.cfg)
ConVar cl_envportal_light_intensity( "cl_envportal_light_intensity", "4000", FCVAR_CLIENTDLL, "" );
ConVar cl_envportal_light_range( "cl_envportal_light_range", "512", FCVAR_CLIENTDLL, "" );
ConVar cl_envportal_light_ttl( "cl_envportal_light_ttl", "1.25", FCVAR_CLIENTDLL, "" );	// seconds

//-----------------------------------------------------------------------------
// Purpose: Portal particles, zap lines to the surroundings and a short-lived light
//-----------------------------------------------------------------------------
void XenPortalFxCallback( const CEffectData &data )
{
	C_BaseEntity *pEnt = data.GetEntity();
	if ( !pEnt )
		return;
	// Players don't see their own portal.
	if ( pEnt == C_BasePlayer::GetLocalPlayer() )
		return;

	CNewParticleEffect *pPortal = pEnt->ParticleProp()->Create( "xen_portal", PATTACH_CUSTOMORIGIN );
	if ( pPortal )
	{
		pPortal->SetControlPoint( 0, data.m_vOrigin );
		pPortal->SetControlPoint( 3, Vector( data.m_flScale, data.m_flScale, data.m_flScale ) );
	}

	// 4 to 7 lines, each up to 1024 units long
	for ( int i = 0; i <= random->RandomInt( 3, 6 ); i++ )
	{
		CNewParticleEffect *pLines = pEnt->ParticleProp()->Create( "xen_portal_lines", PATTACH_CUSTOMORIGIN );
		if ( !pLines )
			continue;

		Vector vecDir;
		vecDir.Random( -1.0f, 1.0f );

		trace_t tr;
		UTIL_TraceLine( data.m_vOrigin, data.m_vOrigin + vecDir * 1024.0f, MASK_SOLID_BRUSHONLY, pEnt, COLLISION_GROUP_NONE, &tr );

		Vector vecForward = tr.endpos - tr.startpos;
		VectorNormalize( vecForward );

		Vector vecRight, vecUp;
		VectorVectors( vecForward, vecRight, vecUp );

		pLines->SetControlPoint( 0, tr.startpos );
		pLines->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
		pLines->SetControlPoint( 1, tr.endpos );
		pLines->SetControlPoint( 3, Vector( data.m_flScale, data.m_flScale, data.m_flScale ) );

		g_pEffects->Sparks( tr.endpos + tr.plane.normal * 2.0f, 1, 1, &tr.plane.normal );
		UTIL_DecalTrace( &tr, "ZapScorch" );
	}

	if ( !cl_envportal_light_on.GetBool() )
		return;

	newCodeLight_Point_t *pLight = g_NewRenderer.CreateCodePointLight( 1 );
	if ( !pLight )
		return;

	pLight->m_bActive = true;
	pLight->m_nUnknown34[1] = 2;
	CodeLightSetOrigin( pLight, data.m_vOrigin );
	pLight->m_vecColor.x = GammaToLinearFullRange( cl_envportal_light_col_R.GetFloat() / 255.0f );
	pLight->m_vecColor.y = GammaToLinearFullRange( cl_envportal_light_col_G.GetFloat() / 255.0f );
	pLight->m_vecColor.z = GammaToLinearFullRange( cl_envportal_light_col_B.GetFloat() / 255.0f );
	pLight->m_flMaxDist = cl_envportal_light_intensity.GetFloat();
	pLight->m_flRange = cl_envportal_light_range.GetFloat();
	CodeLightStyle( pLight ) = 0;
	pLight->m_nQualityLevel = 2;
	CodeLightDieTime( pLight ) = gpGlobals->curtime + cl_envportal_light_ttl.GetFloat();
	g_NewRenderer.AddCodeLight( pLight );
	CodeLightSetOrigin( pLight, data.m_vOrigin );
}

DECLARE_CLIENT_EFFECT( "XenPortalFx", XenPortalFxCallback );

void DrawSpriteTangentSpace( const Vector &vecOrigin, float flWidth, float flHeight, color32 color )
{
	unsigned char pColor[4] = { color.r, color.g, color.b, color.a };

	// Generate half-widths
	flWidth *= 0.5f;
	flHeight *= 0.5f;

	// Compute direction vectors for the sprite
	Vector fwd, right( 1, 0, 0 ), up( 0, 1, 0 );
	VectorSubtract( CurrentViewOrigin(), vecOrigin, fwd );
	float flDist = VectorNormalize( fwd );
	if (flDist >= 1e-3)
	{
		CrossProduct( CurrentViewUp(), fwd, right );
		flDist = VectorNormalize( right );
		if (flDist >= 1e-3)
		{
			CrossProduct( fwd, right, up );
		}
		else
		{
			// In this case, fwd == g_vecVUp, it's right above or 
			// below us in screen space
			CrossProduct( fwd, CurrentViewRight(), up );
			VectorNormalize( up );
			CrossProduct( up, fwd, right );
		}
	}

	Vector left = -right;
	Vector down = -up;
	Vector back = -fwd;

	CMeshBuilder meshBuilder;
	Vector point;
	CMatRenderContextPtr pRenderContext( materials );
	IMesh* pMesh = pRenderContext->GetDynamicMesh( );

	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

	meshBuilder.Color4ubv (pColor);
	meshBuilder.TexCoord2f (0, 0, 1);
	VectorMA (vecOrigin, -flHeight, up, point);
	VectorMA (point, -flWidth, right, point);
	meshBuilder.TangentS3fv( left.Base() );
	meshBuilder.TangentT3fv( down.Base() );
	meshBuilder.Normal3fv( back.Base() );
	meshBuilder.Position3fv (point.Base());
	meshBuilder.AdvanceVertex();

	meshBuilder.Color4ubv (pColor);
	meshBuilder.TexCoord2f (0, 0, 0);
	VectorMA (vecOrigin, flHeight, up, point);
	VectorMA (point, -flWidth, right, point);
	meshBuilder.TangentS3fv( left.Base() );
	meshBuilder.TangentT3fv( down.Base() );
	meshBuilder.Normal3fv( back.Base() );
	meshBuilder.Position3fv (point.Base());
	meshBuilder.AdvanceVertex();

	meshBuilder.Color4ubv (pColor);
	meshBuilder.TexCoord2f (0, 1, 0);
	VectorMA (vecOrigin, flHeight, up, point);
	VectorMA (point, flWidth, right, point);
	meshBuilder.TangentS3fv( left.Base() );
	meshBuilder.TangentT3fv( down.Base() );
	meshBuilder.Normal3fv( back.Base() );
	meshBuilder.Position3fv (point.Base());
	meshBuilder.AdvanceVertex();

	meshBuilder.Color4ubv (pColor);
	meshBuilder.TexCoord2f (0, 1, 1);
	VectorMA (vecOrigin, -flHeight, up, point);
	VectorMA (point, flWidth, right, point);
	meshBuilder.TangentS3fv( left.Base() );
	meshBuilder.TangentT3fv( down.Base() );
	meshBuilder.Normal3fv( back.Base() );
	meshBuilder.Position3fv (point.Base());
	meshBuilder.AdvanceVertex();

	meshBuilder.End();
	pMesh->Draw();
}

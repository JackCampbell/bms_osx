//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the gluon gun: beam renderable (main beam, spiral
//			beam and glow sprites along a quadratic curve).
//
//=============================================================================//

#include "cbase.h"
#include "beamdraw.h"
#include "materialsystem/imaterial.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_gluon_global_noise_scroll( "cl_gluon_global_noise_scroll", "-6", FCVAR_CHEAT );
ConVar cl_gluon_global_noise_radius( "cl_gluon_global_noise_radius", "10", FCVAR_CHEAT );
ConVar cl_gluon_global_noise_scroll_distance( "cl_gluon_global_noise_scroll_distance", "400", FCVAR_CHEAT );
ConVar cl_gluon_main_beam_alpha( "cl_gluon_main_beam_alpha", "0.6", FCVAR_CHEAT );
ConVar cl_gluon_main_beam_scroll( "cl_gluon_main_beam_scroll", "16", FCVAR_CHEAT );
ConVar cl_gluon_main_beam_point_per_distance( "cl_gluon_main_beam_point_per_distance", "12", FCVAR_CHEAT );
ConVar cl_gluon_main_beam_size( "cl_gluon_main_beam_size", "12", FCVAR_CHEAT );
ConVar cl_gluon_spiral_beam_alpha( "cl_gluon_spiral_beam_alpha", "0.8", FCVAR_CHEAT );
ConVar cl_gluon_spiral_beam_scroll( "cl_gluon_spiral_beam_scroll", "24", FCVAR_CHEAT );
ConVar cl_gluon_spiral_beam_point_per_distance( "cl_gluon_spiral_beam_point_per_distance", "14", FCVAR_CHEAT );
ConVar cl_gluon_spiral_beam_point_per_spiral( "cl_gluon_spiral_beam_point_per_spiral", "4", FCVAR_CHEAT );
ConVar cl_gluon_spiral_beam_spiral_theta_step( "cl_gluon_spiral_beam_spiral_theta_step", "0.27", FCVAR_CHEAT );
ConVar cl_gluon_spiral_beam_spiral_radius( "cl_gluon_spiral_beam_spiral_radius", "5", FCVAR_CHEAT );
ConVar cl_gluon_spiral_beam_size( "cl_gluon_spiral_beam_size", "3.8", FCVAR_CHEAT );
ConVar cl_gluon_glow_point_per_distance( "cl_gluon_glow_point_per_distance", "10", FCVAR_CHEAT );
ConVar cl_gluon_glow_size_min( "cl_gluon_glow_size_min", "30", FCVAR_CHEAT );
ConVar cl_gluon_glow_size_max( "cl_gluon_glow_size_max", "40", FCVAR_CHEAT );
ConVar cl_gluon_glow_alpha_min( "cl_gluon_glow_alpha_min", "10", FCVAR_CHEAT );
ConVar cl_gluon_glow_alpha_max( "cl_gluon_glow_alpha_max", "20", FCVAR_CHEAT );
ConVar cl_gluon_noise_end_frequency( "cl_gluon_noise_end_frequency", "3", FCVAR_CHEAT );
ConVar cl_gluon_noise_middle_frequency( "cl_gluon_noise_middle_frequency", "3", FCVAR_CHEAT );
ConVar cl_gluon_noise_middle_amplitude( "cl_gluon_noise_middle_amplitude", "20", FCVAR_CHEAT );
ConVar cl_gluon_awesome_dlight( "cl_gluon_awesome_dlight", "1", FCVAR_CHEAT );

class C_GluonBeamFx : public CDefaultClientRenderable
{
public:
	virtual ~C_GluonBeamFx();

	virtual const Vector &GetRenderOrigin( void );
	virtual const QAngle &GetRenderAngles( void );
	virtual const matrix3x4_t &RenderableToWorldTransform();
	virtual bool ShouldDraw( void );
	virtual bool IsTransparent( void );
	virtual bool ShouldReceiveProjectedTextures( int flags );
	virtual int DrawModel( int flags );
	virtual void GetRenderBounds( Vector &mins, Vector &maxs );

	bool m_bActive;
	Vector m_vecStart;
	Vector m_vecControl;
	Vector m_vecEnd;
	int m_nMaterialSet;		// 1 when supercharged
	CMaterialReference m_MainBeamMaterial[2];
	CMaterialReference m_GlowMaterial[2];
	CMaterialReference m_SpiralBeamMaterial[2];
};

const Vector &C_GluonBeamFx::GetRenderOrigin( void )
{
	return m_vecEnd;
}

const QAngle &C_GluonBeamFx::GetRenderAngles( void )
{
	return vec3_angle;
}

bool C_GluonBeamFx::ShouldDraw( void )
{
	return true;
}

bool C_GluonBeamFx::IsTransparent( void )
{
	return true;
}

bool C_GluonBeamFx::ShouldReceiveProjectedTextures( int flags )
{
	return false;
}

const matrix3x4_t &C_GluonBeamFx::RenderableToWorldTransform()
{
	static matrix3x4_t mat;
	SetIdentityMatrix( mat );
	MatrixSetColumn( GetRenderOrigin(), 3, mat );
	return mat;
}

C_GluonBeamFx::~C_GluonBeamFx()
{
	m_MainBeamMaterial[0].Shutdown();
	m_MainBeamMaterial[1].Shutdown();
	m_GlowMaterial[0].Shutdown();
	m_GlowMaterial[1].Shutdown();
	m_SpiralBeamMaterial[0].Shutdown();
	m_SpiralBeamMaterial[1].Shutdown();

	m_bActive = false;
	if ( m_hRenderHandle != INVALID_CLIENT_RENDER_HANDLE )
	{
		ClientLeafSystem()->RemoveRenderable( m_hRenderHandle );
	}
}

void C_GluonBeamFx::GetRenderBounds( Vector &mins, Vector &maxs )
{
	ClearBounds( mins, maxs );
	AddPointToBounds( m_vecStart, mins, maxs );
	AddPointToBounds( m_vecEnd, mins, maxs );
	mins -= GetRenderOrigin();
	maxs -= GetRenderOrigin();
}

int C_GluonBeamFx::DrawModel( int flags )
{
	// TODO: retail 0x3d3e30 (7376 bytes): CBeamSegDraw main beam and spiral beam along the quadratic
	// curve m_vecStart / m_vecControl / m_vecEnd with Valve 1D noise, then glow sprites; materials
	// indexed by m_nMaterialSet.
	return 0;
}

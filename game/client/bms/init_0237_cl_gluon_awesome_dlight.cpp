//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the gluon gun: beam renderable (main beam, spiral
//			beam and glow sprites along a quadratic curve).
//
//=============================================================================//

#include "cbase.h"
#include "beamdraw.h"
#include "materialsystem/imaterial.h"
#include "c_bms_player.h"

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
	C_GluonBeamFx();
	virtual ~C_GluonBeamFx();

	void Update( C_BasePlayer *pOwner, const Vector &vecStart, const Vector &vecControl, const Vector &vecEnd );
	void Deactivate( void );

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

inline float GluonNoiseHash( int n )
{
	n = ( n << 13 ) ^ n;
	n = ( ( n * n * 19379 + 819233 ) * n + 1266122899 ) & 0x7fffffff;
	return n / 1073741824.0f - 1.0f;
}

// x is 16.16 fixed point
inline float GluonNoise( int x )
{
	int i = x >> 16;
	float flNoise0 = GluonNoiseHash( i );
	float flNoise1 = GluonNoiseHash( i + 1 );
	float f = ( 1.0f - cosf( ( x & 0xffff ) / 65536.0f * M_PI ) ) * 0.5f;
	return flNoise0 * ( 1.0f - f ) + flNoise1 * f;
}

inline Vector GluonBeamPoint( const Vector &vecStart, const Vector &vecControl, const Vector &vecEnd, float t )
{
	float flInv = 1.0f - t;
	float a = flInv * flInv;
	float b = 2.0f * t * flInv;
	float c = t * t;
	return vecEnd * a + vecControl * b + vecStart * c;
}

inline void AddGluonBeamNoise( Vector &vecPoint, float t, float flLength, const Vector &vecRight, const Vector &vecUp )
{
	float flNoise = GluonNoise( RoundFloatToInt( ( gpGlobals->curtime * cl_gluon_global_noise_scroll.GetFloat() - t * flLength / cl_gluon_global_noise_scroll_distance.GetFloat() ) * 65536.0f ) ) * M_PI;
	float flRadius = cl_gluon_global_noise_radius.GetFloat() * TableSin( t * M_PI );
	vecPoint += ( vecRight * TableCos( flNoise ) + vecUp * TableSin( flNoise ) ) * flRadius;
}

int C_GluonBeamFx::DrawModel( int flags )
{
	if ( !m_bActive )
		return 0;

	Vector vecDir = m_vecStart - m_vecEnd;
	float flLength = VectorNormalize( vecDir );
	Vector vecRight, vecUp;
	VectorVectors( vecDir, vecRight, vecUp );

	CMatRenderContextPtr pRenderContext( materials );

	if ( m_nMaterialSet == 0 )
	{
		pRenderContext->DepthRange( 0.0f, 0.1f );
	}

	int nSegs = MAX( 3, RoundFloatToInt( flLength / cl_gluon_main_beam_point_per_distance.GetFloat() ) + 1 );
	float flScroll = gpGlobals->curtime * cl_gluon_main_beam_scroll.GetFloat();

	CBeamSegDraw beamDraw;
	beamDraw.Start( pRenderContext, nSegs, m_MainBeamMaterial[m_nMaterialSet] );

	BeamSeg_t seg;
	seg.m_flWidth = cl_gluon_main_beam_size.GetFloat();
	seg.m_vColor.Init( 1.0f, 1.0f, 1.0f );
	seg.m_flAlpha = cl_gluon_main_beam_alpha.GetFloat();
	seg.m_flTexCoord = fmod( flScroll, 1.0f );

	for ( int i = 0; i < nSegs; i++ )
	{
		float t = (float)i / (float)nSegs;
		seg.m_vPos = GluonBeamPoint( m_vecStart, m_vecControl, m_vecEnd, t );
		AddGluonBeamNoise( seg.m_vPos, t, flLength, vecRight, vecUp );
		beamDraw.NextSeg( &seg );
	}

	beamDraw.End();

	int nSpiralSegs = MAX( 3, RoundFloatToInt( flLength / cl_gluon_spiral_beam_point_per_distance.GetFloat() ) + 1 ) * cl_gluon_spiral_beam_point_per_spiral.GetInt();
	flScroll = gpGlobals->curtime * cl_gluon_spiral_beam_scroll.GetFloat();

	CBeamSegDraw spiralDraw;
	spiralDraw.Start( pRenderContext, nSpiralSegs, m_SpiralBeamMaterial[m_nMaterialSet] );

	BeamSeg_t spiralSeg;
	spiralSeg.m_flWidth = cl_gluon_spiral_beam_size.GetFloat();
	spiralSeg.m_vColor.Init( 1.0f, 1.0f, 1.0f );
	spiralSeg.m_flAlpha = cl_gluon_spiral_beam_alpha.GetFloat();
	spiralSeg.m_flTexCoord = fmod( flScroll, 1.0f );

	Vector vecPrev = m_vecEnd - vecDir;
	float flTheta = fmod( flScroll, 2.0f * M_PI_F );

	for ( int i = 0; i < nSpiralSegs; i++ )
	{
		float t = (float)i / (float)nSpiralSegs;
		spiralSeg.m_vPos = GluonBeamPoint( m_vecStart, m_vecControl, m_vecEnd, t );
		AddGluonBeamNoise( spiralSeg.m_vPos, t, flLength, vecRight, vecUp );

		float flRadius = cl_gluon_spiral_beam_spiral_radius.GetFloat() * Bias( t, 0.85f );
		flTheta += cl_gluon_spiral_beam_spiral_theta_step.GetFloat();

		Vector vecDelta = spiralSeg.m_vPos - vecPrev;
		vecPrev = spiralSeg.m_vPos;
		VectorNormalize( vecDelta );
		Vector vecSpiralRight, vecSpiralUp;
		VectorVectors( vecDelta, vecSpiralRight, vecSpiralUp );

		spiralSeg.m_vPos += ( vecSpiralRight * TableCos( flTheta ) + vecSpiralUp * TableSin( flTheta ) ) * flRadius;
		spiralDraw.NextSeg( &spiralSeg );
	}

	spiralDraw.End();

	pRenderContext->Bind( m_GlowMaterial[m_nMaterialSet], this );

	int nGlows = MAX( 3, RoundFloatToInt( flLength / cl_gluon_glow_point_per_distance.GetFloat() ) + 1 );
	for ( int i = 0; i < nGlows; i++ )
	{
		float t = (float)i / (float)nGlows;
		Vector vecPos = GluonBeamPoint( m_vecStart, m_vecControl, m_vecEnd, t );
		AddGluonBeamNoise( vecPos, t, flLength, vecRight, vecUp );

		float flSize = RandomFloat( cl_gluon_glow_size_min.GetFloat(), cl_gluon_glow_size_max.GetFloat() );
		color32 color = { 0, 128, 245, (byte)RandomInt( cl_gluon_glow_alpha_min.GetInt(), cl_gluon_glow_alpha_max.GetInt() ) };
		DrawSprite( vecPos, flSize, flSize, color );
	}

	if ( m_nMaterialSet == 0 )
	{
		pRenderContext->DepthRange( 0.0f, 1.0f );
	}

	return 1;
}

C_GluonBeamFx::C_GluonBeamFx() : m_bActive( false ), m_vecStart( 0, 0, 0 ), m_vecControl( 0, 0, 0 ), m_vecEnd( 0, 0, 0 )
{
	m_MainBeamMaterial[0].Init( "effects/gluon_beam_noz", TEXTURE_GROUP_OTHER );
	m_MainBeamMaterial[1].Init( "effects/gluon_beam_z", TEXTURE_GROUP_OTHER );
	m_GlowMaterial[0].Init( "effects/gluon_glow_noz", TEXTURE_GROUP_OTHER );
	m_GlowMaterial[1].Init( "effects/gluon_glow_z", TEXTURE_GROUP_OTHER );
	m_SpiralBeamMaterial[0].Init( "sprites/physbeam_noz", TEXTURE_GROUP_OTHER );
	m_SpiralBeamMaterial[1].Init( "sprites/physbeam_z", TEXTURE_GROUP_OTHER );
	m_nMaterialSet = -1;
}

void C_GluonBeamFx::Update( C_BasePlayer *pOwner, const Vector &vecStart, const Vector &vecControl, const Vector &vecEnd )
{
	m_bActive = true;
	m_vecStart = vecStart;
	m_vecControl = vecControl;
	m_vecEnd = vecEnd;

	if ( m_hRenderHandle == INVALID_CLIENT_RENDER_HANDLE )
	{
		ClientLeafSystem()->AddRenderable( this, RENDER_GROUP_TRANSLUCENT_ENTITY );
	}
	else
	{
		ClientLeafSystem()->RenderableChanged( m_hRenderHandle );
	}

	if ( GetLocalOrObservedPlayer() == pOwner && pOwner->InFirstPersonView() )
	{
		m_nMaterialSet = 0;
	}
	else
	{
		m_nMaterialSet = 1;
	}
}

void C_GluonBeamFx::Deactivate( void )
{
	m_bActive = false;
	if ( m_hRenderHandle != INVALID_CLIENT_RENDER_HANDLE )
	{
		ClientLeafSystem()->RemoveRenderable( m_hRenderHandle );
	}
}

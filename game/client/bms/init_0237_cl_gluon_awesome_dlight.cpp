//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the gluon gun: beam renderable (main beam, spiral
//			beam and glow sprites along a quadratic curve), effects and decal trails.
//
//=============================================================================//

#include "cbase.h"
#include "beamdraw.h"
#include "materialsystem/imaterial.h"
#include "c_bms_player.h"
#include "weapon_gluon_shared.h"
#include "bms_viewmodel.h"
#include "bms_decal_trail.h"
#include "bms_codelights.h"
#include "iinput.h"
#include "vgui/ISurface.h"
#include "vgui_controls/Controls.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_gluon_global_noise_scroll( "cl_gluon_global_noise_scroll", "-6", FCVAR_CHEAT );
ConVar cl_gluon_global_noise_radius( "cl_gluon_global_noise_radius", "10", FCVAR_CHEAT );
ConVar cl_gluon_global_noise_scroll_distance( "cl_gluon_global_noise_scroll_distance", "400", FCVAR_CHEAT );
ConVar cl_gluon_main_beam_alpha( "cl_gluon_main_beam_alpha", "0.6", FCVAR_CHEAT );
ConVar cl_gluon_main_beam_scroll( "cl_gluon_main_beam_scroll", "16", FCVAR_CHEAT );
// The "point_per_distance" settings are units between two points, so a LOWER number makes a smoother beam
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
// 1 = light up the spot the beam hits, using the "GluonRay" light preset
ConVar cl_gluon_awesome_dlight( "cl_gluon_awesome_dlight", "1", FCVAR_CHEAT );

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
	const Vector &vecOrigin = GetRenderOrigin();
	MatrixSetColumn( vecOrigin, 3, mat );
	return mat;
}

void C_Weapon_Gluon::DrawCrosshair( void )
{
	C_BlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

	WeaponAttackMode_t mode = GetCurrentAttackMode();
	const Vector &vecSpread = GetBulletSpread( mode );
#ifdef _MSC_VER
	float flSpreadX = vecSpread.x;
	int iSpreadX = std::floor( (float)ScreenWidth() * RAD2DEG( ::asin( (double)flSpreadX ) ) / pPlayer->GetDefaultFOV() + 0.5f );
	float flSpreadY = vecSpread.y;
	int iSpreadY = std::floor( (float)ScreenWidth() * RAD2DEG( ::asin( (double)flSpreadY ) ) / pPlayer->GetDefaultFOV() + 0.5f );
	int iRadius = MIN( iSpreadX, iSpreadY );
	vgui::surface()->DrawOutlinedCircle( ScreenWidth() / 2, ScreenHeight() / 2, iRadius, 16 );
#else
	int iSpreadX = std::floor( ScreenWidth() * RAD2DEG( asin( vecSpread.x ) ) / pPlayer->GetDefaultFOV() + 0.5f );
	int iSpreadY = std::floor( ScreenWidth() * RAD2DEG( asin( vecSpread.y ) ) / pPlayer->GetDefaultFOV() + 0.5f );
	vgui::surface()->DrawOutlinedCircle( ScreenWidth() / 2, ScreenHeight() / 2, MIN( iSpreadX, iSpreadY ), 16 );
#endif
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

void C_Weapon_Gluon::Spawn( void )
{
	BaseClass::Spawn();

	if ( m_pDecalTrail1 && m_pDecalTrail2 )
	{
		if ( !m_pDecalTrail1->Init( "effects/gluon_glow_trail", "" ) )
		{
			Warning( "Could not initialize decal trail 1.\n" );
			return;
		}

		if ( !m_pDecalTrail2->Init( "effects/gluon_burn_trail", "" ) )
		{
			Warning( "Could not initialize decal trail 2.\n" );
			return;
		}
	}
}

C_Weapon_Gluon::~C_Weapon_Gluon()
{
	if ( m_pDecalTrail1 )
	{
		delete m_pDecalTrail1;
	}

	if ( m_pDecalTrail2 )
	{
		delete m_pDecalTrail2;
	}
}

void C_Weapon_Gluon::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( m_iLastFiringState != m_iFiringState )
	{
		m_bFiringStateChanged = true;
	}

	C_BaseAnimating *pEntity;
	if ( C_BasePlayer::IsLocalPlayer( GetOwner() ) && !input->CAM_IsThirdPerson() && GetBlackMesaViewModel( 0 ) )
		pEntity = GetBlackMesaViewModel( 0 );
	else
		pEntity = this;

	CParticleProperty *pParticleProp = pEntity->ParticleProp();
	if ( m_bIsChargedByRadiation && !m_hSuperchargeArc1 )
	{
		m_hSuperchargeArc1 = pParticleProp->Create( "gluon_supercharge", PATTACH_POINT_FOLLOW, LookupAttachment( "arc01" ) );
		m_hSuperchargeArc2 = pParticleProp->Create( "gluon_supercharge", PATTACH_POINT_FOLLOW, LookupAttachment( "arc02" ) );
		m_hSuperchargeArc3 = pParticleProp->Create( "gluon_supercharge", PATTACH_POINT_FOLLOW, LookupAttachment( "arc03" ) );
	}

	if ( !m_bIsChargedByRadiation && m_hSuperchargeArc1 )
	{
		pParticleProp->StopEmission( m_hSuperchargeArc1 );
		pParticleProp->StopEmission( m_hSuperchargeArc2 );
		pParticleProp->StopEmission( m_hSuperchargeArc3 );
		m_hSuperchargeArc1 = NULL;
		m_hSuperchargeArc2 = NULL;
		m_hSuperchargeArc3 = NULL;
	}

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

inline Vector GluonBeamPoint( const Vector &vecStart, const Vector &vecControl, const Vector &vecEnd, float t )
{
	float u = 1.0f - t;
	// t runs backwards: 0 is where the beam hits, 1 is the gun
	return vecStart * ( t * t ) + vecControl * ( 2.0f * u * t ) + vecEnd * ( u * u );
}

inline void C_GluonBeamFx::AddGlobalNoise( const Vector &vecForward, const Vector &vecRight, const Vector &vecUp, float flLength, float t, Vector &vecPoint )
{
	float flScroll = gpGlobals->curtime * cl_gluon_global_noise_scroll.GetFloat();
	float flDist = flLength * t;
	float flNoise = GluonNoise( RoundFloatToInt( ( flScroll - flDist / cl_gluon_global_noise_scroll_distance.GetFloat() ) * 65536.0f ) ) * M_PI;
	float flRadius = cl_gluon_global_noise_radius.GetFloat() * TableSin( t * M_PI );
	Vector vecOffset = vecRight * TableCos( flNoise ) + vecUp * TableSin( flNoise );
	VectorMA( vecPoint, flRadius, vecOffset, vecPoint );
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
		// Own beam in first person: squeeze it into the front of the depth range so walls cannot cut it off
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
		AddGlobalNoise( vecDir, vecRight, vecUp, flLength, t, seg.m_vPos );
		beamDraw.NextSeg( &seg );
	}

	beamDraw.End();

	int nSpiralSegs = MAX( 3, RoundFloatToInt( flLength / cl_gluon_spiral_beam_point_per_distance.GetFloat() ) + 1 ) * cl_gluon_spiral_beam_point_per_spiral.GetInt();
	float flSpiralScroll = gpGlobals->curtime * cl_gluon_spiral_beam_scroll.GetFloat();

	CBeamSegDraw spiralDraw;
	spiralDraw.Start( pRenderContext, nSpiralSegs, m_SpiralBeamMaterial[m_nMaterialSet] );

	BeamSeg_t spiralSeg;
	spiralSeg.m_flWidth = cl_gluon_spiral_beam_size.GetFloat();
	spiralSeg.m_vColor.Init( 1.0f, 1.0f, 1.0f );
	spiralSeg.m_flAlpha = cl_gluon_spiral_beam_alpha.GetFloat();
	spiralSeg.m_flTexCoord = fmod( flSpiralScroll, 1.0f );

	Vector vecPrev = m_vecEnd - vecDir;
	float flTheta = fmod( flSpiralScroll, 2.0f * M_PI_F );

	for ( int i = 0; i < nSpiralSegs; i++ )
	{
		float t = (float)i / (float)nSpiralSegs;
		spiralSeg.m_vPos = GluonBeamPoint( m_vecStart, m_vecControl, m_vecEnd, t );
		AddGlobalNoise( vecDir, vecRight, vecUp, flLength, t, spiralSeg.m_vPos );

		// The spiral is tight at the hit point and widens towards the gun
		float flRadius = cl_gluon_spiral_beam_spiral_radius.GetFloat() * Bias( t, 0.85f );
		flTheta += cl_gluon_spiral_beam_spiral_theta_step.GetFloat();

		Vector vecDelta = spiralSeg.m_vPos - vecPrev;
		VectorNormalize( vecDelta );
		vecPrev = spiralSeg.m_vPos;
		Vector vecSpiralRight, vecSpiralUp;
		VectorVectors( vecDelta, vecSpiralRight, vecSpiralUp );

		spiralSeg.m_vPos = spiralSeg.m_vPos + ( vecSpiralRight * TableCos( flTheta ) + vecSpiralUp * TableSin( flTheta ) ) * flRadius;
		spiralDraw.NextSeg( &spiralSeg );
	}

	spiralDraw.End();

	pRenderContext->Bind( m_GlowMaterial[m_nMaterialSet], this );

	int nGlows = MAX( 3, RoundFloatToInt( flLength / cl_gluon_glow_point_per_distance.GetFloat() ) + 1 );
	for ( int i = 0; i < nGlows; i++ )
	{
		float t = (float)i / (float)nGlows;
		Vector vecPos = GluonBeamPoint( m_vecStart, m_vecControl, m_vecEnd, t );
		AddGlobalNoise( vecDir, vecRight, vecUp, flLength, t, vecPos );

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

void C_Weapon_Gluon::ResetGluonAmmo( void )
{
}

void C_Weapon_Gluon::TakeGluonAmmo( void )
{
}

void C_Weapon_Gluon::CancelPrimaryAttack_DLL( void )
{
}

void C_Weapon_Gluon::FireGluonBeam_DLL( C_BlackMesaPlayer *pPlayer )
{
}

// The beam end wanders around the aim point until it hits something.
void C_Weapon_Gluon::WeaponPerformGluonTrace_DLL( Vector &vecForward, Vector &vecRight, Vector &vecUp )
{
	if ( m_bHitSomething )
		return;

	const Vector &vecSpread = GetBulletSpread( WEAPON_ATTACK_PRIMARY );
	float flFrameTime = gpGlobals->frametime;
	float flNoiseX = m_EndNoiseX.Sample( flFrameTime );
	float flNoiseY = m_EndNoiseY.Sample( flFrameTime );
	vecForward = vecForward + vecRight * vecSpread.x * flNoiseX + vecUp * vecSpread.y * flNoiseY;
}

void C_Weapon_Gluon::KillEffect( CNewParticleEffect **ppEffect )
{
	if ( ppEffect && *ppEffect )
	{
		( *ppEffect )->StopEmission( false, true );
		*ppEffect = NULL;
	}
}

void C_Weapon_Gluon::CreateBeamEndEffect( C_BaseAnimating *pEntity, int iAttachment, const Vector &vecStart, const Vector &vecEnd )
{
	m_hBeamEnd = CreateGluonEffect( pEntity->ParticleProp(), "gluon_beam_end", PATTACH_ABSORIGIN );
}

void C_Weapon_Gluon::DispatchGluonEffect( const char *pszName, ParticleAttachment_t iAttachType, C_BaseEntity *pEntity, int iAttachment )
{
	CUtlString strName = IsLocalPlayerEntity( ToBasePlayer( GetOwner() ) ) ? CUtlString( pszName ) + ( m_bSuperchargeEffects ? "_supercharge" : "" ) : CUtlString( pszName ) + "_thirdperson";
	DispatchParticleEffect( strName.Get(), iAttachType, pEntity, iAttachment );
}

void C_Weapon_Gluon::StartupEffects( C_BaseAnimating *pEntity, int iAttachment, const Vector &vecStart )
{
	m_bSuperchargeEffects = m_bIsChargedByRadiation;
	DispatchGluonEffect( "gluon_beam_burst", PATTACH_POINT_FOLLOW, pEntity, iAttachment );
	DispatchGluonEffect( "gluon_beam_burst_glow", PATTACH_POINT_FOLLOW, pEntity, iAttachment );
	DispatchGluonEffect( "gluon_beam_startup_glow", PATTACH_POINT_FOLLOW, pEntity, iAttachment );
	DispatchGluonEffect( "gluon_beam_startup_glow_bits", PATTACH_POINT_FOLLOW, pEntity, iAttachment );
	DispatchGluonEffect( "gluon_beam_startup_sparkle", PATTACH_POINT_FOLLOW, pEntity, iAttachment );
	DispatchGluonEffect( "gluon_beam_magic_flies", PATTACH_POINT_FOLLOW, pEntity, iAttachment );
}

CNewParticleEffect *C_Weapon_Gluon::CreateGluonEffect( CParticleProperty *pParticleProp, const char *pszName, ParticleAttachment_t iAttachType )
{
	CUtlString strName = IsLocalPlayerEntity( ToBasePlayer( GetOwner() ) ) ? CUtlString( pszName ) + ( m_bSuperchargeEffects ? "_supercharge" : "" ) : CUtlString( pszName ) + "_thirdperson";
	const char *pszFullName = strName.Get();
	return pParticleProp->Create( pszFullName, iAttachType, 0 );
}

void C_Weapon_Gluon::StopGluonEffect( CParticleProperty *pParticleProp, const char *pszName )
{
	CUtlString strName = IsLocalPlayerEntity( ToBasePlayer( GetOwner() ) ) ? CUtlString( pszName ) + ( m_bSuperchargeEffects ? "_supercharge" : "" ) : CUtlString( pszName ) + "_thirdperson";
	pParticleProp->StopParticlesNamed( strName.Get() );
}

void C_Weapon_Gluon::StopGluonEffects( C_BaseEntity *pEntity )
{
	CParticleProperty *pParticleProp = pEntity->ParticleProp();
	StopGluonEffect( pParticleProp, "gluon_beam_burst" );
	StopGluonEffect( pParticleProp, "gluon_beam_burst_glow" );
	StopGluonEffect( pParticleProp, "gluon_beam_end" );
	StopGluonEffect( pParticleProp, "gluon_beam_startup_glow" );
	StopGluonEffect( pParticleProp, "gluon_beam_startup_glow_bits" );
	StopGluonEffect( pParticleProp, "gluon_beam_startup_sparkle" );
	StopGluonEffect( pParticleProp, "gluon_beam_magic_flies" );
	m_hBeamEnd = NULL;
}

void C_Weapon_Gluon::ClientThink( void )
{
	C_BaseAnimating *pEntity;
	int iAttachment;
	if ( C_BasePlayer::IsLocalPlayer( GetOwner() ) && !input->CAM_IsThirdPerson() && GetBlackMesaViewModel( 0 ) )
	{
		pEntity = GetBlackMesaViewModel( 0 );
		// Attachment names the models must have: "Fire01" on the view model, "muzzle" on the world model
		iAttachment = pEntity->LookupAttachment( "Fire01" );
	}
	else
	{
		pEntity = this;
		iAttachment = pEntity->LookupAttachment( "muzzle" );
	}

	C_BlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer || IsFireState( GLUON_FIRE_OFF ) )
	{
		StopGluonEffects( pEntity );
		if ( m_pDecalTrail1 && m_pDecalTrail2 )
		{
			m_pDecalTrail1->Break();
			m_pDecalTrail2->Break();
		}
		m_BeamFx.Deactivate();
		return;
	}

	trace_t tr;
	WeaponPerformGluonTrace( pPlayer, tr );

	Vector vecStart;
	QAngle angStart;
	pEntity->GetAttachment( iAttachment, vecStart, angStart );

	Vector vecDir = ( tr.endpos - vecStart ).Normalized();
	vecStart += vecDir;

	Vector vecControl = vecStart + ( tr.endpos - vecStart ) * 0.5f;
	float flFrameTime = gpGlobals->frametime;
	float flNoiseX = m_MiddleNoiseX.Sample( flFrameTime );
	float flNoiseY = m_MiddleNoiseY.Sample( flFrameTime );
	QAngle angAim;
	pPlayer->GetAimAngles( angAim );
	Vector vecRight, vecUp;
	AngleVectors( angAim, NULL, &vecRight, &vecUp );
	float flAmplitudeX = cl_gluon_noise_middle_amplitude.GetFloat();
	VectorMA( vecControl, flNoiseX * flAmplitudeX, vecRight, vecControl );
	float flAmplitudeY = cl_gluon_noise_middle_amplitude.GetFloat();
	VectorMA( vecControl, flNoiseY * flAmplitudeY, vecUp, vecControl );

	if ( m_bFiringStateChanged )
	{
		switch ( m_iFiringState )
		{
		case GLUON_FIRE_STARTUP:
			StartupEffects( pEntity, iAttachment, vecStart );
			break;
		// The end effect is kept in m_hBeamEnd and follows the hit point below; without it there is no light either
		case GLUON_FIRE_CHARGING:
			CreateBeamEndEffect( pEntity, iAttachment, vecStart, tr.endpos );
			break;
		}

		m_bFiringStateChanged = false;
		m_iLastFiringState = m_iFiringState;
	}

	if ( m_hBeamEnd )
	{
		m_hBeamEnd->SetControlPoint( 0, tr.endpos );

		if ( cl_gluon_awesome_dlight.GetBool() )
		{
			Vector vecLight = tr.endpos;
			vecLight += tr.plane.normal * 8.0f;
			newCodeLight_Point_t *pLight = g_NewRenderer.CreateCodePointLight( 1 );
			if ( pLight )
			{
				pLight->m_bActive = true;
				pLight->m_nUnknown34[1] = 0;
				CodeLightSetOrigin( pLight, vecLight );
				pLight->m_vecColor.x = GammaToLinearFullRange( m_LightColor.r() / 255.0f );
				pLight->m_vecColor.y = GammaToLinearFullRange( m_LightColor.g() / 255.0f );
				pLight->m_vecColor.z = GammaToLinearFullRange( m_LightColor.b() / 255.0f );
				pLight->m_flMaxDist = m_flLightIntensity;
				CodeLightStyle( pLight ) = m_nLightStyle;
				pLight->m_flRange = 256.0f;
				CodeLightDieTime( pLight ) = gpGlobals->curtime + 0.1f;	// renewed every frame
				g_NewRenderer.AddCodeLight( pLight );
			}
		}
	}

	if ( m_pDecalTrail1 && m_pDecalTrail2 )
	{
		m_pDecalTrail1->AddTrace( tr );
		m_pDecalTrail2->AddTrace( tr );
	}

	m_BeamFx.Update( ToBasePlayer( GetOwner() ), vecStart, vecControl, tr.endpos );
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

	C_BasePlayer *pLocal = GetLocalOrObservedPlayer();
	if ( pOwner == pLocal && pLocal->InFirstPersonView() )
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

C_Weapon_Gluon::C_Weapon_Gluon()
{
	m_iFiringState = GLUON_FIRE_OFF;
	m_iLastFiringState = GLUON_FIRE_OFF;
	m_flStartFireTime = 0.0f;
	m_bHitSomething = false;
	m_bIsChargedByRadiation = false;
	m_bSuperchargeEffects = false;
	m_hSuperchargeArc1 = NULL;
	m_hSuperchargeArc2 = NULL;
	m_hSuperchargeArc3 = NULL;
	m_flNextDamageTime = 0.0f;

	float flEndFrequency = cl_gluon_noise_end_frequency.GetFloat();
	m_EndNoiseX.Init( flEndFrequency, 1.0f, 0 );
	m_EndNoiseY.Init( flEndFrequency, 1.0f, 0xdeadbeef );
	float flMiddleFrequency = cl_gluon_noise_middle_frequency.GetFloat();
	m_MiddleNoiseX.Init( flMiddleFrequency, 1.0f, 0xfc703786 );
	m_MiddleNoiseY.Init( flMiddleFrequency, 1.0f, 0x270ddf90 );

	m_pDecalTrail1 = new CDecalTrail;
	m_pDecalTrail2 = new CDecalTrail;

	g_NewRenderer.GetLightPreset( "GluonRay", (color32 *)&m_LightColor, &m_flLightIntensity, &m_nLightStyle );

	m_hBeamEnd = NULL;
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the road flare prop: smoke and fire particles at the fuse, a burning
//			sound loop and a code light that follows the flare. The smoke only shows under water. Light color
//			and brightness come from the preset "Flare" in cfg/dynlightscript.txt; the range is 96 units.
//
//=============================================================================//

#include "cbase.h"
#include "c_physicsprop.h"
#include "particles_new.h"
#include "soundenvelope.h"
#include "c_pixel_visibility.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_Prop_Flare : public C_PhysicsProp
{
public:
	DECLARE_CLASS( C_Prop_Flare, C_PhysicsProp );
	DECLARE_CLIENTCLASS();

	C_Prop_Flare();
	virtual ~C_Prop_Flare();

	virtual void ClientThink();
	virtual void OnDataChanged( DataUpdateType_t updateType );

private:
	void StartBurnSound();
#ifdef _MSC_VER
	FORCEINLINE void StartFlare();
	void UpdateSmoke();
	void UpdateSmokeEffect( const Vector &vecOrigin, const QAngle &angAngles );
	void UpdateLight( const Vector &vecOrigin, const QAngle &angAngles );
	void UpdateFire( const Vector &vecOrigin, const QAngle &angAngles );

	FORCEINLINE void StopSmoke()
#else
	inline void StartFlare();

	void StopSmoke()
#endif
	{
		if ( m_pSmokeEffect )
		{
			m_pSmokeEffect->StopEmission();
			m_pSmokeEffect->SetControlPointEntity( 0, NULL );
			m_pSmokeEffect = NULL;
		}
	}

#ifdef _MSC_VER
	FORCEINLINE void StopFlare()
#else
	void StopFlare()
#endif
	{
		StopSmoke();

		if ( m_pFireEffect )
		{
			m_pFireEffect->StopEmission();
			m_pFireEffect->SetControlPointEntity( 0, NULL );
			m_pFireEffect->SetControlPointEntity( 1, NULL );
			m_pFireEffect = NULL;
		}

		if ( m_pBurnSound )
		{
			CSoundEnvelopeController::GetController().SoundDestroy( m_pBurnSound );
			m_pBurnSound = NULL;
		}

		if ( m_pLight )
		{
			g_NewRenderer.RemoveCodeLight( m_pLight );
			g_NewRenderer.FreeCodePointLight( m_pLight );
			m_pLight = NULL;
		}
	}

	bool					m_bUnderwater;
	bool					m_bActive;
	int						m_iFuseAttachment;
	CNewParticleEffect		*m_pSmokeEffect;
	CNewParticleEffect		*m_pFireEffect;
	CSoundPatch				*m_pBurnSound;
	pixelvis_handle_t		m_queryHandle;
	newCodeLight_Point_t	*m_pLight;
	Color					m_LightColor;
	float					m_flLightIntensity;
	int						m_nLightStyle;
};

IMPLEMENT_CLIENTCLASS_DT( C_Prop_Flare, DT_Prop_Flare, CProp_Flare )
	RecvPropBool( RECVINFO( m_bUnderwater ) ),
	RecvPropBool( RECVINFO( m_bActive ) ),
END_RECV_TABLE()

C_Prop_Flare::C_Prop_Flare() : m_pLight( NULL )
{
	m_iFuseAttachment = -1;
	m_pFireEffect = NULL;
	m_pSmokeEffect = NULL;
	g_NewRenderer.GetLightPreset( "Flare", (color32 *)&m_LightColor, &m_flLightIntensity, &m_nLightStyle );
}

C_Prop_Flare::~C_Prop_Flare()
{
	StopFlare();
}

#ifdef _MSC_VER
void C_Prop_Flare::UpdateSmoke()
{
	if ( m_bUnderwater )
	{
		if ( !m_pSmokeEffect )
		{
			m_pSmokeEffect = ParticleProp()->Create( "prop_flare_smoke", PATTACH_CUSTOMORIGIN, 0 );
		}
	}
	else
	{
		StopSmoke();
	}
}

void C_Prop_Flare::UpdateLight( const Vector &vecOrigin, const QAngle &angAngles )
{
	if ( !m_pLight )
	{
		m_pLight = g_NewRenderer.CreateCodePointLight( 1 );
		if ( m_pLight )
		{
			m_pLight->m_bActive = true;
			m_pLight->m_nUnknown34[1] = 2;
			m_pLight->m_flRange = 96.0f;
			m_pLight->m_vecColor.x = GammaToLinearFullRange( m_LightColor.r() / 255.0f );
			m_pLight->m_vecColor.y = GammaToLinearFullRange( m_LightColor.g() / 255.0f );
			m_pLight->m_vecColor.z = GammaToLinearFullRange( m_LightColor.b() / 255.0f );
			m_pLight->m_flMaxDist = m_flLightIntensity;
			CodeLightStyle( m_pLight ) = m_nLightStyle;
			g_NewRenderer.AddCodeLight( m_pLight );
		}
	}

	if ( m_pLight )
	{
		CodeLightSetOrigin( m_pLight, vecOrigin );
	}
}

void C_Prop_Flare::UpdateFire( const Vector &vecOrigin, const QAngle &angAngles )
{
	if ( m_pFireEffect )
	{
		Vector vecForward, vecRight, vecUp;
		AngleVectors( angAngles, &vecForward, &vecRight, &vecUp );
		m_pFireEffect->SetControlPoint( 0, vecOrigin );
		m_pFireEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );

		if ( m_pFireEffect->m_pDef && m_pFireEffect->m_pDef->ReadsControlPoint( 1 ) )
		{
			pixelvis_queryparams_t params;
			params.Init( vecOrigin, 4.0f, 1.0f, 0.0625f );
			float flVisible = PixelVisibility_FractionVisible( params, &m_queryHandle );
			m_pFireEffect->SetControlPoint( 1, Vector( flVisible, flVisible, flVisible ) );
		}
	}
}

void C_Prop_Flare::UpdateSmokeEffect( const Vector &vecOrigin, const QAngle &angAngles )
{
	if ( !m_bUnderwater )
	{
		StopSmoke();
	}
	else if ( m_pSmokeEffect )
	{
		Vector vecForward, vecRight, vecUp;
		AngleVectors( angAngles, &vecForward, &vecRight, &vecUp );
		m_pSmokeEffect->SetControlPoint( 0, vecOrigin );
		m_pSmokeEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
	}
}

void C_Prop_Flare::ClientThink()
{
	Vector vecOrigin;
	QAngle angAngles;
	if ( m_iFuseAttachment == -1 || !GetAttachment( m_iFuseAttachment, vecOrigin, angAngles ) )
	{
		vecOrigin = GetAbsOrigin();
		angAngles = GetAbsAngles();
	}

	UpdateSmokeEffect( vecOrigin, angAngles );
	UpdateFire( vecOrigin, angAngles );
	UpdateLight( vecOrigin, angAngles );
}
#else
void C_Prop_Flare::ClientThink()
{
	Vector vecOrigin;
	QAngle angAngles;
	if ( m_iFuseAttachment == -1 || !GetAttachment( m_iFuseAttachment, vecOrigin, angAngles ) )
	{
		vecOrigin = GetAbsOrigin();
		angAngles = GetAbsAngles();
	}

	if ( !m_bUnderwater )
	{
		StopSmoke();
	}
	else if ( m_pSmokeEffect )
	{
		Vector vecForward, vecRight, vecUp;
		AngleVectors( angAngles, &vecForward, &vecRight, &vecUp );
		m_pSmokeEffect->SetControlPoint( 0, vecOrigin );
		m_pSmokeEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
	}

	if ( m_pFireEffect )
	{
		Vector vecForward, vecRight, vecUp;
		AngleVectors( angAngles, &vecForward, &vecRight, &vecUp );
		m_pFireEffect->SetControlPoint( 0, vecOrigin );
		m_pFireEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );

		if ( m_pFireEffect->m_pDef && m_pFireEffect->m_pDef->ReadsControlPoint( 1 ) )
		{
			pixelvis_queryparams_t params;
			params.Init( vecOrigin, 4.0f, 1.0f, 0.0625f );
			float flVisible = PixelVisibility_FractionVisible( params, &m_queryHandle );
			m_pFireEffect->SetControlPoint( 1, Vector( flVisible, flVisible, flVisible ) );
		}
	}

	if ( !m_pLight )
	{
		m_pLight = g_NewRenderer.CreateCodePointLight( 1 );
		if ( m_pLight )
		{
			m_pLight->m_bActive = true;
			m_pLight->m_nUnknown34[1] = 2;
			m_pLight->m_flRange = 96.0f;
			m_pLight->m_vecColor.x = GammaToLinearFullRange( m_LightColor.r() / 255.0f );
			m_pLight->m_vecColor.y = GammaToLinearFullRange( m_LightColor.g() / 255.0f );
			m_pLight->m_vecColor.z = GammaToLinearFullRange( m_LightColor.b() / 255.0f );
			m_pLight->m_flMaxDist = m_flLightIntensity;
			CodeLightStyle( m_pLight ) = m_nLightStyle;
			g_NewRenderer.AddCodeLight( m_pLight );
		}
	}

	if ( m_pLight )
	{
		CodeLightSetOrigin( m_pLight, vecOrigin );
	}
}
#endif

void C_Prop_Flare::StartBurnSound()
{
	if ( m_pBurnSound )
		return;

	CSoundParameters params;
	if ( !GetParametersForSound( "prop_flare.Burn", params, NULL ) )
		return;

	CLocalPlayerFilter filter;
	m_pBurnSound = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), EmitSound_t( params ) );
	if ( m_pBurnSound )
	{
		CSoundEnvelopeController::GetController().SoundSetCloseCaptionDuration( m_pBurnSound, -1.0f );
		CSoundEnvelopeController::GetController().Play( m_pBurnSound, params.volume, params.pitch );
	}
}

#ifdef _MSC_VER
FORCEINLINE void C_Prop_Flare::StartFlare()
{
	UpdateSmoke();

	if ( !m_pFireEffect )
	{
		m_pFireEffect = ParticleProp()->Create( "prop_flare_fire", PATTACH_CUSTOMORIGIN, 0 );
	}

	StartBurnSound();
	SetNextClientThink( CLIENT_THINK_ALWAYS );
}
#endif

void C_Prop_Flare::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		m_iFuseAttachment = LookupAttachment( "fuse" );
	}

	if ( m_bActive )
	{
		StartFlare();
		return;
	}

	StopFlare();
	SetNextClientThink( CLIENT_THINK_NEVER );
}

#ifndef _MSC_VER
inline void C_Prop_Flare::StartFlare()
{
	if ( !m_bUnderwater )
	{
		StopSmoke();
	}
	else if ( !m_pSmokeEffect )
	{
		m_pSmokeEffect = ParticleProp()->Create( "prop_flare_smoke", PATTACH_CUSTOMORIGIN, 0 );
	}

	if ( !m_pFireEffect )
	{
		m_pFireEffect = ParticleProp()->Create( "prop_flare_fire", PATTACH_CUSTOMORIGIN, 0 );
	}

	StartBurnSound();
	SetNextClientThink( CLIENT_THINK_ALWAYS );
}
#endif

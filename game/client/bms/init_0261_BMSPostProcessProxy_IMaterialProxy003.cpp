//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxy BMSPostProcessProxy: feeds the client mode's chromatic aberration and geiger noise
//			parameters to the post-process material (dev/bms_postprocess). No parameters. The material must
//			have every variable that Init looks up, or the proxy fails.
//			mat_chromatic_damage_enable and mat_geiger_noise_enable switch the two halves.
//
//=============================================================================//

#include "cbase.h"
#include "iclientmode.h"
#include "materialsystem/imaterialproxy.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "clientmode_bmsnormal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar mat_chromatic_damage_enable;
extern ConVar mat_geiger_noise_enable;

class CBMSPostProcessProxy : public IMaterialProxy
{
public:
	CBMSPostProcessProxy()
	{
		m_pChromaticEnable = m_pChromaticCubicDistortion = m_pChromaticLensDistortion = m_pChromaticStrength = NULL;
		m_pNoiseEnable = m_pNoiseStrength = m_pNoiseLuminanceWeight = NULL;
	}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( void *pC_BaseEntity );
	virtual void Release( void ) { delete this; }
	virtual IMaterial *GetMaterial();

private:
	IMaterialVar	*m_pChromaticEnable;
	IMaterialVar	*m_pChromaticCubicDistortion;
	IMaterialVar	*m_pChromaticLensDistortion;
	IMaterialVar	*m_pChromaticStrength;
	IMaterialVar	*m_pNoiseEnable;
	IMaterialVar	*m_pNoiseStrength;
	IMaterialVar	*m_pNoiseLuminanceWeight;
};

bool CBMSPostProcessProxy::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	bool bFound = false;

#ifdef PLATFORM_64BITS
	m_pChromaticEnable = pMaterial->FindVar( "$CHROMATIC_ENABLE", &bFound, false );
	if ( bFound )
	{
		m_pChromaticCubicDistortion = pMaterial->FindVar( "$CHROMATIC_CUBIC_DISTORTION", &bFound, false );
		if ( bFound )
		{
			m_pChromaticLensDistortion = pMaterial->FindVar( "$CHROMATIC_LENS_DISTORTION", &bFound, false );
			if ( bFound )
			{
				m_pChromaticStrength = pMaterial->FindVar( "$CHROMATIC_STRENGTH", &bFound, false );
				if ( bFound )
				{
					m_pNoiseEnable = pMaterial->FindVar( "$NOISE_ENABLE", &bFound, false );
					if ( bFound )
					{
						m_pNoiseStrength = pMaterial->FindVar( "$NOISE_STRENGTH", &bFound, false );
						if ( bFound )
						{
							m_pNoiseLuminanceWeight = pMaterial->FindVar( "$NOISE_LUMINANCE_WEIGHT", &bFound, false );
						}
					}
				}
			}
		}
	}
#else
	m_pChromaticCubicDistortion = pMaterial->FindVar( "$CHROMATIC_CUBIC_DISTORTION", &bFound, false );
	if ( bFound )
		m_pChromaticLensDistortion = pMaterial->FindVar( "$CHROMATIC_LENS_DISTORTION", &bFound, false );
	if ( bFound )
		m_pChromaticStrength = pMaterial->FindVar( "$CHROMATIC_STRENGTH", &bFound, false );
	if ( bFound )
		m_pNoiseEnable = pMaterial->FindVar( "$NOISE_ENABLE", &bFound, false );
	if ( bFound )
		m_pNoiseStrength = pMaterial->FindVar( "$NOISE_STRENGTH", &bFound, false );
	if ( bFound )
		m_pNoiseLuminanceWeight = pMaterial->FindVar( "$NOISE_LUMINANCE_WEIGHT", &bFound, false );
#endif

	return bFound;
}

IMaterial *CBMSPostProcessProxy::GetMaterial()
{
	if ( m_pChromaticCubicDistortion )
		return m_pChromaticCubicDistortion->GetOwningMaterial();

	return NULL;
}

#line 101
void CBMSPostProcessProxy::OnBind( void *pC_BaseEntity )
{
	ClientModeBlackMesaNormal *pMode = GetClientModeBlackMesaNormal();

	if ( m_pChromaticEnable )
	{
		m_pChromaticEnable->SetFloatValue( (unsigned int)mat_chromatic_damage_enable.GetBool() );
	}

	if ( m_pChromaticCubicDistortion )
	{
		m_pChromaticCubicDistortion->SetFloatValue( pMode ? pMode->GetPostProcessValue( BMS_POSTPROCESS_DAMAGE_SHIFT_X ) : 0.0f );
	}

	if ( m_pChromaticLensDistortion )
	{
		m_pChromaticLensDistortion->SetFloatValue( pMode ? pMode->GetPostProcessValue( BMS_POSTPROCESS_DAMAGE_SHIFT_Y ) : 0.0f );
	}

	if ( m_pChromaticStrength )
	{
		m_pChromaticStrength->SetFloatValue( pMode ? pMode->GetPostProcessValue( BMS_POSTPROCESS_DAMAGE_FLASH ) : 0.0f );
	}

	if ( m_pNoiseEnable )
	{
		m_pNoiseEnable->SetFloatValue( (unsigned int)mat_geiger_noise_enable.GetBool() );
	}

	if ( m_pNoiseStrength )
	{
		m_pNoiseStrength->SetFloatValue( pMode ? pMode->GetPostProcessValue( BMS_POSTPROCESS_GEIGER_NOISE ) : 0.0f );
	}

	if ( m_pNoiseLuminanceWeight )
	{
		m_pNoiseLuminanceWeight->SetFloatValue( pMode ? pMode->GetPostProcessValue( BMS_POSTPROCESS_GEIGER_GRAIN ) : 0.0f );
	}
}

#line 141
EXPOSE_INTERFACE( CBMSPostProcessProxy, IMaterialProxy, "BMSPostProcessProxy" IMATERIAL_PROXY_INTERFACE_VERSION );

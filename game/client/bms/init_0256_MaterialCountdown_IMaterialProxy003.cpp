//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxy: shows one digit of the map's material countdown by swapping
//			$basetexture for "<$materialstr><digit>". "$factor" is how many seconds one step of this digit
//			lasts: 1 for seconds, 10 for tens of seconds. Every digit runs from 0 to 9, so 90 seconds can be
//			shown as 90 but not as 1:30.
//
//=============================================================================//

#include "cbase.h"
#include "materialsystem/imaterialproxy.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "c_material_countdown.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CProxyMaterialCountdown : public IMaterialProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( void *pC_BaseEntity );
	virtual void Release( void ) { delete this; }
	virtual IMaterial *GetMaterial() { return m_pMaterial; }

private:
	IMaterial		*m_pMaterial;
	IMaterialVar	*m_pBaseTextureVar;
	float			m_flFactor;
	int				m_nLastDigit;
	char			m_szMaterialStr[256];
};

bool CProxyMaterialCountdown::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	bool bFound;
	m_pBaseTextureVar = pMaterial->FindVar( "$basetexture", &bFound, false );
	if ( !bFound )
		return false;

	m_flFactor = pKeyValues->GetFloat( "$factor", 0.0f );
	if ( m_flFactor == 0.0f )
		return false;

	const char *pszMaterialStr = pKeyValues->GetString( "$materialstr", "" );
	if ( !pszMaterialStr )
		return false;

	V_snprintf( m_szMaterialStr, sizeof( m_szMaterialStr ), "%s", pszMaterialStr );
	// Starts as if 0 was already shown, so the material's own $basetexture should be the 0.
	m_nLastDigit = 0;
	m_pMaterial = pMaterial;
	return !IsErrorMaterial( pMaterial );
}

void CProxyMaterialCountdown::OnBind( void *pC_BaseEntity )
{
	// Trap: a material with this proxy crashes the game in a map without an env_material_timer.
	if ( !m_pBaseTextureVar )
		return;

	C_MaterialCountdown *pCountdown = GetMaterialCountdown();
	if ( !m_pBaseTextureVar )
		return;

	float flTime;
	if ( pCountdown->m_bStarted )
	{
		flTime = MAX( 0.0f, pCountdown->m_flEndTime - gpGlobals->curtime );
	}
	else
	{
		flTime = pCountdown->m_fLength;
	}
	flTime = MAX( 0.0f, flTime );

#ifdef _MSC_VER
	int nDigit = (int)fmodf( flTime / m_flFactor, 10.0f );
#else
	int nDigit = (int)fmod( flTime / m_flFactor, 10.0 );
#endif
	if ( nDigit == m_nLastDigit )
		return;

	m_nLastDigit = nDigit;

	char szTexture[256];
	V_snprintf( szTexture, sizeof( szTexture ), "%s%i", m_szMaterialStr, nDigit );
	ITexture *pTexture = materials->FindTexture( szTexture, TEXTURE_GROUP_OTHER, false );
	if ( !pTexture || pTexture->IsError() )
		return;

	if ( m_pBaseTextureVar->GetTextureValue() != pTexture )
	{
		m_pBaseTextureVar->SetTextureValue( pTexture );
	}
}

EXPOSE_INTERFACE( CProxyMaterialCountdown, IMaterialProxy, "MaterialCountdown" IMATERIAL_PROXY_INTERFACE_VERSION );

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxy: shows one digit of the map's material countdown by swapping
//			$basetexture for "<$materialstr><digit>".
//
//=============================================================================//

#include "cbase.h"
#include "materialsystem/imaterialproxy.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_MaterialCountdown : public C_BaseEntity
{
public:
	bool	m_bActive;
	bool	m_bStarted;
	float	m_flEndTime;
	float	m_fLength;
};

C_MaterialCountdown *GetMaterialCountdown();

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
	m_pMaterial = pMaterial;
	m_nLastDigit = 0;
	return !pMaterial->IsErrorMaterial();
}

void CProxyMaterialCountdown::OnBind( void *pC_BaseEntity )
{
	if ( !m_pBaseTextureVar )
		return;

	C_MaterialCountdown *pCountdown = GetMaterialCountdown();
	if ( !m_pBaseTextureVar )
		return;

	float flTime;
	if ( pCountdown->m_bStarted )
	{
		flTime = MAX( pCountdown->m_flEndTime - gpGlobals->curtime, 0.0f );
	}
	else
	{
		flTime = pCountdown->m_fLength;
	}
	flTime = MAX( flTime, 0.0f );

	int nDigit = (int)fmod( flTime / m_flFactor, 10.0 );
	if ( m_nLastDigit == nDigit )
		return;

	m_nLastDigit = nDigit;

	char szTexture[256];
	V_snprintf( szTexture, sizeof( szTexture ), "%s%i", m_szMaterialStr, nDigit );
	ITexture *pTexture = materials->FindTexture( szTexture, TEXTURE_GROUP_OTHER, false );
	if ( !pTexture || pTexture->IsError() )
		return;

	if ( pTexture != m_pBaseTextureVar->GetTextureValue() )
	{
		m_pBaseTextureVar->SetTextureValue( pTexture );
	}
}

EXPOSE_INTERFACE( CProxyMaterialCountdown, IMaterialProxy, "MaterialCountdown" IMATERIAL_PROXY_INTERFACE_VERSION );

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxies AnimCycle and AnimCycleBias: blend a value over the current animation.
//			The result starts at srcVar2 and ends at srcVar1.
//			Parameters: srcVar1, srcVar2, resultVar, offset (cycle at which srcVar1 is reached, default 1)
//			and, for AnimCycleBias only, bias (default 0.6; 0.5 = straight line, higher = stays near srcVar2 longer).
//			On anything that is not animated the result is 0.
//
//=============================================================================//

#include "cbase.h"
#include "functionproxy.h"
#include "materialsystem/imaterialvar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CProxyAnimationCycle : public CFunctionProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( void *pC_BaseEntity );

protected:
	virtual float GetCycleFraction( const float &flCycle );
	void SetResultLerp( const float &flLerp );

	float m_flOffset;
};

class CProxyAnimationCycleBias : public CProxyAnimationCycle
{
	typedef CProxyAnimationCycle BaseClass;
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );

protected:
	virtual float GetCycleFraction( const float &flCycle );

	float m_flBias;
};

EXPOSE_INTERFACE( CProxyAnimationCycle, IMaterialProxy, "AnimCycle" IMATERIAL_PROXY_INTERFACE_VERSION );
EXPOSE_INTERFACE( CProxyAnimationCycleBias, IMaterialProxy, "AnimCycleBias" IMATERIAL_PROXY_INTERFACE_VERSION );

#ifndef _MSC_VER
inline
#endif
void CProxyAnimationCycle::SetResultLerp( const float &flLerp )
{
	if ( m_pResult->GetType() == MATERIAL_VAR_TYPE_VECTOR )
	{
		if ( m_ResultVecComp >= 0 )
		{
			m_pResult->SetVecComponentValue( Lerp( flLerp, m_pSrc1->GetVecValue()[m_ResultVecComp], m_pSrc2->GetVecValue()[m_ResultVecComp] ), m_ResultVecComp );
		}
		else
		{
			float result[4];
			int vecSize = m_pResult->VectorSize();
			for ( int i = 0; i < vecSize; ++i )
			{
				result[i] = Lerp( flLerp, m_pSrc1->GetVecValue()[i], m_pSrc2->GetVecValue()[i] );
			}
			m_pResult->SetVecValue( result, vecSize );
		}
	}
	else
	{
		m_pResult->SetFloatValue( Lerp( flLerp, m_pSrc1->GetFloatValue(), m_pSrc2->GetFloatValue() ) );
	}
}

void CProxyAnimationCycle::OnBind( void *pC_BaseEntity )
{
	C_BaseAnimating *pAnimating = dynamic_cast< C_BaseAnimating * >( BindArgToEntity( pC_BaseEntity ) );
	if ( !pAnimating )
	{
		SetFloatResult( 0.0f );
		return;
	}

#ifdef _MSC_VER
	float flCycle = pAnimating->GetCycle();
	float flLerp = GetCycleFraction( flCycle );
	SetResultLerp( flLerp );
#else
	SetResultLerp( GetCycleFraction( pAnimating->GetCycle() ) );
#endif
}

float CProxyAnimationCycleBias::GetCycleFraction( const float &flCycle )
{
	return Bias( RemapValClamped( flCycle, 0.0f, m_flOffset, 1.0f, 0.0f ), m_flBias );
}

float CProxyAnimationCycle::GetCycleFraction( const float &flCycle )
{
	return RemapValClamped( flCycle, 0.0f, m_flOffset, 1.0f, 0.0f );
}

bool CProxyAnimationCycle::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	m_flOffset = pKeyValues->GetFloat( "offset", 1.0f );
	return CFunctionProxy::Init( pMaterial, pKeyValues );
}

bool CProxyAnimationCycleBias::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	m_flBias = pKeyValues->GetFloat( "bias", 0.6f );
	return BaseClass::Init( pMaterial, pKeyValues );
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxy CrossbowCameraProxy: blends $envmaptint and $selfillumtint of the scope lens while
//			the player goes in and out of ironsights. The material must have both.
//			Parameters, each "r g b": envZoom and envDefault for $envmaptint, fullbrightZoom and
//			fullbrightDefault for $selfillumtint. Zoom = in ironsights.
//
//=============================================================================//

#include "cbase.h"
#include "materialsystem/imaterialproxy.h"
#include "materialsystem/imaterialvar.h"
#include "toolframework_client.h"
#include "bms_weapon_base.h"
#include "c_bms_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CCrossbowCameraMaterialProxy : public IMaterialProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( void *pC_BaseEntity );
	virtual void Release( void ) { delete this; }
	virtual IMaterial *GetMaterial( void );

private:
	IMaterialVar *m_pEnvmapTint;
	IMaterialVar *m_pSelfIllumTint;
	Vector m_vecFullbrightZoom;
	Vector m_vecFullbrightDefault;
	Vector m_vecEnvZoom;
	Vector m_vecEnvDefault;
};

IMaterial *CCrossbowCameraMaterialProxy::GetMaterial( void )
{
	if ( !m_pEnvmapTint || !m_pSelfIllumTint )
		return NULL;

	return m_pEnvmapTint->GetOwningMaterial();
}

bool CCrossbowCameraMaterialProxy::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	m_pEnvmapTint = pMaterial->FindVar( "$envmaptint", NULL );
	m_pSelfIllumTint = pMaterial->FindVar( "$selfillumtint", NULL );

	UTIL_StringToVector( m_vecEnvZoom.Base(), pKeyValues->GetString( "envZoom" ) );
	UTIL_StringToVector( m_vecEnvDefault.Base(), pKeyValues->GetString( "envDefault" ) );
	UTIL_StringToVector( m_vecFullbrightZoom.Base(), pKeyValues->GetString( "fullbrightZoom" ) );
	UTIL_StringToVector( m_vecFullbrightDefault.Base(), pKeyValues->GetString( "fullbrightDefault" ) );

	return m_pEnvmapTint && m_pSelfIllumTint;
}

void CCrossbowCameraMaterialProxy::OnBind( void *pC_BaseEntity )
{
	C_BasePlayer *pPlayer = GetLocalOrObservedPlayer();
	if ( !pPlayer )
		return;

	// Driven by the weapon the local player holds, whichever entity uses the material.
	C_BlackMesaBaseWeapon *pWeapon = ToBlackMesaPlayer( pPlayer )->GetActiveBlackMesaWeapon();
	if ( !pWeapon || !pWeapon->Has3DScope() )
		return;

	float flZoom = pWeapon->InIronsights() ? 0.0f : 1.0f;
	if ( pWeapon->InIronsightTransition() )
	{
		if ( pWeapon->InIronsights() )
		{
			flZoom = RemapValClamped( pWeapon->GetIronsightTransitionRemainingTime(), 0.0f, pWeapon->GetIronsightTransitionDuration(), 0.0f, 1.0f );
		}
		else
		{
			flZoom = RemapValClamped( pWeapon->GetIronsightTransitionRemainingTime(), 0.0f, pWeapon->GetIronsightTransitionDuration(), 1.0f, 0.0f );
		}
	}

	Vector vecTint;
	VectorLerp( m_vecEnvZoom, m_vecEnvDefault, flZoom, vecTint );
	m_pEnvmapTint->SetVecValue( vecTint.Base(), 3 );

	VectorLerp( m_vecFullbrightZoom, m_vecFullbrightDefault, flZoom, vecTint );
	m_pSelfIllumTint->SetVecValue( vecTint.Base(), 3 );
}

EXPOSE_INTERFACE( CCrossbowCameraMaterialProxy, IMaterialProxy, "CrossbowCameraProxy" IMATERIAL_PROXY_INTERFACE_VERSION );

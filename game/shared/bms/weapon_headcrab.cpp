//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Headcrab latched onto the player's head. It is coded as a weapon: "firing" is the player trying to
//			pull it off. Every try has a chance to work that grows with time, and it always works after 6 seconds.
//			"impulse 101" skips it. The client half also holds the blur overlay and its material proxy.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"
#include "npcevent.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#include "gib.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "c_world.h"
#include "proxyentity.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "rendertexture.h"
#include "view_scene.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Headcrab C_Weapon_Headcrab
#endif

class CWeapon_Headcrab : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_Headcrab, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	virtual int		GetWeaponID( void ) const;
	virtual bool	VisibleInWeaponSelection( void );
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );
	virtual bool	IsMeleeWeapon( void ) const;

	virtual void	PrimaryAttack( void )
	{
		WeaponSound( SPECIAL2 );
		// Chance is 1 in 7 in the first second, 1 in 6 in the next and so on. ACT_VM_HOLSTER is the pull-off animation.
		SendWeaponAnim( RandomInt( 0, (int)( 6.0f - clamp( gpGlobals->curtime - m_flPickupTime, 0.0f, 6.0f ) ) ) == 0 ? ACT_VM_HOLSTER : ACT_VM_PRIMARYATTACK );
#ifdef _MSC_VER
		SetNextPrimaryAttack( SequenceDuration() + gpGlobals->curtime + 0.15f, false );
#else
		SetNextPrimaryAttack( gpGlobals->curtime + 0.15f + SequenceDuration(), false );
#endif
#line 52
	}

#ifndef CLIENT_DLL
	void			HeadcrabThink( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		// Diving always gets rid of it
		if ( pPlayer->GetWaterLevel() >= WL_Eyes && GetActivity() != ACT_VM_HOLSTER )
		{
			SendWeaponAnim( ACT_VM_HOLSTER );
			SetNextPrimaryAttack( FLT_MAX, false );
			return;
		}

		if ( gpGlobals->curtime > m_flNextDamage )
		{
			WeaponSound( SPECIAL1 );

#ifndef CLIENT_DLL
			// 2 damage every 0.5 to 1.25 seconds. If the player takes none (god mode), it tries again every frame.
			if ( pPlayer->OnTakeDamage( CTakeDamageInfo( this, this, 2.0f, DMG_SLASH ) ) > 0 )
			{
				m_flNextDamage = gpGlobals->curtime + RandomFloat( 0.5f, 1.25f );
			}
#endif
		}

		pPlayer->ViewPunch( QAngle( RandomFloat( -3.0f, 3.0f ), RandomFloat( -7.5f, 7.5f ), 0 ) );
	}

	virtual void	ItemPostFrame( void )
	{
		HeadcrabThink();
		BaseClass::ItemPostFrame();
	}

	virtual void	ItemBusyFrame( void )
	{
		HeadcrabThink();
		BaseClass::ItemBusyFrame();
	}
#endif

	virtual void	OnPickedUp( CBaseCombatCharacter *pNewOwner )
	{
		BaseClass::OnPickedUp( pNewOwner );

		m_flNextDamage = gpGlobals->curtime;
		m_flNextPrimaryAttack = gpGlobals->curtime;
		m_flPickupTime = gpGlobals->curtime;
		m_hLastWeapon = pNewOwner->GetActiveWeapon();

		pNewOwner->Weapon_Switch( this );
	}

#ifndef CLIENT_DLL
#ifdef _MSC_VER
	void			SpawnHeadcrabGib( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			Vector vecForward, vecRight, vecUp;
			pPlayer->GetVectors( &vecForward, &vecRight, &vecUp );

			CreateRagGib( GetWorldModel(), pPlayer->EyePosition() + ( vecRight * 10.0f + vecUp * -10.0f ), EyeAngles(), vecForward * 4500.0f + vecUp * 4500.0f * 0.25f, 15.0f, false );
		}
	}
#endif

	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
	{
		// Event 3005 in the pull-off animation: remove this weapon, go back to the old one and throw a dead headcrab
		if ( pEvent->Event() == EVENT_WEAPON_THROW )
		{
			UTIL_Remove( this );

			CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
				if ( m_hLastWeapon.Get() )
				{
					pPlayer->Weapon_Switch( m_hLastWeapon.Get() );
				}
				else
				{
					pPlayer->SwitchToNextBestWeapon( NULL );
				}
			}

#ifdef _MSC_VER
			SpawnHeadcrabGib();
#else
			pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
				Vector vecForward, vecRight, vecUp;
				pPlayer->GetVectors( &vecForward, &vecRight, &vecUp );

				CreateRagGib( GetWorldModel(), pPlayer->EyePosition() + ( vecRight * 10.0f + vecUp * -10.0f ), EyeAngles(), vecForward * 4500.0f + vecUp * 1125.0f, 15.0f, false );
			}
#endif
		}

		BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
	}
#endif

private:
	float			m_flNextDamage;
	float			m_flPickupTime;
	CHandle< CBaseCombatWeapon > m_hLastWeapon;
};

BEGIN_DATADESC( CWeapon_Headcrab )
	DEFINE_FIELD( m_flNextDamage, FIELD_FLOAT ),
	DEFINE_FIELD( m_flPickupTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_hLastWeapon, FIELD_EHANDLE ),
END_DATADESC()

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Headcrab, DT_Weapon_Headcrab )

BEGIN_NETWORK_TABLE( CWeapon_Headcrab, DT_Weapon_Headcrab )
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Headcrab )
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_headcrab, CWeapon_Headcrab );

bool CWeapon_Headcrab::VisibleInWeaponSelection( void )
{
	return false;
}

bool CWeapon_Headcrab::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	// Refuses to be put away, so the player cannot switch weapons while wearing it
	return IsMarkedForDeletion();
}

bool CWeapon_Headcrab::IsMeleeWeapon( void ) const
{
	return true;
}

int CWeapon_Headcrab::GetWeaponID( void ) const
{
	return WEAPON_HEADCRAB;
}

#ifdef CLIENT_DLL
void DrawHeadcrabBlur( int x, int y, int w, int h )
{
	if ( g_pMaterialSystemHardwareConfig->GetDXSupportLevel() < 90 )
		return;

	if ( !C_BasePlayer::GetLocalPlayer() || !C_BasePlayer::GetLocalPlayer()->GetActiveWeapon() )
		return;

	C_Weapon_Headcrab *pHeadcrab = dynamic_cast< C_Weapon_Headcrab * >( C_BasePlayer::GetLocalPlayer()->GetActiveWeapon() );
	if ( !pHeadcrab )
		return;

	ITexture *pTexture = materials->FindTexture( "_rt_FullFrameFB", TEXTURE_GROUP_RENDER_TARGET );
	IMaterial *pMaterial = materials->FindMaterial( "dev/hc_blur", TEXTURE_GROUP_OTHER );
	if ( !pTexture || !pMaterial )
		return;

	int nWidth = pTexture->GetActualWidth();
	int nHeight = pTexture->GetActualHeight();

	int nViewportWidth, nViewportHeight, nDummy;
	CMatRenderContextPtr pRenderContext( materials );
	pRenderContext->GetViewport( nDummy, nDummy, nViewportWidth, nViewportHeight );

	if ( g_pMaterialSystemHardwareConfig->GetHDRType() != HDR_TYPE_FLOAT )
	{
		UpdateScreenEffectTexture( 0, x, y, w, h, true );
	}

	pRenderContext->DrawScreenSpaceRectangle( pMaterial, 0, 0, nWidth, nHeight, 0, 0, nViewportWidth - 1, nViewportHeight - 1,
		nViewportWidth, nViewportHeight, GetClientWorldEntity()->GetClientRenderable() );
}

class CHeadCrabBlurMaterialProxy : public CEntityMaterialProxy
{
public:
	CHeadCrabBlurMaterialProxy()
	{
		m_pMotionBlurInternal = NULL;
	}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		bool bFound = false;
		m_pMotionBlurInternal = pMaterial->FindVar( "$MotionBlurInternal", &bFound, false );
		return bFound;
	}

	virtual void OnBind( C_BaseEntity *pEntity )
	{
		if ( m_pMotionBlurInternal )
		{
			m_pMotionBlurInternal->SetVecValue( 0.3f, 0.3f, 0.3f, 0.3f );
		}
	}

	virtual IMaterial *GetMaterial()
	{
		if ( !m_pMotionBlurInternal )
			return NULL;

		return m_pMotionBlurInternal->GetOwningMaterial();
	}

private:
	IMaterialVar *m_pMotionBlurInternal;
};

EXPOSE_INTERFACE( CHeadCrabBlurMaterialProxy, IMaterialProxy, "HeadCrabBlur" IMATERIAL_PROXY_INTERFACE_VERSION );
#endif

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa view model
//
//=============================================================================//

#include "cbase.h"
#include "bms_viewmodel.h"
#include "bms_weapon_base.h"
#include "gamerules.h"
#include "datacache/imdlcache.h"
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "prediction.h"
#include "ivieweffects.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
IMPLEMENT_CLIENTCLASS( C_BlackMesaViewModel, DT_BlackMesaViewModel, CBlackMesaViewModel )
#endif
#ifndef CLIENT_DLL
IMPLEMENT_SERVERCLASS( CBlackMesaViewModel, DT_BlackMesaViewModel )
#endif

LINK_ENTITY_TO_CLASS( blackmesa_viewmodel, CBlackMesaViewModel );

#ifdef CLIENT_DLL
BEGIN_RECV_TABLE( C_BlackMesaViewModel, DT_BlackMesaViewModel )
END_RECV_TABLE()
#endif
#ifndef CLIENT_DLL
BEGIN_SEND_TABLE( CBlackMesaViewModel, DT_BlackMesaViewModel )
END_SEND_TABLE()
#endif

BEGIN_DATADESC( CBlackMesaViewModel )
	DEFINE_FIELD( m_nBody, FIELD_INTEGER ),
END_DATADESC()

#ifndef CLIENT_DLL
void CBlackMesaViewModel::CalcViewModelView( CBasePlayer *owner, const Vector &eyePosition, const QAngle &eyeAngles )
{
}
#endif

CBlackMesaViewModel::~CBlackMesaViewModel()
{
}

#ifndef CLIENT_DLL
CBlackMesaViewModel::CBlackMesaViewModel()
{
	m_nBody = 2; // FIX !!
	m_bBodygroupOverridesApplied = false;
}
#endif

CBlackMesaBaseWeapon *CBlackMesaViewModel::GetBlackMesaWeapon( void )
{
	CBaseCombatWeapon *pWeapon = BaseClass::GetOwningWeapon();
	if ( !pWeapon || !pWeapon->IsBaseCombatWeapon() )
		return NULL;

	return static_cast< CBlackMesaBaseWeapon * >( pWeapon );
}

#ifndef CLIENT_DLL
void CBlackMesaViewModel::AddBodygroupOverride( string_t iszBodygroup, int iValue )
{
	SBodygroupOverride bodygroupOverride;
	bodygroupOverride.m_iszBodygroup = AllocPooledString( STRING( iszBodygroup ) );
	bodygroupOverride.m_nValue = iValue;
	m_BodygroupOverrides.AddToTail( bodygroupOverride );

	m_bBodygroupOverridesApplied = false;
}
#endif

void CBlackMesaViewModel::SetWeaponModel( const char *pszModelname, CBaseCombatWeapon *weapon )
{
	BaseClass::SetWeaponModel( pszModelname, weapon );

#ifndef CLIENT_DLL
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() && !m_bBodygroupOverridesApplied )
	{
		m_bBodygroupOverridesApplied = true;

		MDLCACHE_CRITICAL_SECTION();

		if ( GetModelPtr() )
		{
			for ( int i = 0; i < m_BodygroupOverrides.Count(); i++ )
			{
				int iBodygroup = FindBodygroupByName( STRING( m_BodygroupOverrides[i].m_iszBodygroup ) );
				if ( iBodygroup >= 0 )
				{
					SetBodygroup( iBodygroup, m_BodygroupOverrides[i].m_nValue );
				}
			}
		}
	}
#endif
}

// Loading a save puts every bodygroup back to 0; animation events set them again
void CBlackMesaViewModel::OnRestore( void )
{
	BaseClass::OnRestore();

	m_nBody = 0;
	for ( int i = 0; i < GetNumBodyGroups(); i++ )
	{
		SetBodygroup( i, 0 );
	}
#ifndef CLIENT_DLL
	m_nBody = 2; // as in the constructor; SetBodygroup above rewrites m_nBody, so set it last
#endif
}

#ifdef CLIENT_DLL
ConVar cl_gun_lower_angle( "cl_gun_lower_angle", "30", FCVAR_CLIENTDLL );	// no effect: IsWeaponLowered() is always false
ConVar cl_gun_lower_speed( "cl_gun_lower_speed", "0.8", FCVAR_CLIENTDLL );	// degrees per frame, not per second; no effect either

C_BlackMesaViewModel::C_BlackMesaViewModel()
{
	m_flGunLowerAngle = 0.0f;
	m_iMuzzleAttachment = -1;
	m_iEjectBrassAttachment = -1;
}

bool C_BlackMesaViewModel::ShouldPredict( void )
{
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
	{
		if ( C_BasePlayer::IsLocalPlayer( GetOwner() ) )
			return true;
	}

	return false;
}

void C_BlackMesaViewModel::ProcessMuzzleFlashEvent( void )
{
	C_BlackMesaBaseWeapon *pWeapon = GetBlackMesaWeapon();
	if ( pWeapon )
	{
		pWeapon->ProcessMuzzleFlashEvent();
	}
}

void C_BlackMesaViewModel::ResetGunLowering( void )
{
	m_flGunLowerAngle = 0.0f;
}

void C_BlackMesaViewModel::CalcGunLowering( C_BlackMesaPlayer *pPlayer, C_BlackMesaBaseWeapon *pWeapon, QAngle &angles )
{
	if ( pWeapon->ShouldResetLower() )
	{
		ResetGunLowering();
		return;
	}

	float flTarget = pPlayer->IsWeaponLowered() ? cl_gun_lower_angle.GetFloat() : 0.0f;
	float flSpeed = cl_gun_lower_speed.GetFloat();
	if ( !prediction->InPrediction() )
	{
		m_flGunLowerAngle = Approach( flTarget, m_flGunLowerAngle, flSpeed );
	}

	angles[PITCH] += m_flGunLowerAngle;
}

void C_BlackMesaViewModel::CalcViewModelView( C_BasePlayer *owner, const Vector &eyePosition, const QAngle &eyeAngles )
{
	C_BlackMesaPlayer *pPlayer = static_cast< C_BlackMesaPlayer * >( ToBasePlayer( owner ) );

	QAngle vmangoriginal = eyeAngles;
	QAngle vmangles = eyeAngles;
	Vector vmorigin = eyePosition;

	if ( prediction->InPrediction() )
	{
		vmangles += pPlayer->m_Local.m_vecPunchAngle;
		if ( pPlayer )
		{
			vmangles += pPlayer->m_recoilPunchAngles;
		}
	}

	if ( pPlayer )
	{
		C_BlackMesaBaseWeapon *pWeapon = GetBlackMesaWeapon();
		if ( pWeapon )
		{
			if ( !pWeapon->InIronsights() )
			{
				CalcGunLowering( pPlayer, pWeapon, vmangles );
				pWeapon->AddViewmodelBob( this, vmorigin, vmangles );
			}
			else
			{
				SetLocalOrigin( vmorigin );
				SetLocalAngles( vmangles );
				return;
			}
		}
	}

	AddViewModelBob( owner, vmorigin, vmangles );

	if ( !prediction->InPrediction() )
	{
		CalcViewModelLag( vmorigin, vmangles, vmangoriginal );
	}

	if ( !prediction->InPrediction() )
	{
		// Let the viewmodel shake at about 10% of the amplitude of the player's view
		vieweffects->ApplyShake( vmorigin, vmangles, 0.1 );
	}

	SetLocalOrigin( vmorigin );
	SetLocalAngles( vmangles );
}

CStudioHdr *C_BlackMesaViewModel::OnNewModel( void )
{
	CStudioHdr *hdr = BaseClass::OnNewModel();
	m_iMuzzleAttachment = LookupAttachment( "muzzle" );
	m_iEjectBrassAttachment = LookupAttachment( "ejectbrass" );
	return hdr;
}

// Keeps the viewmodel's pose parameters out of the restore, so they aren't reset to the server's values
bool C_BlackMesaViewModel::UnknownVirtual42( VarMapEntry_t *pEntry )
{
	if ( pEntry->watcher == &m_iv_flPoseParameter )
		return false;

	return BaseClass::UnknownVirtual42( pEntry );
}
#endif

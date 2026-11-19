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

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_SERVERCLASS( CBlackMesaViewModel, DT_BlackMesaViewModel )

LINK_ENTITY_TO_CLASS( blackmesa_viewmodel, CBlackMesaViewModel );

BEGIN_SEND_TABLE( CBlackMesaViewModel, DT_BlackMesaViewModel )
END_SEND_TABLE()

BEGIN_DATADESC( CBlackMesaViewModel )
	DEFINE_FIELD( m_nBody, FIELD_INTEGER ),
END_DATADESC()

void CBlackMesaViewModel::CalcViewModelView( CBasePlayer *owner, const Vector &eyePosition, const QAngle &eyeAngles )
{
}

CBlackMesaViewModel::~CBlackMesaViewModel()
{
}

CBlackMesaViewModel::CBlackMesaViewModel()
{
	m_bBodygroupOverridesApplied = false;
}

CBlackMesaBaseWeapon *CBlackMesaViewModel::GetBlackMesaWeapon( void )
{
	CBaseCombatWeapon *pWeapon = BaseClass::GetOwningWeapon();
	if ( !pWeapon || !pWeapon->IsBaseCombatWeapon() )
		return NULL;

	return static_cast< CBlackMesaBaseWeapon * >( pWeapon );
}

void CBlackMesaViewModel::AddBodygroupOverride( string_t iszBodygroup, int iValue )
{
	SBodygroupOverride bodygroupOverride;
	bodygroupOverride.m_iszBodygroup = AllocPooledString( STRING( iszBodygroup ) );
	bodygroupOverride.m_nValue = iValue;
	m_BodygroupOverrides.AddToTail( bodygroupOverride );

	m_bBodygroupOverridesApplied = false;
}

void CBlackMesaViewModel::SetWeaponModel( const char *pszModelname, CBaseCombatWeapon *weapon )
{
	BaseClass::SetWeaponModel( pszModelname, weapon );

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
}

void CBlackMesaViewModel::OnRestore( void )
{
	BaseClass::OnRestore();

	m_nBody = 0;
	for ( int i = 0; i < GetNumBodyGroups(); i++ )
	{
		SetBodygroup( i, 0 );
	}
}

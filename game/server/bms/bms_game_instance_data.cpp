//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: What multiplayer players can look like (scripts/playermodel_manifest.txt) and the weapons they start
//			with. Both lists are empty in singleplayer.
//
//=============================================================================//

#include "cbase.h"
#include "bms_game_instance_data.h"
#include "bms_viewmodel.h"
#include "gamerules.h"
#include "filesystem.h"
#include "KeyValues.h"
#include "props_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// CBlackMesaGameInstanceData
//-----------------------------------------------------------------------------
CBlackMesaGameInstanceData::~CBlackMesaGameInstanceData()
{
	delete m_pAcceptablePlayerModels;
	delete m_pPlayerWeaponLoadout;
}

void CBlackMesaGameInstanceData::Precache()
{
	m_pAcceptablePlayerModels->Precache();
	m_pPlayerWeaponLoadout->Precache();
}

void CBlackMesaGameInstanceData::Init()
{
	Reset();

	m_pAcceptablePlayerModels->Init();
	m_pPlayerWeaponLoadout->Init();
}

void CBlackMesaGameInstanceData::Reset()
{
	m_pAcceptablePlayerModels->Reset();
	m_pPlayerWeaponLoadout->Reset();
}

CBlackMesaGameInstanceData::CBlackMesaGameInstanceData()
{
	m_pAcceptablePlayerModels = new CAcceptablePlayerModels;
	m_pPlayerWeaponLoadout = new CPlayerWeaponLoadout;
}

CBlackMesaGameInstanceData &GetBlackMesaGameInstanceData()
{
	static CBlackMesaGameInstanceData s_blackMesaGameInstanceData;
	return s_blackMesaGameInstanceData;
}

//-----------------------------------------------------------------------------
// CPlayerWeaponLoadout
//-----------------------------------------------------------------------------
void CPlayerWeaponLoadout::Reset()
{
	m_WeaponLoadout.RemoveAll();
	m_AmmoLoadout.RemoveAll();
}

const CUtlVector< SWeaponLoadout > &CPlayerWeaponLoadout::GetWeaponLoadoutList() const
{
	return m_WeaponLoadout;
}

const CUtlVector< SAmmoLoadout > &CPlayerWeaponLoadout::GetAmmoLoadoutList() const
{
	return m_AmmoLoadout;
}

const CUtlVector< SPlayerModelData > &CAcceptablePlayerModels::GetModelDataVector() const
{
	return m_ModelData;
}

void CPlayerWeaponLoadout::Precache()
{
	for ( int i = 0; i < m_WeaponLoadout.Count(); i++ )
	{
		UTIL_PrecacheOther( STRING( m_WeaponLoadout[i].m_iszWeapon ) );
	}
}

//-----------------------------------------------------------------------------
// CAcceptablePlayerModels
//-----------------------------------------------------------------------------
void CAcceptablePlayerModels::Precache()
{
	for ( int i = m_ModelData.Count() - 1; i >= 0; i-- )
	{
		int nModelIndex = CBaseEntity::PrecacheModel( STRING( m_ModelData[i].m_iszModel ) );
		if ( nModelIndex == -1 )
		{
			m_ModelData.FastRemove( i );
			continue;
		}

		PrecacheGibsForModel( nModelIndex );
	}
}

void CAcceptablePlayerModels::Reset()
{
	m_ModelData.RemoveAll();
}

//-----------------------------------------------------------------------------
// CPlayerWeaponLoadout
//-----------------------------------------------------------------------------
void CPlayerWeaponLoadout::Init()
{
	// The normal loadout. Add weapons and ammo here.
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
	{
		m_WeaponLoadout.AddToTail( SWeaponLoadout( "weapon_crowbar" ) );
		m_WeaponLoadout.AddToTail( SWeaponLoadout( "weapon_glock" ) );
		m_WeaponLoadout.AddToTail( SWeaponLoadout( "weapon_frag" ) );

		m_AmmoLoadout.AddToTail( SAmmoLoadout( "9mm", 255 ) );
		m_AmmoLoadout.AddToTail( SAmmoLoadout( "grenade_frag", 1 ) );
	}
}

//-----------------------------------------------------------------------------
// CAcceptablePlayerModels
//-----------------------------------------------------------------------------
void CAcceptablePlayerModels::LoadMultiplayerModels()
{
	KeyValues *pManifest = new KeyValues( "playermodel_manifest.txt" );
	if ( !pManifest->LoadFromFile( filesystem, "scripts/playermodel_manifest.txt", "MOD" ) )
	{
		// Error() closes the game
		Error( "Failed to open scripts/playermodel_manifest.txt\n" );
		pManifest->deleteThis();
		return;
	}

	for ( KeyValues *pModel = pManifest->GetFirstSubKey(); pModel; pModel = pModel->GetNextKey() )
	{
		SPlayerModelData data;

		const char *pszName = pModel->GetName();
		if ( !pszName || !*pszName )
			continue;

		data.m_iszName = AllocPooledString( pszName );

		const char *pszModel = pModel->GetString( "model" );
		if ( !pszModel || !*pszModel )
			continue;

		char szModel[MAX_PATH];
		V_strncpy( szModel, pszModel, sizeof( szModel ) );
		V_FixSlashes( szModel, '/' );
		data.m_iszModel = AllocPooledString( szModel );

		const char *pszCriteria = pModel->GetString( "criteria" );
		if ( pszCriteria && *pszCriteria )
			data.m_iszCriteria = AllocPooledString( pszCriteria );
		else
			data.m_iszCriteria = NULL_STRING;

		data.m_BodygroupOverrides.SetCount( MAX_PLAYER_MODEL_SKINS );

		KeyValues *pBodygroupOverrides = pModel->FindKey( "bodygroup_overrides" );
		if ( pBodygroupOverrides )
		{
			for ( KeyValues *pSkin = pBodygroupOverrides->GetFirstTrueSubKey(); pSkin; pSkin = pSkin->GetNextTrueSubKey() )
			{
				CCopyableUtlVector< SBodygroupOverride > overrides;
				for ( KeyValues *pOverride = pSkin->GetFirstSubKey(); pOverride; pOverride = pOverride->GetNextKey() )
				{
					SBodygroupOverride bodygroupOverride;
					bodygroupOverride.m_iszBodygroup = AllocPooledString( pOverride->GetName() );
					bodygroupOverride.m_nValue = pOverride->GetInt();
					overrides.AddToTail( bodygroupOverride );
				}

				// The skin number is not checked: 32 or higher writes outside the list
				data.m_BodygroupOverrides[ atoi( pSkin->GetName() ) ] = overrides;
			}
		}

		KeyValues *pVMBodygroupOverrides = pModel->FindKey( "vm_bodygroup_overrides" );
		if ( pVMBodygroupOverrides )
		{
			for ( KeyValues *pSkin = pVMBodygroupOverrides->GetFirstTrueSubKey(); pSkin; pSkin = pSkin->GetNextTrueSubKey() )
			{
				// This number is really the view model index, not a skin
				int nSkin = atoi( pSkin->GetName() );
				for ( KeyValues *pOverride = pSkin->GetFirstSubKey(); pOverride; pOverride = pOverride->GetNextKey() )
				{
					S_VM_BodygroupOverride bodygroupOverride;
					bodygroupOverride.m_nSkin = nSkin;
					bodygroupOverride.m_iszBodygroup = AllocPooledString( pOverride->GetName() );
					bodygroupOverride.m_nValue = pOverride->GetInt();
					data.m_VMBodygroupOverrides.AddToTail( bodygroupOverride );
				}
			}
		}

		m_ModelData.AddToTail( data );
	}

	pManifest->deleteThis();
}

void CAcceptablePlayerModels::Init()
{
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
	{
		LoadMultiplayerModels();
	}
}

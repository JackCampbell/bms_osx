//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Per-character models, skins, bodygroups and flexes for NPCs and ragdolls
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"
#include "baseanimating.h"
#include "ai_basehumanoid.h"
#include "physics_prop_ragdoll.h"
#include "props.h"
#include "filesystem.h"
#include "utlmap.h"
#include "steam/isteamugc.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Stand-in for the engine's workshop interface (IVEngineServer::GetWorkshop)
class IWorkshop
{
public:
	virtual void	GetSubscribedAddons( CUtlVector< SteamUGCDetails_t > &addons ) = 0;
};

// Defined in prop_bonemerge.cpp
void PropBoneMergeCreate( CBaseAnimating *pParent, const char *pszModelName );
void PropBoneMergeRemoveAll( CBaseAnimating *pParent );

class CAI_CharacterSystem : public CAutoGameSystem, public IEntityListener
{
public:
	CAI_CharacterSystem() : CAutoGameSystem( "CAI_CharacterSystem" ), m_pCharacterManifest( NULL )
	{
		// keep line numbers aligned with retail DevMsg __LINE__s
		SetDefLessFunc( m_TemplateCharacters );
		m_bHasWorkshopAddons = false;
	}

	void LoadCharacterManifest()
	{
		if ( m_pCharacterManifest )
			m_pCharacterManifest->deleteThis();

		m_pCharacterManifest = new KeyValues( "character_manifest.txt" );
		PurgeTemplateCharacters();

		if ( m_pCharacterManifest->LoadFromFile( filesystem, "scripts/character_manifest.txt" ) )
		{
			for ( CBaseEntity *pEntity = gEntList.NextEnt( NULL ); pEntity; pEntity = gEntList.NextEnt( pEntity ) )
			{
				CBaseAnimating *pAnimating = dynamic_cast< CBaseAnimating * >( pEntity );
				if ( !pAnimating )
					continue;
				OnEntityPreSpawned( pEntity );
				int nSequence = pAnimating->GetSequence();
				float flCycle = pAnimating->GetCycle();
				float flAnimTime = pAnimating->GetAnimTime();
				int fEffects = pAnimating->GetEffects() | EF_NOINTERP;
				pAnimating->SetModel( STRING( pEntity->GetModelName() ) );
				pAnimating->SetCycle( flCycle );
				pAnimating->SetEffects( fEffects );
				pAnimating->SetSequence( nSequence );
				pAnimating->SetAnimTime( flAnimTime );
				pAnimating->CopyAnimationDataFrom( pAnimating );
				OnEntitySpawned( pEntity );
			}
		}
		else
		{
			m_pCharacterManifest->deleteThis();
			m_pCharacterManifest = NULL;
			Error( "Failed to load Character System!!!!!" );
			gEntList.RemoveListenerEntity( this );
		}
	}

	virtual void LevelInitPreEntity()
	{
		bool bHasWorkshopAddons = false;
		if ( engine )
		{
			IWorkshop *pWorkshop = engine->GetWorkshop();
			CUtlVector< SteamUGCDetails_t > addons;
			if ( pWorkshop )
				pWorkshop->GetSubscribedAddons( addons );

			if ( addons.Count() > 0 )
				bHasWorkshopAddons = true;
		}

		if ( m_bHasWorkshopAddons != bHasWorkshopAddons )
		{
			m_bHasWorkshopAddons = bHasWorkshopAddons;
			LoadCharacterManifest();
		}

		DevMsg( "### %s: %d\n", __FUNCTION__, __LINE__ );

		m_pCurrentCharacter = NULL;

		if ( m_pCharacterManifest )
		{
			// Precache every character's model and its breakable gibs,
			// then start listening for spawns
			for ( KeyValues *pCharacter = m_pCharacterManifest->GetFirstTrueSubKey(); pCharacter; pCharacter = pCharacter->GetNextTrueSubKey() )
			{
				KeyValues *pModel = pCharacter->FindKey( "model" );
				if ( !pModel )
					continue;

				const char *pszModel = pModel->GetString();
				if ( CBaseEntity::PrecacheModel( pszModel ) != -1 )
				{
					PropBreakablePrecacheAll( AllocPooledString( pszModel ) );
				}
			}

			gEntList.AddListenerEntity( this );
		}
	}

	virtual void LevelShutdownPostEntity()
	{
		DevMsg( "### %s: %d\n", __FUNCTION__, __LINE__ );
		m_pCurrentCharacter = NULL;
		PurgeTemplateCharacters();

		if ( m_pCharacterManifest )
			gEntList.RemoveListenerEntity( this );
	}

	virtual void OnEntityPreSpawned( CBaseEntity *pEntity )
	{
		CBaseAnimating *pAnimating = pEntity ? dynamic_cast< CBaseAnimating * >( pEntity ) : NULL;
		if ( !pAnimating || ( !pAnimating->IsNPC() && !pAnimating->IsRagdoll() ) )
			return;

		CAI_BaseHumanoid *pHumanoid = dynamic_cast< CAI_BaseHumanoid * >( pEntity );
		if ( !pHumanoid && !pAnimating->IsRagdoll() )
			return;

		const char *pszClassname = pAnimating->GetClassname();
		if ( pAnimating->IsRagdoll() )
		{
			CRagdollProp *pRagdoll = dynamic_cast< CRagdollProp * >( pAnimating );
			if ( pRagdoll && pRagdoll->GetMimicName() != NULL_STRING )
				pszClassname = STRING( pRagdoll->GetMimicName() );
		}

		const char *pszName = STRING( pAnimating->GetEntityName() );
		KeyValues *pCharacter = m_pCharacterManifest->FindKey( pszName );
		if ( !pCharacter || pCharacter == m_pCharacterManifest )
			pCharacter = ChooseCharacter( pAnimating, pszName, pszClassname );

		m_pCurrentCharacter = pCharacter;
		if ( !m_pCurrentCharacter )
			return;
		KeyValues *pModel = m_pCurrentCharacter->FindKey( "model" );
		if ( pModel )
		{
			const char *pszModel = pModel->GetString();
			if ( CBaseEntity::PrecacheModel( pszModel ) == -1 )
				DevMsg( "### %s: %d - model: %s not found (%s)\n", __FUNCTION__, __LINE__, pszModel, pHumanoid->GetDebugName() );
			else
				pAnimating->SetModelName( AllocPooledString( pszModel ) );
		}
	}

	virtual void OnEntitySpawned( CBaseEntity *pEntity )
	{
		if ( !pEntity )
			return;

		CBaseAnimating *pAnimating = dynamic_cast< CBaseAnimating * >( pEntity );
		if ( !pAnimating )
			return;

		if ( !pAnimating->IsNPC() && !pAnimating->IsRagdoll() )
			return;

		CAI_BaseHumanoid *pHumanoid = dynamic_cast< CAI_BaseHumanoid * >( pEntity );
		if ( pHumanoid )
		{
			if ( !m_pCurrentCharacter )
				return;

			for ( int i = 0; i < pAnimating->GetNumFlexControllers(); i++ )
			{
				pHumanoid->SetFlexWeight( (LocalFlexController_t)i, 0.0f );
			}
		}
		else if ( !pAnimating->IsRagdoll() || !m_pCurrentCharacter )
		{
			return;
		}

		for ( int i = 0; i < pAnimating->GetNumBodyGroups(); i++ )
			pAnimating->SetBodygroup( i, 0 );

		PropBoneMergeRemoveAll( pAnimating );

		for ( KeyValues *pKey = m_pCurrentCharacter->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
		{
			if ( pHumanoid && !stricmp( pKey->GetName(), "flex_data" ) )
			{
				for ( KeyValues *pFlex = pKey->GetFirstSubKey(); pFlex; pFlex = pFlex->GetNextKey() )
				{
					LocalFlexController_t iFlex = pHumanoid->FindFlexController( pFlex->GetName() );
					if ( iFlex != -1 )
						pHumanoid->SetFlexWeight( iFlex, pFlex->GetFloat() );
					else
						DevMsg( "### %s: %d - flex_data: %s not found (%s)\n", __FUNCTION__, __LINE__, pFlex->GetName(), pHumanoid->GetDebugName() );
				}
			}
			else if ( !stricmp( pKey->GetName(), "bodygroup_data" ) )
			{
				for ( KeyValues *pGroup = pKey->GetFirstSubKey(); pGroup; pGroup = pGroup->GetNextKey() )
				{
					int iGroup = pAnimating->FindBodygroupByName( pGroup->GetName() );
					if ( iGroup != -1 )
					{
						int nValue = 0;
						char *pszValues = (char *)pGroup->GetString();
						if ( pszValues )
						{
							CUtlVector< int > values;
							for ( char *pszToken = strtok( pszValues, " ," ); pszToken; pszToken = strtok( NULL, " ," ) )
							{
								values.AddToTail( atoi( pszToken ) );
							}

							if ( values.Count() > 0 )
								nValue = values[ RandomInt( 0, values.Count() - 1 ) ];
						}

						int nCount = pAnimating->GetModelPtr()->pBodypart( iGroup )->nummodels;
						if ( nValue < 0 || nValue >= nCount )
							DevMsg( "### %s: %d - bodygroup_data: %s has invalid value (minimum: 0, maximum: %d, value: %d) (%s)\n", __FUNCTION__, __LINE__, pGroup->GetName(), nCount, nValue, pHumanoid->GetDebugName() );
						else
							pAnimating->SetBodygroup( iGroup, nValue );
					}
					else
						DevMsg( "### %s: %d - bodygroup_data: %s not found (%s)\n", __FUNCTION__, __LINE__, pGroup->GetName(), pHumanoid->GetDebugName() );
				}
			}
			else if ( !stricmp( pKey->GetName(), "bonemerge_data" ) )
			{
				for ( KeyValues *pProp = pKey->GetFirstSubKey(); pProp; pProp = pProp->GetNextKey() )
					PropBoneMergeCreate( pAnimating, pProp->GetName() );
			}
			else if ( !stricmp( pKey->GetName(), "skin" ) )
			{
				int nSkin = 0;
				char *pszValues = (char *)pKey->GetString();
				if ( pszValues )
				{
					CUtlVector< int > values;
					for ( char *pszToken = strtok( pszValues, " ," ); pszToken; pszToken = strtok( NULL, " ," ) )
					{
						values.AddToTail( atoi( pszToken ) );
					}

					if ( values.Count() > 0 )
						nSkin = values[ RandomInt( 0, values.Count() - 1 ) ];
				}

				int nCount = pAnimating->GetModelPtr()->numskinfamilies();
				if ( nSkin < 0 || nSkin >= nCount )
					DevMsg( "### %s: %d - skin: has invalid value (minimum: 0, maximum: %d, value: %d) (%s)\n", __FUNCTION__, __LINE__, nCount, nSkin, pHumanoid->GetDebugName() );
				else
					pAnimating->m_nSkin = nSkin;
			}
			else if ( pHumanoid )
			{
				pHumanoid->AddContext( UTIL_VarArgs( "%s:%s", pKey->GetName(), pKey->GetString() ) );
			}
		}

		m_pCurrentCharacter = NULL;
	}

	virtual void PostInit()
	{
		DevMsg( "### %s: %d\n", __FUNCTION__, __LINE__ );

		LoadCharacterManifest();
	}

	virtual void Shutdown()
	{
		DevMsg( "### %s: %d\n", __FUNCTION__, __LINE__ );

		if ( m_pCharacterManifest )
			m_pCharacterManifest->deleteThis();

		PurgeTemplateCharacters();
	}

private:
	// Weighted random pick among the manifest entries for this classname;
	// templates remember their pick so every spawned copy gets the same character
	KeyValues *ChooseCharacter( CBaseAnimating *pAnimating, const char *pszName, const char *pszClassname )
	{
		unsigned short iTemplate = m_TemplateCharacters.Find( pszName );
		if ( iTemplate != m_TemplateCharacters.InvalidIndex() )
			return m_TemplateCharacters[ iTemplate ];

		CUtlVector< KeyValues * > candidates;
		CUtlVector< float > weights;
		float flTotalWeight = 0.0f;
		for ( KeyValues *pCharacter = m_pCharacterManifest->GetFirstSubKey(); pCharacter; pCharacter = pCharacter->GetNextKey() )
		{
			if ( !stricmp( pCharacter->GetName(), pszClassname ) )
			{
				float flWeight = pCharacter->GetFloat( "weight", 1.0f );
				flTotalWeight += flWeight;
				weights.AddToTail( flWeight );
				candidates.AddToTail( pCharacter );
			}
		}

		if ( candidates.Count() == 0 )
			return NULL;

		float flRandom = RandomFloat( 0.0f, 1.0f );
		int iSelected = -1;
		float flSum = 0.0f;
		for ( int i = 0; i < weights.Count(); i++ )
		{
			flSum += weights[i];
			if ( flRandom * flTotalWeight <= flSum )
			{
				iSelected = i;
				break;
			}
		}

		if ( iSelected == -1 )
			iSelected = RandomInt( 0, weights.Count() - 1 );

		KeyValues *pCharacter = candidates[ iSelected ];
		if ( pAnimating->IsTemplate() && pCharacter )
			m_TemplateCharacters.Insert( pszName, pCharacter->MakeCopy() );

		return pCharacter;
	}

	void PurgeTemplateCharacters()
	{
		if ( m_TemplateCharacters.Count() )
		{
			FOR_EACH_MAP( m_TemplateCharacters, i )
			{
				m_TemplateCharacters[i]->deleteThis();
			}
			m_TemplateCharacters.Purge();
		}
	}

	KeyValues	*m_pCurrentCharacter;	// 0x10, between OnEntityPreSpawned and OnEntitySpawned
	KeyValues	*m_pCharacterManifest;	// 0x14
	CUtlMap< const char *, KeyValues *, unsigned short > m_TemplateCharacters;	// 0x18
	bool		m_bHasWorkshopAddons;	// 0x34
	char		m_unknown38[0x44];		// never touched in this TU; sizeof 0x7c
};

CAI_CharacterSystem g_CharacterSystem;

CON_COMMAND( reload_character_manifest, "Reload scripts/character_manifest.txt" )
{
	g_CharacterSystem.LoadCharacterManifest();
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Looks (model, skin, bodygroups, face) of humans and ragdolls from scripts/character_manifest.txt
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
#ifdef BMS_WIN32_SERVER
	__forceinline
#endif
	CAI_CharacterSystem() : CAutoGameSystem( "CAI_CharacterSystem" ), m_pCharacterManifest( NULL )
	{
#ifdef BMS_WIN32_SERVER
		m_bHasWorkshopAddons = false;
		SetDefLessFunc( m_TemplateCharacters );
#else
		SetDefLessFunc( m_TemplateCharacters );
		m_bHasWorkshopAddons = false;
#endif
	}

#line 41
	void LoadCharacterManifest()						// also changes NPCs that already exist, see reload_character_manifest below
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
		CBaseAnimating *pAnimating = dynamic_cast< CBaseAnimating * >( pEntity );
		if ( !pAnimating )
			return;
		if ( !pAnimating->IsNPC() && !pAnimating->IsRagdoll() )
			return;
		CAI_BaseHumanoid *pHumanoid = dynamic_cast< CAI_BaseHumanoid * >( pEntity );
		if ( !pHumanoid && !pAnimating->IsRagdoll() )
			return;
		m_pCurrentCharacter = ChooseCharacter( pAnimating );
		if ( !m_pCurrentCharacter )
			return;
		KeyValues *pModel = m_pCurrentCharacter->FindKey( "model" );
		if ( pModel )
		{
			const char *pszModel = pModel->GetString();
			if ( CBaseEntity::PrecacheModel( pszModel ) != -1 )
				pAnimating->SetModelName( AllocPooledString( pszModel ) );
			else
#line 165
				DevMsg( "### %s: %d - model: %s not found (%s)\n", __FUNCTION__, __LINE__, pszModel, pHumanoid->GetDebugName() );
		}
	}

	virtual void OnEntitySpawned( CBaseEntity *pEntity )
	{
		CBaseAnimating *pAnimating = dynamic_cast< CBaseAnimating * >( pEntity );
		if ( !pAnimating )
			return;

		if ( !pAnimating->IsNPC() && !pAnimating->IsRagdoll() )
			return;

		CAI_BaseHumanoid *pHumanoid = dynamic_cast< CAI_BaseHumanoid * >( pEntity );
		if ( !pHumanoid && !pAnimating->IsRagdoll() )
			return;

		if ( !m_pCurrentCharacter )
			return;

		if ( pHumanoid )
		{
			for ( LocalFlexController_t i = LocalFlexController_t(0); i < pAnimating->GetNumFlexControllers(); ++i )
			{
				pHumanoid->SetFlexWeight( i, 0.0f );
			}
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
#line 214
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
						int nValue = ParseRandomValue( pGroup->GetString() );	// "0,1,2" picks one at random

						mstudiobodyparts_t *pBodypart = pAnimating->GetModelPtr()->pBodypart( iGroup );

						if ( nValue < 0 || nValue >= pBodypart->nummodels )
#line 240
							DevMsg( "### %s: %d - bodygroup_data: %s has invalid value (minimum: 0, maximum: %d, value: %d) (%s)\n", __FUNCTION__, __LINE__, pGroup->GetName(), pBodypart->nummodels, nValue, pHumanoid->GetDebugName() );
						else
							pAnimating->SetBodygroup( iGroup, nValue );
					}
					else
#line 245
						DevMsg( "### %s: %d - bodygroup_data: %s not found (%s)\n", __FUNCTION__, __LINE__, pGroup->GetName(), pHumanoid->GetDebugName() );
				}
			}
			else if ( !stricmp( pKey->GetName(), "bonemerge_data" ) )
			{
				for ( KeyValues *pProp = pKey->GetFirstSubKey(); pProp; pProp = pProp->GetNextKey() )
					PropBoneMergeCreate( pAnimating, pProp->GetName() );	// the key is the model to attach
			}
			else if ( !stricmp( pKey->GetName(), "skin" ) )
			{
				int nSkin = ParseRandomValue( pKey->GetString() );
				CStudioHdr *pStudioHdr = pAnimating->GetModelPtr();
				if ( nSkin >= 0 && nSkin < pStudioHdr->numskinfamilies() )
					pAnimating->m_nSkin = nSkin;
				else
#line 271
					DevMsg( "### %s: %d - skin: has invalid value (minimum: 0, maximum: %d, value: %d) (%s)\n", __FUNCTION__, __LINE__, pStudioHdr->numskinfamilies(), nSkin, pHumanoid->GetDebugName() );
			}
			else if ( pHumanoid )
			{
				pHumanoid->AddContext( UTIL_VarArgs( "%s:%s", pKey->GetName(), pKey->GetString() ) );	// any other key becomes a speech response context
			}
		}

		m_pCurrentCharacter = NULL;
	}

#line 284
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
	// Picks one of the numbers in a list like "0,1,2". Trap: strtok() cuts the text inside the loaded manifest, so only the
	// first NPC to use an entry picks from the whole list. After that its first number is always used, until a reload.
	int ParseRandomValue( const char *pszValues )
	{
		if ( pszValues )
		{
			CUtlVector< int > values;
			for ( char *pszToken = strtok( (char *)pszValues, " ," ); pszToken; pszToken = strtok( NULL, " ," ) )
				values.AddToTail( atoi( pszToken ) );
			if ( values.Count() > 0 )
				return values[ RandomInt( 0, values.Count() - 1 ) ];
		}
		return 0;
	}
	int ChooseWeightedIndex( const CUtlVector< float > &weights, float flTotalWeight )
	{
		float flTarget = RandomFloat( 0.0f, 1.0f ) * flTotalWeight;
		float flSum = 0.0f;
		for ( int i = 0; i < weights.Count(); i++ )
		{
			flSum += weights[ i ];
			if ( flTarget <= flSum )
				return i;
		}

		return RandomInt( 0, weights.Count() - 1 );
	}

	// Weighted random pick among the manifest entries for this classname;
	// templates remember their pick so every spawned copy gets the same character
	// An entry with the entity's own targetname wins. Otherwise one of the entries with its class name is picked, by "weight"
	// (1 if not set). A ragdoll uses the class name of the NPC it stands for.
	KeyValues *ChooseCharacter( CBaseAnimating *pAnimating )
	{
		const char *pszClassname = pAnimating->GetClassname();
		if ( pAnimating->IsRagdoll() )
		{
			CRagdollProp *pRagdoll = dynamic_cast< CRagdollProp * >( pAnimating );
			if ( pRagdoll && pRagdoll->GetMimicName() != NULL_STRING )
				pszClassname = STRING( pRagdoll->GetMimicName() );
		}

		const char *pszName = STRING( pAnimating->GetEntityName() );
		KeyValues *pCharacter = m_pCharacterManifest->FindKey( pszName );
		if ( pCharacter && pCharacter != m_pCharacterManifest )
			return pCharacter;

		const char *pszKey = pszName ? pszName : pszClassname;
		int iTemplate = m_TemplateCharacters.Find( pszKey );
		if ( iTemplate != m_TemplateCharacters.InvalidIndex() )
		{
			return m_TemplateCharacters[ iTemplate ];
		}
		else
		{
			CUtlVector< KeyValues * > candidates;
			CUtlVector< float > weights;
			float flTotalWeight = 0.0f;
			for ( KeyValues *pEntry = m_pCharacterManifest->GetFirstSubKey(); pEntry; pEntry = pEntry->GetNextKey() )
			{
				if ( !stricmp( pEntry->GetName(), pszClassname ) )
				{
					float flWeight = pEntry->GetFloat( "weight", 1.0f );
					flTotalWeight += flWeight;
					weights.AddToTail( flWeight );
					candidates.AddToTail( pEntry );
				}
			}

			if ( candidates.Count() > 0 )
			{
				int iSelected = ChooseWeightedIndex( weights, flTotalWeight );
				KeyValues *pPicked = candidates[ iSelected ];
				if ( pAnimating->IsTemplate() && pPicked )
					m_TemplateCharacters.Insert( pszKey, pPicked->MakeCopy() );

				return pPicked;
			}
		}

		return NULL;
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
#if !defined( LINUX ) || defined( PLATFORM_64BITS )
	char		m_unknown38[0x44];		// never touched in this TU; sizeof 0x7c
#endif
};

CAI_CharacterSystem g_CharacterSystem;

CON_COMMAND( reload_character_manifest, "Reload scripts/character_manifest.txt" )
{
	g_CharacterSystem.LoadCharacterManifest();
}

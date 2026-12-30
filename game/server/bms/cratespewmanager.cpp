//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Lists of props that breakable crates spew (scripts/proplist.txt)
//			One section per preset, each value in it a model path. Used by item_crate's "scriptpreset" key.
//
//=============================================================================//

#include "cbase.h"
#include "cratespewmanager.h"
#include "igamesystem.h"
#include "filesystem.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CBlackMesaCrateSpewManager : public IBlackMesaCrateSpewManager, public CAutoGameSystemPerFrame
{
public:
	CBlackMesaCrateSpewManager( char const *name ) : CAutoGameSystemPerFrame( name )
	{
	}

	virtual const SPropSpew *GetCrateSpew( const char *pszName ) const;

	// Read once when the game starts: restart it after changing the file.
	virtual bool Init()
	{
		KeyValues *pKV = new KeyValues( "proplist.txt" );
		if ( pKV->LoadFromFile( filesystem, "scripts/proplist.txt", "MOD" ) )
		{
			for ( KeyValues *pCrate = pKV->GetFirstSubKey(); pCrate; pCrate = pCrate->GetNextKey() )
			{
				SPropSpew spew;
				spew.m_nNumProps = 0;

				for ( KeyValues *pProp = pCrate->GetFirstSubKey(); pProp; pProp = pProp->GetNextKey() )
				{
					const char *pszModel = pProp->GetString();
					if ( pszModel && pszModel[0] )
					{
						V_strncpy( spew.m_szProps[spew.m_nNumProps], pszModel, MAX_PATH );
						V_FixSlashes( spew.m_szProps[spew.m_nNumProps], '/' );

						if ( ++spew.m_nNumProps == MAX_CRATE_SPEW_PROPS )
							break;
					}
				}

				if ( spew.m_nNumProps > 0 )
				{
					V_strncpy( spew.m_szName, pCrate->GetName(), MAX_PATH );
					m_PropSpews.AddToTail( spew );
				}
			}
		}

		pKV->deleteThis();
		return true;
	}

private:
	CUtlVector< SPropSpew > m_PropSpews;
};

CBlackMesaCrateSpewManager s_BlackMesaCrateSpewManager( "CBlackMesaCrateSpewManager" );
IBlackMesaCrateSpewManager *s_pBlackMesaCrateSpewManager = &s_BlackMesaCrateSpewManager;

IBlackMesaCrateSpewManager::~IBlackMesaCrateSpewManager()
{
}

const SPropSpew *CBlackMesaCrateSpewManager::GetCrateSpew( const char *pszName ) const
{
	for ( int i = 0; i < m_PropSpews.Count(); i++ )
	{
		// Upper and lower case have to match the section name exactly.
		if ( !strcmp( pszName, m_PropSpews[i].m_szName ) )
			return &m_PropSpews[i];
	}

	return NULL;
}

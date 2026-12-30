//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Loads every .dmx file under scripts/gameplay, subfolders included. The file name without
//			its extension is the name the game looks the settings up by.
//
//=============================================================================//

#include "cbase.h"
#include "bm_params_manager.h"
#include "igamesystem.h"
#include "utldict.h"
#include "utlbuffer.h"
#include "filesystem.h"
#include "dmxloader/dmxloader.h"
#include "dmxloader/dmxelement.h"
#include "steam/isteamugc.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Stand-in for the engine's workshop interface (IVEngineServer::GetWorkshop)
class IWorkshop
{
public:
	virtual void	GetSubscribedAddons( CUtlVector< SteamUGCDetails_t > &addons ) = 0;
};

#define PARAMS_PATH		"scripts/gameplay"

// Indexed by m_nGameMode: 0 = singleplayer, 1 = more than one player slot
static const char *s_suffix[] =
{
	// DMX uses the base attribute unless a multiplayer override exists.
	NULL,
	"_multiplayer",
};

class CParamsManager : public CAutoGameSystem, public IParamsManager
{
public:
	CParamsManager();
	virtual ~CParamsManager();

	// CAutoGameSystem
	virtual bool	Init( void );
	virtual void	LevelInitPreEntity( void );

	// IParamsManager
	virtual void	Reload( void );
	virtual ParamsHandle_t RegisterParamsDefinition( iParamsDefinition *pDefinition );
	virtual ParamsHandle_t GetInvalidInstanceHandle( void ) const;
	virtual ParamsHandle_t GetParamsInstanceHandle( const char *pszName ) const;
	virtual IParamsInstance *GetParamsInstance( ParamsHandle_t hInstance ) const;
	virtual ParamsHandle_t LoadParamsInstance( const char *pszName, CUtlBuffer &buf );

private:
	void			DestoryInstances( void );
	void			InitInstances( const char *pszPath, bool bReload );
	void			ReloadInstances( void );

	CUtlDict< iParamsDefinition *, unsigned short > m_Definitions;
	CUtlDict< IParamsInstance *, unsigned short > m_Instances;
	int				m_nGameMode;
	bool			m_bHasWorkshopAddons;
	bool			m_bVerbose;
};

ParamsHandle_t CParamsManager::GetInvalidInstanceHandle( void ) const
{
	return m_Instances.InvalidIndex();
}

ParamsHandle_t CParamsManager::GetParamsInstanceHandle( const char *pszName ) const
{
#ifdef CLIENT_DLL
	if ( pszName )
		return m_Instances.Find( pszName );

	return m_Instances.InvalidIndex();
#else
	if ( pszName )
		return m_Instances.Find( pszName );

	return m_Instances.InvalidIndex();
#endif
}

IParamsInstance *CParamsManager::GetParamsInstance( ParamsHandle_t hInstance ) const
{
	if ( !m_Instances.IsValidIndex( hInstance ) )
		return NULL;

	return m_Instances[hInstance];
}

void CParamsManager::DestoryInstances( void )
{
	for ( int i = m_Instances.First(); i != m_Instances.InvalidIndex(); i = m_Instances.Next( i ) )
	{
		delete m_Instances[i];
		m_Instances[i] = NULL;
	}

	m_Instances.RemoveAll();
}

// A reload refills the existing objects in place, so pointers to them stay valid. A full init deletes them first.
void CParamsManager::InitInstances( const char *pszPath, bool bReload )
{
	if ( bReload )
	{
		Msg( "Reloading %s Params\n", !m_nGameMode ? "SinglePlayer" : "MultiPlayer" );
	}
	else
	{
		Msg( "Init %s Params\n", !m_nGameMode ? "SinglePlayer" : "MultiPlayer" );
		DestoryInstances();
	}

	char szSearch[MAX_PATH];
	V_snprintf( szSearch, sizeof( szSearch ), "%s/*.*", pszPath );

	FileFindHandle_t hFind;
	for ( const char *pszFile = g_pFullFileSystem->FindFirst( szSearch, &hFind ); pszFile; pszFile = g_pFullFileSystem->FindNext( hFind ) )
	{
		if ( !stricmp( pszFile, "." ) || !stricmp( pszFile, ".." ) )
			continue;

		if ( g_pFullFileSystem->FindIsDirectory( hFind ) )
		{
			char szSubDir[MAX_PATH];
			V_snprintf( szSubDir, sizeof( szSubDir ), "%s/%s", pszPath, pszFile );
			InitInstances( szSubDir, bReload );
			continue;
		}

		const char *pszExtension = V_GetFileExtension( pszFile );
		if ( pszExtension && V_stricmp( pszExtension, "dmx" ) )
		{
			Warning( "Unable to read params definition '%s'! Not using .dmx extension!\n", pszFile );
			continue;
		}

		char szFullPath[MAX_PATH];
		V_snprintf( szFullPath, sizeof( szFullPath ), "%s/%s", pszPath, pszFile );
		V_FixSlashes( szFullPath );

		CUtlBuffer buf( 0, 0, CUtlBuffer::TEXT_BUFFER );
		if ( !g_pFullFileSystem->ReadFile( szFullPath, "GAME", buf ) )
		{
			Warning( "Unable to read params definition '%s'! Invalid Buffer!\n", pszFile );
			continue;
		}

		char szName[MAX_PATH];
		V_strncpy( szName, pszFile, sizeof( szName ) );
		V_StripExtension( szName, szName, sizeof( szName ) );
		LoadParamsInstance( szName, buf );
	}
}

bool CParamsManager::Init( void )
{
	InitInstances( PARAMS_PATH, false );
	return true;
}

void CParamsManager::ReloadInstances( void )
{
	InitInstances( PARAMS_PATH, true );
}

void CParamsManager::Reload( void )
{
	m_bVerbose = true;
	InitInstances( PARAMS_PATH, true );
	m_bVerbose = false;
}

// Re-reads the files when the game switches between singleplayer and multiplayer, or when Workshop addons
// go from none to some (or back), because an addon can replace them
void CParamsManager::LevelInitPreEntity( void )
{
	int nGameMode = gpGlobals->maxClients > 1;
	if ( m_nGameMode != nGameMode )
	{
		m_nGameMode = nGameMode;
		InitInstances( PARAMS_PATH, false );
	}

	bool bHasWorkshopAddons = false;
	if ( engine )
	{
		IWorkshop *pWorkshop = engine->GetWorkshop();
		CUtlVector< SteamUGCDetails_t > addons;
		if ( pWorkshop )
		{
			pWorkshop->GetSubscribedAddons( addons );
		}
		if ( addons.Count() > 0 ) bHasWorkshopAddons = true;
	}

	if ( m_bHasWorkshopAddons != bHasWorkshopAddons )
	{
		m_bHasWorkshopAddons = bHasWorkshopAddons;
		Reload();
	}
}

CParamsManager::CParamsManager() : CAutoGameSystem( NULL )
{
	m_nGameMode = 1;
	m_bHasWorkshopAddons = false;
	m_bVerbose = false;
	m_Instances.EnsureCapacity( 32 );
}

IParamsManager *GetParamsManager( void )
{
	static CParamsManager s_paramsManager;
	return &s_paramsManager;
}

// params_reload on the client also asks the server to reload, so one command updates both
static void ParamsReload_f( void )
{
	GetParamsManager()->Reload();
#ifdef CLIENT_DLL
	engine->ClientCmd( "params_reload_server" );
#endif
#line 214
}

#ifdef CLIENT_DLL
static ConCommand params_reload( "params_reload", ParamsReload_f, "Reload all params", FCVAR_CHEAT );
#else
#line 216
static ConCommand params_reload_server( "params_reload_server", ParamsReload_f, "Reload all params", FCVAR_CHEAT );
#endif
#line 217

CParamsManager::~CParamsManager()
{
	DestoryInstances();
}

ParamsHandle_t CParamsManager::RegisterParamsDefinition( iParamsDefinition *pDefinition )
{
	if ( m_Definitions.Find( pDefinition->GetName() ) != m_Definitions.InvalidIndex() )
		return m_Definitions.InvalidIndex();

	return m_Definitions.Insert( pDefinition->GetName(), pDefinition );
}

ParamsHandle_t CParamsManager::LoadParamsInstance( const char *pszName, CUtlBuffer &buf )
{
	DECLARE_DMX_CONTEXT();

	CDmxElement *pRoot;
	bool bOK = UnserializeDMX( buf, &pRoot, pszName );
	if ( !pRoot || !bOK )
	{
		Warning( "Unable to read params definition '%s'! Invalid Buffer!\n", pszName );
		return m_Instances.InvalidIndex();
	}

	const char *pszParamDef = pRoot->GetValueString( "paramDef" );
	if ( !pszParamDef || !pszParamDef[0] )
	{
		Warning( "Unable to read params definition '%s'! Invalid Param Definition!\n", pszName );
		return m_Instances.InvalidIndex();
	}


	unsigned short hDefinition = m_Definitions.Find( pszParamDef );
	if ( !m_Definitions.IsValidIndex( hDefinition ) )
	{
		Warning( "Unable to read params definition '%s'! Invalid Param Definition!\n", pszName );
		return m_Instances.InvalidIndex();
	}

	unsigned short hInstance = m_Instances.Find( pszName );
	IParamsInstance *pInstance = m_Instances.IsValidIndex( hInstance ) ? m_Instances[hInstance] : NULL;
	if ( !pInstance )
	{
		pInstance = m_Definitions[hDefinition]->CreateInstance();
	}

	// Start from the defaults, so a line deleted from the file goes back to its default on a reload
	pInstance->InitParams( pszName );
	pRoot->UnpackIntoStructure( pInstance, pInstance->m_pDefinition->GetDMXStructure(), s_suffix[m_nGameMode] );
	CleanupDMX( pRoot );

	if ( !pInstance->ValidateParams() )
	{
		Warning( "Unable to validate params definition '%s'!\n", pszName );
	}

	if ( !m_Instances.IsValidIndex( hInstance ) )
	{
		hInstance = m_Instances.Insert( pszName, pInstance );
	}

	if ( m_bVerbose )
	{
		Msg( "Param: %s[%i] | Def: %s[%i]\n", pszName, hInstance, m_Definitions[hDefinition]->GetName(), hDefinition );
	}

	return hInstance;
}

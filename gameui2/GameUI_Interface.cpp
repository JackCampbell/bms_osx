//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Implements all the functions exported by the GameUI dll
//
// $NoKeywords: $
//===========================================================================//

#ifdef WIN32
#include "winlite.h"
#undef CreateWindow
#else
#include <sys/time.h>
#endif
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <tier0/dbg.h>

#include "filesystem.h"
#include "GameUI_Interface.h"
#include "Sys_Utils.h"
#include "string.h"
#include "tier0/icommandline.h"

// interface to engine
#include "EngineInterface.h"

#include "replay/ienginereplay.h"

#include "VGuiSystemModuleLoader.h"
#include "GameUIRootPanel.h"
#include "MainMenuMusic.h"

#include "game/client/IGameClientExports.h"
#include "materialsystem/imaterialsystem.h"
#include "engine/imatchmaking.h"
#include "engine/igametypes.h"
#include "ixboxsystem.h"
#include "iachievementmgr.h"
#include "IGameUIFuncs.h"
#include <ienginevgui.h>
#include "steam/steam_api.h"

#include <vgui/Cursor.h>
#include <KeyValues.h>
#include <vgui/ILocalize.h>
#include <vgui/IPanel.h>
#include <vgui/IScheme.h>
#include <vgui/IVGui.h>
#include <vgui/ISystem.h>
#include <vgui/ISurface.h>
#include <vgui_controls/AnimationController.h>
#include "tier3/tier3.h"
#include "matsys_controls/matsyscontrols.h"

#include "tier0/dbg.h"
#include "engine/IEngineSound.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

IGameUIFuncs *gameuifuncs = NULL;
IEngineVGui *enginevguifuncs = NULL;
IMatchmaking *matchmaking = NULL;
IXboxSystem *xboxsystem = NULL;		// 360 only
vgui::ISurface *enginesurfacefuncs = NULL;
IVEngineClient *engine = NULL;
IEngineSound *enginesound = NULL;
IAchievementMgr *achievementmgr = NULL;
IEngineClientReplay *g_pEngineClientReplay = NULL;
IGameTypes *g_pGameTypes = NULL;

static CSteamAPIContext g_SteamAPIContext;
CSteamAPIContext *steamapicontext = &g_SteamAPIContext;

class CGameUI;
CGameUI *g_pGameUI = NULL;

static CGameUI g_GameUI;
static WHANDLE g_hMutex = NULL;
static WHANDLE g_hWaitMutex = NULL;

static IGameClientExports *g_pGameClientExports = NULL;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CGameUI, IGameUI, GAMEUI_INTERFACE_VERSION, g_GameUI);

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CGameUI::~CGameUI()
{
	g_pGameUI = NULL;
}

void CGameUI::SetLoadingBackgroundDialog( vgui::VPANEL panel )
{
}

void CGameUI::BonusMapUnlock( const char *pchFileName, const char *pchMapName )
{
}

void CGameUI::BonusMapComplete( const char *pchFileName, const char *pchMapName )
{
}

void CGameUI::BonusMapChallengeUpdate( const char *pchFileName, const char *pchMapName, const char *pchChallengeName, int iBest )
{
}

void CGameUI::BonusMapChallengeNames( char *pchFileName, char *pchMapName, char *pchChallengeName )
{
}

void CGameUI::BonusMapChallengeObjectives( int &iBronze, int &iSilver, int &iGold )
{
}

void CGameUI::BonusMapDatabaseSave( void )
{
}

int CGameUI::BonusMapNumAdvancedCompleted( void )
{
	return 0;
}

void CGameUI::BonusMapNumMedals( int piNumMedals[ 3 ] )
{
}

//-----------------------------------------------------------------------------
// Purpose: Old version, keeping for compatibility
//-----------------------------------------------------------------------------
void CGameUI::OLD_OnConnectToServer(const char *game, int IP, int port)
{
	OnConnectToServer2( game, IP, port, port );
}

//-----------------------------------------------------------------------------
// Purpose: returns true if the screen should be updated
//-----------------------------------------------------------------------------
bool CGameUI::UpdateProgressBar(float progress, const char *statusText)
{
	bool bRedraw = false;
	if ( ContinueProgressBar( progress ) )
	{
		bRedraw = true;
	}

	if ( SetProgressBarStatusText( statusText ) )
	{
		bRedraw = true;
	}

	return bRedraw;
}

void CGameUI::StartProgressBar()
{
}

bool CGameUI::ContinueProgressBar( float progressFraction )
{
	return false;
}

void CGameUI::StopProgressBar(bool bError, const char *failureReason, const char *extendedReason)
{
}

bool CGameUI::SetProgressBarStatusText(const char *statusText)
{
	return false;
}

void CGameUI::SetSecondaryProgressBar(float progress /* range [0..1] */)
{
}

void CGameUI::SetSecondaryProgressBarText(const char *statusText)
{
}

bool CGameUI::SetShowProgressText( bool show )
{
	return false;
}

void CGameUI::ShowNewGameDialog( int chapter )
{
}

void CGameUI::SessionNotification( const int notification, const int param )
{
}

void CGameUI::SystemNotification( const int notification )
{
}

void CGameUI::ShowMessageDialog( const uint nType, vgui::Panel *pOwner )
{
}

void CGameUI::CloseMessageDialog( const uint nType )
{
}

void CGameUI::UpdatePlayerInfo( uint64 nPlayerId, const char *pName, int nTeam, byte cVoiceState, int nPlayersNeeded, bool bHost )
{
}

void CGameUI::SessionSearchResult( int searchIdx, void *pHostData, XSESSION_SEARCHRESULT *pResult, int ping )
{
}

void CGameUI::OnCreditsFinished( void )
{
}

bool CGameUI::ValidateStorageDevice( int *pStorageDeviceValidated )
{
	return true;
}

void CGameUI::SetProgressOnStart()
{
}

void CGameUI::OnConfirmQuit( void )
{
}

bool CGameUI::IsMainMenuVisible( void )
{
	return false;
}

void CGameUI::SetMainMenuOverride( vgui::VPANEL panel )
{
}

void CGameUI::SendMainMenuCommand( const char *pszCommand )
{
}

//-----------------------------------------------------------------------------
// Purpose: connects to client interfaces
//-----------------------------------------------------------------------------
void CGameUI::Connect( CreateInterfaceFn gameFactory )
{
	g_pGameClientExports = (IGameClientExports *)gameFactory(GAMECLIENTEXPORTS_INTERFACE_VERSION, NULL);

	achievementmgr = engine->GetAchievementMgr();

	if (!g_pGameClientExports)
	{
		Error("CGameUI::Initialize() failed to get necessary interfaces\n");
	}

	m_GameFactory = gameFactory;
}

//-----------------------------------------------------------------------------
// Purpose: Initialization
//-----------------------------------------------------------------------------
void CGameUI::Initialize( CreateInterfaceFn factory )
{
	MEM_ALLOC_CREDIT();
	ConnectTier1Libraries( &factory, 1 );
	ConnectTier2Libraries( &factory, 1 );
	ConVar_Register( FCVAR_CLIENTDLL );
	ConnectTier3Libraries( &factory, 1 );

	enginesound = (IEngineSound *)factory(IENGINESOUND_CLIENT_INTERFACE_VERSION, NULL);
	engine = (IVEngineClient *)factory( VENGINE_CLIENT_INTERFACE_VERSION, NULL );

	steamapicontext->Init();

	vgui::VGui_InitInterfacesList( "GameUI2", &factory, 1 );
	vgui::VGui_InitMatSysInterfacesList( "GameUI2", &factory, 1 );

	// load localization file
	g_pVGuiLocalize->AddFile( "Resource/gameui_%language%.txt", "GAME", true );

	// load localization file for kb_act.lst
	g_pVGuiLocalize->AddFile( "Resource/valve_%language%.txt", "GAME", true );

	enginevguifuncs = (IEngineVGui *)factory( VENGINE_VGUI_VERSION, NULL );
	enginesurfacefuncs = (vgui::ISurface *)factory(VGUI_SURFACE_INTERFACE_VERSION, NULL);
	gameuifuncs = (IGameUIFuncs *)factory( VENGINE_GAMEUIFUNCS_VERSION, NULL );
	matchmaking = (IMatchmaking *)factory( VENGINE_MATCHMAKING_VERSION, NULL );
	xboxsystem = (IXboxSystem *)factory( XBOXSYSTEM_INTERFACE_VERSION, NULL );
	g_pEngineClientReplay = (IEngineClientReplay *)factory( ENGINE_REPLAY_CLIENT_INTERFACE_VERSION, NULL );
	g_pGameTypes = (IGameTypes *)factory( VENGINE_GAMETYPES_VERSION, NULL );
	g_pGameTypes->Initialize();

	// NOTE: g_pEngineReplay intentionally not checked here
	if ( !enginesurfacefuncs || !gameuifuncs || !enginevguifuncs || !xboxsystem )
	{
		Error( "CGameUI::Initialize() failed to get necessary interfaces\n" );
	}

	CMainMenuMusic::CreateInstance();

	// setup the root panel
	CGameUIRootPanel *pRootPanel = CGameUIRootPanel::Create();
	pRootPanel->SetBounds( 0, 0, 640, 480 );
	pRootPanel->SetPaintBorderEnabled( false );
	pRootPanel->SetPaintBackgroundEnabled( true );
	pRootPanel->SetPaintEnabled( true );
	pRootPanel->SetVisible( true );
	pRootPanel->SetMouseInputEnabled( true );
	pRootPanel->SetKeyBoardInputEnabled( true );

	vgui::VPANEL rootpanel = enginevguifuncs->GetPanel( PANEL_GAMEUIDLL );
	pRootPanel->SetParent( rootpanel );
}

//-----------------------------------------------------------------------------
// Purpose: Called to Shutdown the game UI system
//-----------------------------------------------------------------------------
void CGameUI::Shutdown()
{
	CMainMenuMusic::DestroyInstance();

	// notify all the modules of Shutdown
	g_VModuleLoader.ShutdownPlatformModules();

	// unload the modules them from memory
	g_VModuleLoader.UnloadPlatformModules();

	// release platform mutex
	if ( g_hMutex )
	{
		Sys_ReleaseMutex( g_hMutex );
	}
	if ( g_hWaitMutex )
	{
		Sys_ReleaseMutex( g_hWaitMutex );
	}

	steamapicontext->Clear();

	ConVar_Unregister();
	DisconnectTier3Libraries();
	DisconnectTier2Libraries();
	DisconnectTier1Libraries();
}

//-----------------------------------------------------------------------------
// Purpose: notification
//-----------------------------------------------------------------------------
void CGameUI::OnGameUIActivated()
{
	// pause the server in single player
	if ( engine->GetMaxClients() <= 1 && !engine->IsLevelMainMenuBackground() )
	{
		engine->ClientCmd_Unrestricted( "setpause" );
	}

	CGameUIRootPanel::Get()->OnGameUIActivated();

	if ( GameClientExports() )
	{
		GameClientExports()->OnGameUIActivated();
	}
}

//-----------------------------------------------------------------------------
// Purpose: notification
//-----------------------------------------------------------------------------
void CGameUI::OnGameUIHidden()
{
	CMainMenuMusic::GetInstance()->Stop();

	if ( GameClientExports() )
	{
		GameClientExports()->OnGameUIHidden();
	}

	// unpause the game when leaving the UI
	if ( engine->GetMaxClients() <= 1 )
	{
		engine->ClientCmd_Unrestricted( "unpause" );
	}

	CGameUIRootPanel::Get()->OnGameUIHidden();
}

//-----------------------------------------------------------------------------
// Purpose: Called when the game disconnects from a server
//-----------------------------------------------------------------------------
void CGameUI::OnDisconnectFromServer( uint8 eSteamLoginFailure )
{
	m_iGameIP = 0;
	m_iGameConnectionPort = 0;
	m_iGameQueryPort = 0;

	g_VModuleLoader.PostMessageToAllModules(new KeyValues("DisconnectedFromGame"));
}

//-----------------------------------------------------------------------------
// Purpose: activates the loading dialog on level load start
//-----------------------------------------------------------------------------
void CGameUI::OnLevelLoadingFinished( bool bError, const char *failureReason, const char *extendedReason )
{
	m_bLoadingLevel = false;

	StopProgressBar( bError, failureReason, extendedReason );

	// notify all the modules
	g_VModuleLoader.PostMessageToAllModules( new KeyValues( "LoadingFinished" ) );

	CGameUIRootPanel::Get()->OnLevelLoadingFinished( bError, failureReason, extendedReason );
}

//-----------------------------------------------------------------------------
// Purpose: activates the loading dialog on level load start
//-----------------------------------------------------------------------------
void CGameUI::OnLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog )
{
	m_bLoadingLevel = true;

	g_VModuleLoader.PostMessageToAllModules( new KeyValues( "LoadingStarted" ) );

	CMainMenuMusic::GetInstance()->Stop();

	CGameUIRootPanel::Get()->OnLevelLoadingStarted( levelName, bLocalServer, bShowProgressDialog );

	if ( bShowProgressDialog )
	{
		StartProgressBar();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Callback function; sends platform Shutdown message to specified window
//-----------------------------------------------------------------------------
int __stdcall SendShutdownMsgFunc(WHANDLE hwnd, int lparam)
{
	Sys_PostMessage(hwnd, Sys_RegisterWindowMessage("ShutdownValvePlatform"), 0, 1);
	return 1;
}

//-----------------------------------------------------------------------------
// Purpose: Called after all the interfaces are connected
//-----------------------------------------------------------------------------
void CGameUI::Start()
{
	// determine Steam location for configuration
	if ( !FindPlatformDirectory( m_szPlatformDir, sizeof( m_szPlatformDir ) ) )
		return;

	// setup config file directory
	char szConfigDir[512];
	Q_strncpy( szConfigDir, m_szPlatformDir, sizeof( szConfigDir ) );
	Q_strncat( szConfigDir, "config", sizeof( szConfigDir ), COPY_ALL_CHARACTERS );

	Msg( "Steam config directory: %s\n", szConfigDir );

	g_pFullFileSystem->AddSearchPath(szConfigDir, "CONFIG");
	g_pFullFileSystem->CreateDirHierarchy("", "CONFIG");

	// user dialog configuration
	vgui::system()->SetUserConfigFile("InGameDialogConfig.vdf", "CONFIG");

	g_pFullFileSystem->AddSearchPath( "platform", "PLATFORM" );

	// localization
	g_pVGuiLocalize->AddFile( "Resource/platform_%language%.txt");
	g_pVGuiLocalize->AddFile( "Resource/vgui_%language%.txt");

	Sys_SetLastError( SYS_NO_ERROR );

	if ( !IsPosix() )
	{
		g_hMutex = Sys_CreateMutex( "ValvePlatformUIMutex" );
		g_hWaitMutex = Sys_CreateMutex( "ValvePlatformWaitMutex" );
		if ( g_hMutex == 0 || g_hWaitMutex == 0 || Sys_GetLastError() == SYS_ERROR_INVALID_HANDLE )
		{
			// error, can't get handle to mutex
			if ( g_hMutex )
			{
				Sys_ReleaseMutex( g_hMutex );
			}
			if ( g_hWaitMutex )
			{
				Sys_ReleaseMutex( g_hWaitMutex );
			}
			g_hMutex = NULL;
			g_hWaitMutex = NULL;
			Error( "Steam Error: Could not access Steam, bad mutex\n" );
			return;
		}

		unsigned int waitResult = Sys_WaitForSingleObject( g_hMutex, 0 );
		if ( !( waitResult == SYS_WAIT_OBJECT_0 || waitResult == SYS_WAIT_ABANDONED ) )
		{
			// mutex locked, need to deactivate Steam (so we have the Friends/ServerBrowser data files)
			// get the wait mutex, so that Steam.exe knows that we're trying to acquire ValveTrackerMutex
			waitResult = Sys_WaitForSingleObject( g_hWaitMutex, 0 );
#ifdef WIN32
			if ( waitResult == SYS_WAIT_OBJECT_0 || waitResult == SYS_WAIT_ABANDONED )
			{
				Sys_EnumWindows( SendShutdownMsgFunc, 1 );
			}
#endif
		}
	}

	// now we are set up to check every frame to see if we can friends/server browser
	m_bTryingToLoadFriends = true;
	m_iFriendsLoadPauseFrames = 1;
}

//-----------------------------------------------------------------------------
// Purpose: Called when the game connects to a server
//-----------------------------------------------------------------------------
void CGameUI::OnConnectToServer2(const char *game, int IP, int connectionPort, int queryPort)
{
	m_iGameIP = IP;
	m_iGameConnectionPort = connectionPort;
	m_iGameQueryPort = queryPort;

	SendConnectedToGameMessage();
}

//-----------------------------------------------------------------------------
// Purpose: Called every frame
//-----------------------------------------------------------------------------
void CGameUI::RunFrame()
{
	float flTime = Plat_FloatTime();
	float flFrameTime = max( 0.0f, flTime - m_flLastFrameTime );
	m_flLastFrameTime = flTime;

	CMainMenuMusic::GetInstance()->Update( flFrameTime );

	// Run any animations
	vgui::GetAnimationController()->UpdateAnimations( engine->Time() );

	int wide, tall;
	vgui::surface()->GetScreenSize(wide, tall);
	CGameUIRootPanel::Get()->SetSize(wide, tall);

	g_VModuleLoader.RunFrame();

	CGameUIRootPanel::Get()->RunFrame( flFrameTime );

	if ( CMainMenuMusic::GetInstance()->IsPlaying() )
	{
		CMainMenuMusic::GetInstance()->Update( flFrameTime );
	}
	else if ( CMainMenuMusic::GetInstance()->HasSound() && ( !IsInLevel() || IsInBackgroundLevel() ) )
	{
		CMainMenuMusic::GetInstance()->Play( 0.1f, 1.0f, 1.0f );
	}

	if ( IsPC() && ( ( IsPosix() && m_bTryingToLoadFriends ) ||
					( m_bTryingToLoadFriends && m_iFriendsLoadPauseFrames-- < 1 && g_hMutex && g_hWaitMutex ) ) )
	{
		// try and load Steam platform files
		unsigned int waitResult = Sys_WaitForSingleObject( g_hMutex, 0 );
		if ( IsPosix() || waitResult == SYS_WAIT_OBJECT_0 || waitResult == SYS_WAIT_ABANDONED )
		{
			// we got the mutex, so load Friends/Serverbrowser
			// clear the loading flag
			m_bTryingToLoadFriends = false;
			g_VModuleLoader.LoadPlatformModules( &m_GameFactory, 1, false );

			// release the wait mutex
			if ( !IsPosix() )
			{
				Sys_ReleaseMutex( g_hWaitMutex );
			}

			// notify the game of our game name
			const char *fullGamePath = engine->GetGameDirectory();
			const char *pathSep = strrchr( fullGamePath, '/' );
			if ( !pathSep )
			{
				pathSep = strrchr( fullGamePath, '\\' );
			}
			if ( pathSep )
			{
				KeyValues *pKV = new KeyValues("ActiveGameName" );
				pKV->SetString( "name", pathSep + 1 );
				pKV->SetInt( "appid", engine->GetAppID() );
				KeyValues *modinfo = new KeyValues("ModInfo");
				if ( modinfo->LoadFromFile( g_pFullFileSystem, "gameinfo.txt" ) )
				{
					pKV->SetString( "game", modinfo->GetString( "game", "" ) );
				}
				modinfo->deleteThis();

				g_VModuleLoader.PostMessageToAllModules( pKV );
			}

			// notify the ui of a game connect if we're already in a game
			if (m_iGameIP)
			{
				SendConnectedToGameMessage();
			}
		}
	}
}

IGameClientExports *GameClientExports()
{
	return g_pGameClientExports;
}

//-----------------------------------------------------------------------------
// Purpose: singleton accessor
//-----------------------------------------------------------------------------
CGameUI &GameUI()
{
	return g_GameUI;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CGameUI::CGameUI()
{
	g_pGameUI = this;
	m_bTryingToLoadFriends = false;
	m_bLoadingLevel = false;
	m_iFriendsLoadPauseFrames = 0;
	m_iGameIP = 0;
	m_iGameConnectionPort = 0;
	m_iGameQueryPort = 0;
	m_flLastFrameTime = 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: Validates the user has a cdkey in the registry
//-----------------------------------------------------------------------------
void CGameUI::ValidateCDKey()
{
}

//-----------------------------------------------------------------------------
// Purpose: Finds which directory the platform resides in
// Output : const char
//-----------------------------------------------------------------------------
bool CGameUI::FindPlatformDirectory(char *platformDir, int bufferSize)
{
	platformDir[0] = '\0';

	if ( platformDir[0] == '\0' )
	{
		// we're not under steam, so setup using path relative to game
#ifdef WIN32
		if ( GetModuleFileName( GetModuleHandle( NULL ), platformDir, bufferSize ) )
		{
			char *lastSlash = strrchr( platformDir, '\\' );
			if ( lastSlash )
			{
				*lastSlash = 0;
				Q_strncat( platformDir, "\\platform\\", bufferSize, COPY_ALL_CHARACTERS );
				return true;
			}
		}
#else
		if ( getcwd( platformDir, bufferSize ) )
		{
			V_AppendSlash( platformDir, bufferSize );
			Q_strncat(platformDir, "platform", bufferSize, COPY_ALL_CHARACTERS );
			V_AppendSlash( platformDir, bufferSize );
			return true;
		}
#endif

		Error( "Unable to determine platform directory\n" );
		return false;
	}

	return (platformDir[0] != 0);
}

//-----------------------------------------------------------------------------
// Purpose: Makes the loading background dialog visible, if one has been set
//-----------------------------------------------------------------------------
void CGameUI::ActivateGameUI()
{
	engine->ExecuteClientCmd("gameui_activate");
}

//-----------------------------------------------------------------------------
// Purpose: Hides the game ui
//-----------------------------------------------------------------------------
void CGameUI::HideGameUI()
{
	engine->ExecuteClientCmd("gameui_hide");
}

//-----------------------------------------------------------------------------
// Purpose: Hides the game ui
//-----------------------------------------------------------------------------
void CGameUI::PreventEngineHideGameUI()
{
	engine->ExecuteClientCmd("gameui_preventescape");
}

//-----------------------------------------------------------------------------
// Purpose: Hides the game ui
//-----------------------------------------------------------------------------
void CGameUI::AllowEngineHideGameUI()
{
	engine->ExecuteClientCmd("gameui_allowescape");
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGameUI::SendConnectedToGameMessage()
{
	KeyValues *kv = new KeyValues( "ConnectedToGame" );
	kv->SetInt( "ip", m_iGameIP );
	kv->SetInt( "connectionport", m_iGameConnectionPort );
	kv->SetInt( "queryport", m_iGameQueryPort );

	g_VModuleLoader.PostMessageToAllModules( kv );
}

bool CGameUI::IsLoadingLevel()
{
	return m_bLoadingLevel;
}

bool CGameUI::IsTransitioningToLoad()
{
	return engine->IsTransitioningToLoad();
}

//-----------------------------------------------------------------------------
// Purpose: returns true if we're currently playing the game
//-----------------------------------------------------------------------------
bool CGameUI::IsInLevel()
{
	const char *levelName = engine->GetLevelName();
	if (levelName && levelName[0] && !engine->IsLevelMainMenuBackground())
	{
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: returns true if we're at the main menu and a background level is loaded
//-----------------------------------------------------------------------------
bool CGameUI::IsInBackgroundLevel()
{
	const char *levelName = engine->GetLevelName();
	if (levelName && levelName[0] && engine->IsLevelMainMenuBackground())
	{
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: returns true if we're in a multiplayer game
//-----------------------------------------------------------------------------
bool CGameUI::IsInMultiplayer()
{
	return (IsInLevel() && engine->GetMaxClients() > 1);
}

//-----------------------------------------------------------------------------
// Purpose: returns true if we're in a replay
//-----------------------------------------------------------------------------
bool CGameUI::IsInReplay()
{
	return g_pEngineClientReplay && g_pEngineClientReplay->IsPlayingReplayDemo();
}

void CGameUI::ShowLoadingBackgroundDialog()
{
}

void CGameUI::HideLoadingBackgroundDialog()
{
}

bool CGameUI::HasLoadingBackgroundDialog()
{
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: plays the startup music, picked at random from sound/ui/gamestartup*.ogg
//-----------------------------------------------------------------------------
void CGameUI::PlayGameStartupSound()
{
	if ( CommandLine()->FindParm( "-nostartupsound" ) )
		return;

	FileFindHandle_t fh;

	CUtlVector<char *> fileNames;
	char path[ 512 ];

	Q_snprintf( path, sizeof( path ), "sound/ui/gamestartup*.ogg" );
	Q_FixSlashes( path );

	char const *fn = g_pFullFileSystem->FindFirstEx( path, "MOD", &fh );
	if ( fn )
	{
		do
		{
			char ext[ 10 ];
			Q_ExtractFileExtension( fn, ext, sizeof( ext ) );

			if ( !Q_stricmp( ext, "ogg" ) )
			{
				char temp[ 512 ];
				Q_snprintf( temp, sizeof( temp ), "ui/%s", fn );

				char *found = new char[ strlen( temp ) + 1 ];
				Q_strncpy( found, temp, strlen( temp ) + 1 );

				Q_FixSlashes( found );
				fileNames.AddToTail( found );
			}
	
			fn = g_pFullFileSystem->FindNext( fh );

		} while ( fn );

		g_pFullFileSystem->FindClose( fh );
	}

	// did we find any?
	if ( fileNames.Count() > 0 )
	{
#ifdef WIN32
		SYSTEMTIME tm;
		GetSystemTime( &tm );
		int index = tm.wMilliseconds % fileNames.Count();
#else
		struct timeval tm;
		gettimeofday( &tm, NULL );
		int index = tm.tv_usec/1000 % fileNames.Count();
#endif

		if ( fileNames.IsValidIndex( index ) && fileNames[index] )
		{
			if ( enginesound->PrecacheSound( fileNames[index], true ) )
			{
				CMainMenuMusic::GetInstance()->SetSound( fileNames[index] );
			}
		}

		fileNames.PurgeAndDeleteElements();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Called after all the systems are initialized
//-----------------------------------------------------------------------------
void CGameUI::PostInit()
{
	PlayGameStartupSound();
}

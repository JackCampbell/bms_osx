//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: A redirection tool that allows the DLLs to reside elsewhere.
//
//=====================================================================================//

#if defined( _WIN32 ) && !defined( _X360 )
#include <windows.h>
#include <stdio.h>
#include <assert.h>
#include <direct.h>
#endif
#if defined( _X360 )
#define _XBOX
#include <xtl.h>
#include <xbdm.h>
#include <stdio.h>
#include <assert.h>
#include "xbox\xbox_core.h"
#include "xbox\xbox_launch.h"
#endif
#ifdef POSIX
#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include <limits.h>
#include <string.h>
#include <unistd.h>
#define MAX_PATH PATH_MAX
#endif
#if defined( OSX )
#include <mach-o/dyld.h>
#endif

#if !defined( OSX )
#include "tier0/basetypes.h"
#endif

#ifdef WIN32
typedef int (*LauncherMain_t)( HINSTANCE hInstance, HINSTANCE hPrevInstance, 
							  LPSTR lpCmdLine, int nCmdShow );
#elif POSIX
typedef int (*LauncherMain_t)( int argc, char **argv );
#else
#error
#endif

#ifdef WIN32
// hinting the nvidia driver to use the dedicated graphics card in an optimus configuration
// for more info, see: http://developer.download.nvidia.com/devzone/devcenter/gamegraphics/files/OptimusRenderingPolicies.pdf
extern "C" { _declspec( dllexport ) DWORD NvOptimusEnablement = 0x00000001; }

// same thing for AMD GPUs using v13.35 or newer drivers
extern "C" { __declspec( dllexport ) int AmdPowerXpressRequestHighPerformance = 1; }

#endif


//-----------------------------------------------------------------------------
// Purpose: Return the directory where this .exe is running from
// Output : char
//-----------------------------------------------------------------------------
#if !defined( _X360 )

static char *GetBaseDir( const char *pszBuffer )
{
	static char	basedir[ MAX_PATH ];
	char szBuffer[ MAX_PATH ];
	size_t j;
	char *pBuffer = NULL;

	strcpy( szBuffer, pszBuffer );

	pBuffer = strrchr( szBuffer,'\\' );
	if ( pBuffer )
	{
		*(pBuffer+1) = '\0';
	}

	strcpy( basedir, szBuffer );

	j = strlen( basedir );
	if (j > 0)
	{
		if ( ( basedir[ j-1 ] == '\\' ) || 
			 ( basedir[ j-1 ] == '/' ) )
		{
			basedir[ j-1 ] = 0;
		}
	}

	return basedir;
}

#ifdef WIN32

#include <shellapi.h>
#include <stdlib.h>

typedef PVOID (WINAPI *AddDllDirectory_t)( PCWSTR NewDirectory );
typedef BOOL (WINAPI *SetDefaultDllDirectories_t)( DWORD DirectoryFlags );
typedef BOOL (WINAPI *PathRemoveFileSpecW_t)( LPWSTR pszPath );
typedef BOOL (WINAPI *PathCanonicalizeW_t)( LPWSTR pszBuf, LPCWSTR pszPath );
typedef BOOL (WINAPI *SetProcessInformation_t)( HANDLE hProcess, DWORD ProcessInformationClass, LPVOID ProcessInformation, DWORD ProcessInformationSize );

struct BMS_PROCESS_POWER_THROTTLING_STATE
{
	ULONG Version;
	ULONG ControlMask;
	ULONG StateMask;
};

#ifndef LOAD_LIBRARY_SEARCH_USER_DIRS
#define LOAD_LIBRARY_SEARCH_USER_DIRS 0x00000400
#endif
#ifndef LOAD_LIBRARY_SEARCH_SYSTEM32
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x00000800
#endif

static wchar_t g_szDllSearchPaths[32767];
static bool g_bDisableNewDllDirectoryFunctions = false;

static bool IsRunningUnderProton()
{
	wchar_t szBuf[32767] = { 0 };
	SetLastError( 0 );
	GetEnvironmentVariableW( L"STEAM_COMPAT_PROTON", szBuf, 32767 );
	bool bExists = ( GetLastError() != ERROR_ENVVAR_NOT_FOUND );
	SetLastError( 0 );
	if ( !bExists )
		return false;
	return wcstol( szBuf, NULL, 10 ) != 0;
}

static bool CanUseNewDllDirectoryFunctions()
{
	static AddDllDirectory_t pAddDllDirectory = (AddDllDirectory_t)GetProcAddress( GetModuleHandleW( L"kernel32.dll" ), "AddDllDirectory" );
	static SetDefaultDllDirectories_t pSetDefaultDllDirectories = (SetDefaultDllDirectories_t)GetProcAddress( GetModuleHandleW( L"kernel32.dll" ), "SetDefaultDllDirectories" );
	return !g_bDisableNewDllDirectoryFunctions && pAddDllDirectory != NULL && pSetDefaultDllDirectories != NULL;
}

static void AddDllDir( const wchar_t *pDir )
{
	static AddDllDirectory_t pAddDllDirectory = (AddDllDirectory_t)GetProcAddress( GetModuleHandleW( L"kernel32.dll" ), "AddDllDirectory" );
	if ( CanUseNewDllDirectoryFunctions() )
	{
		pAddDllDirectory( pDir );
	}
	else
	{
		if ( wcsnlen( g_szDllSearchPaths, 32767 ) > 0 )
		{
			wcscat_s( g_szDllSearchPaths, 32767, L";" );
		}
		wcscat_s( g_szDllSearchPaths, 32767, pDir );
	}
}

static void SetDllSearchPaths()
{
	static SetDefaultDllDirectories_t pSetDefaultDllDirectories = (SetDefaultDllDirectories_t)GetProcAddress( GetModuleHandleW( L"kernel32.dll" ), "SetDefaultDllDirectories" );
	if ( CanUseNewDllDirectoryFunctions() )
	{
		pSetDefaultDllDirectories( LOAD_LIBRARY_SEARCH_USER_DIRS | LOAD_LIBRARY_SEARCH_SYSTEM32 );
	}
	else
	{
		wchar_t szOldPath[32767] = { 0 };
		wchar_t szNewPath[32767] = { 0 };
		GetEnvironmentVariableW( L"PATH", szOldPath, 32767 );
		wcscat_s( szNewPath, 32767, g_szDllSearchPaths );
		if ( wcsnlen( szOldPath, 32767 ) > 0 )
		{
			wcscat_s( szNewPath, 32767, L";" );
			wcscat_s( szNewPath, 32767, szOldPath );
		}
		SetEnvironmentVariableW( L"PATH", szNewPath );
	}
}

static void ReportLauncherLoadError( DWORD dwError )
{
	wchar_t *pMsg = (wchar_t *)LocalAlloc( LPTR, 0x40000 );
	FormatMessageW( FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, dwError,
		MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ), pMsg, 0x20000, NULL );
	wchar_t *pBuf = (wchar_t *)LocalAlloc( LPTR, 0x40000 );
	swprintf_s( pBuf, 0x20000, L"Failed to load the Launcher DLL:\n\n%ls", pMsg );
	MessageBoxW( NULL, pBuf, L"Launcher Error", MB_OK | MB_ICONERROR );
	LocalFree( pBuf );
	LocalFree( pMsg );
}

int APIENTRY WinMain( HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow )
{
	bool bIsProton = IsRunningUnderProton();

	OSVERSIONINFOW osvi;
	memset( &osvi, 0, sizeof( osvi ) );
	osvi.dwOSVersionInfoSize = sizeof( osvi );
	GetVersionExW( &osvi );
	bool bWin8OrGreater = ( osvi.dwMajorVersion > 6 ) || ( osvi.dwMajorVersion == 6 && osvi.dwMinorVersion >= 2 );

	HMODULE hShlwapi = LoadLibraryW( L"shlwapi.dll" );
	PathRemoveFileSpecW_t pPathRemoveFileSpecW = (PathRemoveFileSpecW_t)GetProcAddress( hShlwapi, "PathRemoveFileSpecW" );
	PathCanonicalizeW_t pPathCanonicalizeW = (PathCanonicalizeW_t)GetProcAddress( hShlwapi, "PathCanonicalizeW" );

	wchar_t szBaseDir[MAX_PATH];
	GetModuleFileNameW( hInstance, szBaseDir, MAX_PATH );
	pPathRemoveFileSpecW( szBaseDir );

	bool bForceUID3D9 = false;
	bool bDisableDXVK = false;
	bool bOldGameUI = false;
	bool bDisablePowerThrottling = true;

	int argc;
	LPWSTR *argv = CommandLineToArgvW( GetCommandLineW(), &argc );
	if ( argv )
	{
		for ( int i = 0; i < argc; ++i )
		{
			if ( wcscmp( argv[i], L"-forceuid3d9" ) == 0 )
				bForceUID3D9 = true;
			if ( wcscmp( argv[i], L"-forceuid3d11" ) == 0 )
				bForceUID3D9 = false;
			if ( wcscmp( argv[i], L"-enabledxvk" ) == 0 )
				bDisableDXVK = false;
			if ( wcscmp( argv[i], L"-disabledxvk" ) == 0 )
				bDisableDXVK = true;
			if ( wcscmp( argv[i], L"-oldgameui" ) == 0 )
				bOldGameUI = true;
			if ( wcscmp( argv[i], L"-enablenewdlldirectoryfunctions" ) == 0 )
				g_bDisableNewDllDirectoryFunctions = false;
			if ( wcscmp( argv[i], L"-disablenewdlldirectoryfunctions" ) == 0 )
				g_bDisableNewDllDirectoryFunctions = true;
			if ( wcscmp( argv[i], L"-enableprocesspowerthrottlingstate" ) == 0 )
				bDisablePowerThrottling = false;
			if ( wcscmp( argv[i], L"-disableprocesspowerthrottlingstate" ) == 0 )
				bDisablePowerThrottling = true;
		}
		LocalFree( argv );
	}

	SetLastError( 0 );
	GetEnvironmentVariableW( L"DXVK_CONFIG_FILE", NULL, 0 );
	bool bHasDXVKConfig = ( GetLastError() != ERROR_ENVVAR_NOT_FOUND );
	SetLastError( 0 );

	SetLastError( 0 );
	GetEnvironmentVariableW( L"BLACKMESAUI_DISABLE_INTEGRATED_QT", NULL, 0 );
	bool bDisableQt = bOldGameUI || ( GetLastError() != ERROR_ENVVAR_NOT_FOUND );
	SetLastError( 0 );

	bool bUseDXVK = !bDisableDXVK || bIsProton;
	bool bLoadLocalDXVK = bUseDXVK && !bIsProton;
	bool bAngleUseD3D9 = bForceUID3D9 || bUseDXVK;

#ifdef _WIN64
	const wchar_t *const pDxvkDir = L"bin\\thirdparty\\dxvk-windows-x86_64";
	const wchar_t *const pQtDir = L"bin\\thirdparty\\qt-5.9.x-windows-x86_64-msvc2013-angle";
#else
	const wchar_t *const pDxvkDir = L"bin\\thirdparty\\dxvk-windows-x86";
	const wchar_t *const pQtDir = L"bin\\thirdparty\\qt-5.9.x-windows-x86-msvc2013-angle";
#endif

	wchar_t szTemp[MAX_PATH];
	wchar_t szCanon[MAX_PATH];

	if ( bUseDXVK )
	{
		if ( !bHasDXVKConfig )
		{
			swprintf_s( szTemp, MAX_PATH, L"%ls\\%ls\\dxvk.conf", szBaseDir, pDxvkDir );
			pPathCanonicalizeW( szCanon, szTemp );
			SetEnvironmentVariableW( L"DXVK_CONFIG_FILE", szCanon );
		}

		SetEnvironmentVariableW( L"DISABLE_GAMEPP_LAYER", L"1" );
		SetEnvironmentVariableW( L"DISABLE_LAYER", L"1" );
		SetEnvironmentVariableW( L"DISABLE_MANGOHUD", L"1" );
		SetEnvironmentVariableW( L"DISABLE_RTSS_LAYER", L"1" );
		SetEnvironmentVariableW( L"DISABLE_SAMPLE_LAYER", L"1" );
		SetEnvironmentVariableW( L"DISABLE_VK_LAYER_bandicam_helper_1", L"1" );
		SetEnvironmentVariableW( L"DISABLE_VK_LAYER_GPUOpen_GRS", L"1" );
		SetEnvironmentVariableW( L"DISABLE_VK_LAYER_TENCENT_wegame_cross_overlay_1", L"1" );
		SetEnvironmentVariableW( L"DISABLE_VKBASALT", L"1" );
		SetEnvironmentVariableW( L"DISABLE_VULKAN_OBS_CAPTURE", L"1" );
		SetEnvironmentVariableW( L"DISABLE_VULKAN_OW_OBS_CAPTURE", L"1" );
		SetEnvironmentVariableW( L"VK_LAYER_bandicam_helper_DEBUG_1", L"1" );
	}

	if ( bLoadLocalDXVK )
	{
		SetLastError( 0 );
		GetEnvironmentVariableW( L"ENABLE_VK_LAYER_VALVE_steam_overlay_1", NULL, 0 );
		DWORD dwErr = GetLastError();
		SetLastError( 0 );
		if ( dwErr == ERROR_ENVVAR_NOT_FOUND )
		{
			SetEnvironmentVariableW( L"ENABLE_VK_LAYER_VALVE_steam_overlay_1", L"1" );
			SetLastError( 0 );
		}

		if ( CanUseNewDllDirectoryFunctions() )
		{
			LoadLibraryW( L"d3d11.dll" );
			SetLastError( 0 );
			LoadLibraryW( L"d3d10core.dll" );
			SetLastError( 0 );
			LoadLibraryW( L"dxgi.dll" );
			SetLastError( 0 );
		}

		swprintf_s( szTemp, MAX_PATH, L"%ls\\%ls", szBaseDir, pDxvkDir );
		pPathCanonicalizeW( szCanon, szTemp );
		AddDllDir( szCanon );

		if ( !CanUseNewDllDirectoryFunctions() )
		{
			swprintf_s( szTemp, MAX_PATH, L"%ls\\%ls\\d3d9.dll", szBaseDir, pDxvkDir );
			pPathCanonicalizeW( szCanon, szTemp );
			LoadLibraryW( szCanon );
		}
	}

	if ( !bDisableQt )
	{
		swprintf_s( szTemp, MAX_PATH, L"%ls\\%ls\\bin", szBaseDir, pQtDir );
		pPathCanonicalizeW( szCanon, szTemp );
		AddDllDir( szCanon );

		if ( !CanUseNewDllDirectoryFunctions() )
		{
			SetDllDirectoryW( szCanon );
		}

		wchar_t szEnvBuf[32767];
		swprintf_s( szEnvBuf, 32767, L"%ls\\%ls\\plugins\\platforms", szBaseDir, pQtDir );
		SetEnvironmentVariableW( L"QT_QPA_PLATFORM_PLUGIN_PATH", szEnvBuf );

		swprintf_s( szEnvBuf, 32767, L"%ls\\%ls\\plugins", szBaseDir, pQtDir );
		SetEnvironmentVariableW( L"QT_PLUGIN_PATH", szEnvBuf );

		swprintf_s( szEnvBuf, 32767, L"%ls\\%ls\\qml", szBaseDir, pQtDir );
		SetEnvironmentVariableW( L"QML2_IMPORT_PATH", szEnvBuf );

		SetEnvironmentVariableW( L"QT_OPENGL", L"angle" );
		SetEnvironmentVariableW( L"QT_ANGLE_PLATFORM", bAngleUseD3D9 ? L"d3d9" : L"d3d11" );
		SetEnvironmentVariableW( L"QML_DISABLE_DISK_CACHE", L"1" );
	}

	swprintf_s( szTemp, MAX_PATH, L"%ls\\bin", szBaseDir );
	pPathCanonicalizeW( szCanon, szTemp );
	AddDllDir( szCanon );

	pPathCanonicalizeW( szCanon, szBaseDir );
	AddDllDir( szCanon );

	SetDllSearchPaths();

	if ( !bDisableQt )
	{
		swprintf_s( szTemp, MAX_PATH, L"%ls\\%ls\\bin\\libEGL.dll", szBaseDir, pQtDir );
		pPathCanonicalizeW( szCanon, szTemp );
		LoadLibraryW( szCanon );

		swprintf_s( szTemp, MAX_PATH, L"%ls\\%ls\\bin\\libGLESv2.dll", szBaseDir, pQtDir );
		pPathCanonicalizeW( szCanon, szTemp );
		LoadLibraryW( szCanon );

		swprintf_s( szTemp, MAX_PATH, L"%ls\\%ls\\bin\\D3Dcompiler_47.dll", szBaseDir, pQtDir );
		pPathCanonicalizeW( szCanon, szTemp );
		LoadLibraryW( szCanon );
	}

	if ( bWin8OrGreater && !bDisablePowerThrottling )
	{
		HANDLE hProc = GetCurrentProcess();
		SetPriorityClass( hProc, ABOVE_NORMAL_PRIORITY_CLASS );
		SetThreadExecutionState( ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED );

		SetProcessInformation_t pSetProcessInformation = (SetProcessInformation_t)GetProcAddress( GetModuleHandleW( L"kernel32.dll" ), "SetProcessInformation" );
		if ( pSetProcessInformation )
		{
			BMS_PROCESS_POWER_THROTTLING_STATE throttling;
			throttling.Version = 1;
			throttling.ControlMask = 5;
			throttling.StateMask = 0;
			pSetProcessInformation( hProc, 4, &throttling, sizeof( throttling ) );
		}
	}

	swprintf_s( szTemp, MAX_PATH, L"%ls\\bin\\launcher.dll", szBaseDir );
	pPathCanonicalizeW( szCanon, szTemp );

	SetLastError( 0 );
	HMODULE hLauncher = LoadLibraryW( szCanon );
	DWORD dwErr = GetLastError();
	SetLastError( 0 );
	if ( !hLauncher )
	{
		ReportLauncherLoadError( dwErr );
		return 2;
	}

	SetLastError( 0 );
	LauncherMain_t main = (LauncherMain_t)GetProcAddress( hLauncher, "LauncherMain" );
	dwErr = GetLastError();
	SetLastError( 0 );
	if ( !main )
	{
		ReportLauncherLoadError( dwErr );
		return 2;
	}

	return main( hInstance, hPrevInstance, lpCmdLine, nCmdShow );
}
#line 144

#elif defined (POSIX)

#if defined( LINUX )

#include <fcntl.h>

#if defined( __i386__ )
#include <fpu_control.h>
#include <xmmintrin.h>

// The Linux launcher sets x87 double precision and resets SSE before main.
static void __attribute__((constructor)) InitDefaultFPUState()
{
	fpu_control_t control;
	_FPU_GETCW( control );
	unsigned int mxcsr = _mm_getcsr();
	printf( "%s: Old FPU Control Word - 0x%04X!\n", __func__, control );
	printf( "%s: Old MXCSR - 0x%08X!\n", __func__, mxcsr );

	control = ( _FPU_DEFAULT & ~_FPU_EXTENDED ) | _FPU_DOUBLE;
	_FPU_SETCW( control );
	_mm_setcsr( _MM_MASK_MASK );

	_FPU_GETCW( control );
	mxcsr = _mm_getcsr();
	printf( "%s: New FPU Control Word - 0x%04X!\n", __func__, control );
	printf( "%s: New MXCSR - 0x%08X!\n", __func__, mxcsr );
	printf( "%s: Done!\n", __func__ );
}
#endif

static bool IsDebuggerPresent( int time )
{
	// Need to get around the __wrap_open() stuff. Just find the open symbol
	// directly and use it...
	typedef int (open_func_t)( const char *pathname, int flags, mode_t mode );
	open_func_t *open_func = (open_func_t *)dlsym( RTLD_NEXT, "open" );

	if ( open_func )
	{
		for ( int i = 0; i < time; i++ )
		{
			int tracerpid = -1;

			int fd = (*open_func)( "/proc/self/status", O_RDONLY, S_IRUSR );
			if (fd >= 0)
			{
				char buf[ 4096 ];
				static const char tracerpid_str[] = "TracerPid:";

				const int len = read( fd, buf, sizeof(buf) - 1 );
				if ( len > 0 )
				{
					buf[ len ] = 0;

					const char *str = strstr( buf, tracerpid_str );
					tracerpid = str ? atoi( str + sizeof( tracerpid_str ) ) : -1;
				}

				close( fd );
			}

			if ( tracerpid > 0 )
				return true;

			sleep( 1 );
		}
	}

	return false;
}

static void WaitForDebuggerConnect( int argc, char *argv[], int time )
{
	for ( int i = 1; i < argc; i++ )
	{
		if ( strstr( argv[i], "-wait_for_debugger" ) )
		{
			printf( "\nArg -wait_for_debugger found.\nWaiting %dsec for debugger...\n", time );
			printf( "  pid = %d\n", getpid() );

			if ( IsDebuggerPresent( time ) )
				printf("Debugger connected...\n\n");

			break;
		}
	}
}

#else

static void WaitForDebuggerConnect( int argc, char *argv[], int time )
{
}

#endif // !LINUX

int main( int argc, char *argv[] )
{
#if defined( OSX )
	// Finder launches with cwd of $HOME. Load bin/ relative to this executable.
	char exePath[ MAX_PATH ];
	uint32_t exeSize = sizeof( exePath );
	if ( _NSGetExecutablePath( exePath, &exeSize ) == 0 )
	{
		char resolved[ MAX_PATH ];
		if ( realpath( exePath, resolved ) )
		{
			char *slash = strrchr( resolved, '/' );
			if ( slash )
			{
				*slash = '\0';
				chdir( resolved );
			}
		}
	}
#define LAUNCHER_DLL_EXT2(x) #x
#define LAUNCHER_DLL_EXT(x) LAUNCHER_DLL_EXT2(x)
	void *launcher = dlopen( "bin/launcher" LAUNCHER_DLL_EXT( _DLL_EXT ), RTLD_NOW );
#else
	void *launcher = dlopen( "bin/launcher" DLL_EXT_STRING, RTLD_NOW );
#endif
	if ( !launcher )
	{
#if defined( OSX )
		fprintf( stderr, "Failed to load bin/launcher" LAUNCHER_DLL_EXT( _DLL_EXT ) ": %s\n", dlerror() );
		return 1;
#else
		fprintf( stderr, "Failed to load the launcher\n" );
		return 0;
#endif
	}
	
	LauncherMain_t main = (LauncherMain_t)dlsym( launcher, "LauncherMain" );
	if ( !main )
	{
#if defined( OSX )
		fprintf( stderr, "Failed to find LauncherMain: %s\n", dlerror() );
		return 1;
#else
		fprintf( stderr, "Failed to load the launcher entry proc\n" );
		return 0;
#endif
	}

#if defined(__clang__) && !defined(OSX)
	// When building with clang we absolutely need the allocator to always
	// give us 16-byte aligned memory because if any objects are tagged as
	// being 16-byte aligned then clang will generate SSE instructions to move
	// and initialize them, and an allocator that does not respect the
	// contract will lead to crashes. On Linux we normally use the default
	// allocator which does not give us this alignment guarantee.
	// The google tcmalloc allocator gives us this guarantee.
	// Test the current allocator to make sure it gives us the required alignment.
	void* pointers[20];
	for (int i = 0; i < ARRAYSIZE(pointers); ++i)
	{
		void* p = malloc( 16 );
		pointers[ i ] = p;
		if ( ( (size_t)p ) & 0xF )
		{
			printf( "%p is not 16-byte aligned. Aborting.\n", p );
			printf( "Pass /define:CLANG to VPC to correct this.\n" );
			return -10;
		}
	}
	for (int i = 0; i < ARRAYSIZE(pointers); ++i)
	{
		if ( pointers[ i ] )
			free( pointers[ i ] );
	}

	if ( __has_feature(address_sanitizer) )
	{
		printf( "Address sanitizer is enabled.\n" );
	}
	else
	{
		printf( "No address sanitizer!\n" );
	}
#endif

	WaitForDebuggerConnect( argc, argv, 30 );

#if defined( OSX )
	int ret = main( argc, argv );
	// Same Steam IPC atexit race as dedicated_main: skip steamclient
	// destructors that race TSQueue_PopIntoFreeList on process exit.
	fflush( NULL );
	_exit( ret );
#else
	return main( argc, argv );
#endif
}

#else
#error
#endif // WIN32 || POSIX


#else // X360
//-----------------------------------------------------------------------------
// 360 Quick and dirty command line parsing. Returns true if key found,
// false otherwise. Caller can optionally get next argument.
//-----------------------------------------------------------------------------
bool ParseCommandLineArg( const char *pCmdLine, const char* pKey, char* pValueBuff = NULL, int valueBuffSize = 0 )
{
	int keyLen = (int)strlen( pKey );
	const char* pArg = pCmdLine;
	for ( ;; )
	{
		// scan for match
		pArg = strstr( (char*)pArg, pKey );
		if ( !pArg )
		{
			return false;
		}
		
		// found, but could be a substring
		if ( pArg[keyLen] == '\0' || pArg[keyLen] == ' ' )
		{
			// exact match
			break;
		}

		pArg += keyLen;
	}

	if ( pValueBuff )
	{
		// caller wants next token
		// skip past key and whitespace
		pArg += keyLen;
		while ( *pArg == ' ' )
		{
			pArg++;
		}

		int i;
		for ( i=0; i<valueBuffSize; i++ )
		{
			pValueBuff[i] = *pArg;
			if ( *pArg == '\0' || *pArg == ' ' )
				break;
			pArg++;
		}
		pValueBuff[i] = '\0';
	}
	
	return true;
}

//-----------------------------------------------------------------------------
// 360 Quick and dirty command line arg stripping.
//-----------------------------------------------------------------------------
void StripCommandLineArg( const char *pCmdLine, char *pNewCmdLine, const char *pStripArg )
{
	// cannot operate in place
	assert( pCmdLine != pNewCmdLine );

	int numTotal = strlen( pCmdLine ) + 1;
	const char* pArg = strstr( pCmdLine, pStripArg );
	if ( !pArg )
	{
		strcpy( pNewCmdLine, pCmdLine );
		return;
	}

	int numDiscard = strlen( pStripArg );
	while ( pArg[numDiscard] && ( pArg[numDiscard] != '-' && pArg[numDiscard] != '+' ) )
	{
		// eat whitespace up to the next argument
		numDiscard++;
	}

	memcpy( pNewCmdLine, pCmdLine, pArg - pCmdLine );
	memcpy( pNewCmdLine + ( pArg - pCmdLine ), (void*)&pArg[numDiscard], numTotal - ( pArg + numDiscard - pCmdLine  ) );

	// ensure we don't leave any trailing whitespace, occurs if last arg is stripped
	int len = strlen( pNewCmdLine );
	while ( len > 0 &&  pNewCmdLine[len-1] == ' ' )
	{
		len--;
	}
	pNewCmdLine[len] = '\0';
}

//-----------------------------------------------------------------------------
// 360 Conditional spew
//-----------------------------------------------------------------------------
void Spew( const char *pFormat, ... )
{
#if defined( _DEBUG )
	char	msg[2048];
	va_list	argptr;

	va_start( argptr, pFormat );
	vsprintf( msg, pFormat, argptr );
	va_end( argptr );

	OutputDebugString( msg );
#endif
}

//-----------------------------------------------------------------------------
// Adheres to possible xbox exclude paths in for -dvddev mode.
//-----------------------------------------------------------------------------
bool IsBinExcluded( const char *pRemotePath, bool *pExcludeAll )
{
	*pExcludeAll = false;
	bool bIsBinExcluded = false;

	// find optional exclusion file
	char szExcludeFile[MAX_PATH];
	sprintf( szExcludeFile, "%s\\xbox_exclude_paths.txt", pRemotePath );
	HANDLE hFile = CreateFile( szExcludeFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
	if ( hFile != INVALID_HANDLE_VALUE )
	{
		int len = GetFileSize( hFile, NULL );
		if ( len > 0 )
		{
			char *pBuffer = ( char *)malloc( len + 1 );
			memset( pBuffer, 0, len+1 );
			DWORD numBytesRead;
			if ( ReadFile( hFile, pBuffer, len, &numBytesRead, NULL ) )
			{
				strlwr( pBuffer );
				if ( strstr( pBuffer, "\"*\"" ) )
				{
					*pExcludeAll = true;
					bIsBinExcluded = true;
				}
				else if ( strstr( pBuffer, "\"\\bin\"" ) )
				{
					// override file either specifies an exclusion of the root or the bin directory
					bIsBinExcluded = true;
				}
			}
			free( pBuffer );
		}
		CloseHandle( hFile );
	}

	return bIsBinExcluded;
}

//-----------------------------------------------------------------------------
// Get the new entry point and command line
//-----------------------------------------------------------------------------
LauncherMain_t GetLaunchEntryPoint( char *pNewCommandLine )
{
	HMODULE		hModule;
	char		*pCmdLine;

	// determine source of our invocation, internal or external
	// a valid launch payload will have an embedded command line
	// command line could be from internal restart in dev or retail mode
	CXboxLaunch xboxLaunch;
	int payloadSize;
	unsigned int launchID;
	char *pPayload;
	bool bInternalRestart = xboxLaunch.GetLaunchData( &launchID, (void**)&pPayload, &payloadSize );
	if ( !bInternalRestart || !payloadSize || launchID != VALVE_LAUNCH_ID )
	{
		// launch is not ours
		if ( launchID == LAUNCH_DATA_DEMO_ID )
		{
			// data is a demo blob, not ready to handle yet, so ignore
		}

		// could be first time, get command line from system
		pCmdLine = GetCommandLine();
		if ( !stricmp( pCmdLine, "\"default.xex\"" ) )
		{
			// matches retail xex and no arguments, mut be first time retail launch
			pCmdLine = "default.xex -dvd";
#if defined( _MEMTEST )
			pCmdLine = "default.xex -dvd +mat_picmip 2";
#endif
		}
	}
	else
	{
		// get embedded command line from payload
		pCmdLine = pPayload;
	}

	int launchFlags = xboxLaunch.GetLaunchFlags();
#if !defined( _CERT )
	if ( launchFlags & LF_ISDEBUGGING )
	{
		while ( !DmIsDebuggerPresent() )
		{
		}

		Sleep( 1000 );
		Spew( "Resuming debug session.\n" );
	}
#endif

	if ( launchID == VALVE_LAUNCH_ID )
	{
		// unforunately, the xbox erases its internal store upon first fetch
		// must re-establish it so the payload that contains other data (past command line) can be accessed by the game
		// the launch data will be owned by tier0 and supplied to game
		xboxLaunch.SetLaunchData( pPayload, payloadSize, launchFlags );
	}

	// The 360 has no paths and therefore the xex must reside in the same location as the dlls.
	// Only the xex must reside locally, on the box, but the dlls can be mounted from the remote share.
	// Resolve all known implicitly loaded dlls to be explicitly loaded now to allow their remote location.
	const char *pImplicitDLLs[] =
	{
		"tier0_360.dll",
		"vstdlib_360.dll",
		"vxbdm_360.dll",

		// last slot reserved, as dynamic, used to determine which application gets launched
		"???"
	};

	// Corresponds to pImplicitDLLs. A dll load failure is only an error if that dll is tagged as required.
	const bool bDllRequired[] = 
	{
		true,	// tier0
		true,	// vstdlib
		false,	// vxbdm
		true,	// ???
	};

	char gameName[32];
	bool bDoChooser = false;
	if ( !ParseCommandLineArg( pCmdLine, "-game", gameName, sizeof( gameName ) ) )
	{
		// usage of remote share requires a game (default to hl2) 
		// remote share mandates an absolute game path which is detected by the host
		strcpy( gameName, "hl2" );
		bDoChooser = true;
	}
	else
	{
		// sanitize a possible absolute game path back to expected game name
		char *pSlash = strrchr( gameName, '\\' );
		if ( pSlash )
		{
			memcpy( gameName, pSlash+1, strlen( pSlash+1 )+1 );
		}
	}

	char shareName[32];
	if ( !ParseCommandLineArg( pCmdLine, "-share", shareName, sizeof( shareName ) ) )
	{
		// usage of remote share requires a share name for the game folder (default to game) 
		strcpy( shareName, "game" );
	}

	if ( ( xboxLaunch.GetLaunchFlags() & LF_EXITFROMGAME ) && !( xboxLaunch.GetLaunchFlags() & LF_GAMERESTART ) )
	{
		// exiting from a game back to chooser
		bDoChooser = true;
	}

	// If we're restarting from an invite, we're funneling into TF2
	if ( launchFlags & LF_INVITERESTART )
	{
		strcpy( gameName, "tf" );
		bDoChooser = false;
	}

	// resolve which application gets launched
	if ( bDoChooser )
	{
		// goto high level 1 of N game selector
		pImplicitDLLs[ARRAYSIZE( pImplicitDLLs )-1] = "AppChooser_360.dll"; 
	}
	else
	{
		pImplicitDLLs[ARRAYSIZE( pImplicitDLLs )-1] = "launcher_360.dll";
	}

	// the base path is the where the game is predominantly anchored
	char basePath[128];
	// a remote path is for development mode only, on the host pc
	char remotePath[128];

#if !defined( _CERT )
	if ( !ParseCommandLineArg( pCmdLine, "-dvd" ) )
	{
		// development mode only, using host pc
		// auto host name detection can be overriden via command line
		char hostName[32];
		if ( !ParseCommandLineArg( pCmdLine, "-host", hostName, sizeof( hostName ) ) )
		{
			// auto detect, the 360 machine name must be <HostPC>_360
			DWORD length = sizeof( hostName );
			HRESULT hr = DmGetXboxName( hostName, &length );
			if ( hr != XBDM_NOERR )
			{
				Spew( "FATAL: Could not get xbox name: %s\n", hostName );
				return NULL;
			}
			char *p = strstr( hostName, "_360" );
			if ( !p )
			{
				Spew( "FATAL: Xbox name must be <HostPC>_360\n" );
				return NULL;
			}
			*p = '\0';
		}

		sprintf( remotePath, "net:\\smb\\%s\\%s", hostName, shareName );

		// network remote shares seem to be buggy, but always manifest as the gamedir being unaccessible
		// validate now, otherwise longer wait until process eventually fails
		char szFullPath[MAX_PATH];
		WIN32_FIND_DATA findData;
		sprintf( szFullPath, "%s\\%s\\*.*", remotePath, gameName );
		HANDLE hFindFile = FindFirstFile( szFullPath, &findData );
		if ( hFindFile == INVALID_HANDLE_VALUE )
		{
			Spew( "*******************************************************************\n" );
			Spew( "FATAL: Access to remote share '%s' on host PC lost. Forcing cold reboot.\n", szFullPath );
			Spew( "FATAL: After reboot completes to dashboard, restart application.\n" );
			Spew( "*******************************************************************\n" );
			DmRebootEx( DMBOOT_COLD, NULL, NULL, NULL );
			return NULL;
		}
		FindClose( hFindFile );
	}
#endif

	char *searchPaths[2];
	searchPaths[0] = basePath;
	int numSearchPaths = 1;

	bool bExcludeAll = false;
	bool bAddRemotePath = false;

	if ( ParseCommandLineArg( pCmdLine, "-dvd" ) )
	{
		// game runs from dvd only 
		strcpy( basePath, "d:" );
	}
	else if ( ParseCommandLineArg( pCmdLine, "-dvddev" ) )
	{
		// dvd development, game runs from dvd and can fall through to access remote path
		// check user configuration for possible \bin exclusion from Xbox HDD
		strcpy( basePath, "d:" );
		
		if ( IsBinExcluded( remotePath, &bExcludeAll ) )
		{
			searchPaths[0] = remotePath;
			numSearchPaths = 1;
		}
		else
		{
			searchPaths[0] = basePath;
			searchPaths[1] = remotePath;
			numSearchPaths = 2;
		}

		if ( bExcludeAll )
		{
			// override, user has excluded everything, game runs from remote path only
			strcpy( basePath, remotePath );
		}
		else
		{
			// -dvddev appends a -remote <remotepath> for the filesystem to detect
			bAddRemotePath = true;
		}
	}
	else
	{
		// game runs from remote path only
		strcpy( basePath, remotePath );
	}

	// load all the dlls specified
	char dllPath[MAX_PATH];
	for ( int i=0; i<ARRAYSIZE( pImplicitDLLs ); i++ )
	{
		hModule = NULL;
		for ( int j = 0; j < numSearchPaths; j++ )
		{
			sprintf( dllPath, "%s\\bin\\%s", searchPaths[j], pImplicitDLLs[i] );
			hModule = LoadLibrary( dllPath );
			if ( hModule )
			{
				break;
			}
		}
		if ( !hModule && bDllRequired[i] )
		{
			Spew( "FATAL: Failed to load dll: '%s'\n", dllPath );
			return NULL;
		}
	}

	char cleanCommandLine[512];
	char tempCommandLine[512];
	StripCommandLineArg( pCmdLine, tempCommandLine, "-basedir" );
	StripCommandLineArg( tempCommandLine, cleanCommandLine, "-game" );

	if ( bAddRemotePath )
	{
		// the remote path is only added for -dvddev mode
		StripCommandLineArg( cleanCommandLine, tempCommandLine, "-remote" );
		sprintf( cleanCommandLine, "%s -remote %s", tempCommandLine, remotePath );
	}

	// set the alternate command line
	sprintf( pNewCommandLine, "%s -basedir %s -game %s\\%s", cleanCommandLine, basePath, basePath, gameName );

	// the 'main' export is guaranteed to be at ordinal 1
	// the library is already loaded, this just causes a lookup that will resolve against the shortname
	const char *pLaunchDllName = pImplicitDLLs[ARRAYSIZE( pImplicitDLLs )-1];
	hModule = LoadLibrary( pLaunchDllName );
	LauncherMain_t main = (LauncherMain_t)GetProcAddress( hModule, (LPSTR)1 );
	if ( !main )
	{
		Spew( "FATAL: 'LauncherMain' entry point not found in %s\n", pLaunchDllName );
		return NULL;
	}

	return main;
}

//-----------------------------------------------------------------------------
// 360 Application Entry Point.
//-----------------------------------------------------------------------------
VOID __cdecl main()
{
	char newCmdLine[512];
	LauncherMain_t newMain = GetLaunchEntryPoint( newCmdLine );
	if ( newMain )
	{
		// 360 has no concept of instances, spoof one 
		newMain( (HINSTANCE)1, (HINSTANCE)0, (LPSTR)newCmdLine, 0 );
	}
}
#endif

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: info_observer_menu, and the generator for the multiplayer map background images. The server command
//			bm_generate_menu_images (info_observer_menu.cpp) moves every player through the map's
//			info_observer_menu entities, and this file writes one picture for each of them to
//			materials/vgui/multiplayer/map_backgrounds/<map>_<observerid><suffix>.
//
//=============================================================================//

#include "cbase.h"
#include "cdll_client_int.h"
#include "iviewrender.h"
#include "view_shared.h"
#include "filesystem.h"
#include "ivtex.h"
#include "tier2/fileutils.h"
#include "bitmap/tgawriter.h"
#include "materialsystem/imaterialsystem.h"
#include "tier1/utlstring.h"
#include <vgui/ISurface.h>
#include <vgui_controls/Controls.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

unsigned char *ResizeImageRGBA( int nDestWide, int nDestTall, int nSrcWide, int nSrcTall, unsigned char *pSrc );

// 1 while the generator exists. Turns off the dynamic light manager (init_0238).
ConVar bm_generating_menu_images( "bm_generating_menu_images", "0", FCVAR_HIDDEN );

class C_InfoObserverMenu : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_InfoObserverMenu, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	virtual void Spawn()
	{
		BaseClass::Spawn();
	}
};

IMPLEMENT_CLIENTCLASS_DT( C_InfoObserverMenu, DT_InfoObserverMenu, CInfoObserverMenu )
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( info_observer_menu, C_InfoObserverMenu );

// Only the picture for the current screen's shape is made: run the command once at 4:3, 16:9 and 16:10
static const char *s_pszAspectSuffix[] =
{
	"",
	"_widescreen",
	"_widescreen_16_10",
};

struct CVTexModule
{
	CVTexModule()
	{
		m_pVTex = NULL;
		m_hModule = g_pFullFileSystem->LoadModule( "vtex_dll" );
		if ( m_hModule )
		{
			CreateInterfaceFn factory = Sys_GetFactory( m_hModule );
			if ( factory )
				m_pVTex = (IVTex *)factory( IVTEX_VERSION_STRING, NULL );
		}
		if ( !m_pVTex )
			ConMsg( "Can't load vtex_dll.dll\n" );
	}

	~CVTexModule()
	{
		g_pFullFileSystem->UnloadModule( m_hModule );
	}

	inline void RunVTex( const char *pszTXTPath );

	CSysModule *m_hModule;
	IVTex *m_pVTex;
};

static void *VTexFileSystemFactory( const char *pName, int *pReturnCode )
{
	if ( !V_stricmp( pName, FILESYSTEM_INTERFACE_VERSION ) )
		return g_pFullFileSystem;
	return NULL;
}

#ifdef _MSC_VER
static FORCEINLINE int GetScreenAspectRatio()
#else
static inline int GetScreenAspectRatio()
#endif
{
	int nWide, nTall;
	vgui::surface()->GetScreenSize( nWide, nTall );
	float flRatio = (float)nWide / (float)nTall;
	if ( flRatio >= 1.7f && flRatio <= 1.9f )
		return 1;
	else if ( flRatio >= 1.5f && flRatio < 1.7f )
		return 2;
	return 0;
}

class C_LoadingScreenGenerator : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_LoadingScreenGenerator, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_LoadingScreenGenerator()
	{
		m_nID = 0;
		bm_generating_menu_images.SetValue( 1 );
	}

	~C_LoadingScreenGenerator()
	{
		bm_generating_menu_images.SetValue( 0 );
	}

	virtual void OnDataChanged( DataUpdateType_t updateType )
	{
		BaseClass::OnDataChanged( updateType );

		if ( m_bSwitch || m_nID == -1 )
			return;

		GenerateImage( GetScreenAspectRatio() );
	}

	inline void WriteVMT( const CUtlString &strMaterialDir, const CUtlString &strBaseName );
	void GenerateImage( int nAspect );

	int				m_nID;
	Vector			m_vPos;
	QAngle			m_vAng;
	bool			m_bSwitch;
	CVTexModule		m_VTexModule;
};

IMPLEMENT_CLIENTCLASS_DT( C_LoadingScreenGenerator, DT_LoadingScreenGenerator, CLoadingScreenGenerator )
	RecvPropVector( RECVINFO( m_vPos ) ),
	RecvPropVector( RECVINFO( m_vAng ) ),
	RecvPropInt( RECVINFO( m_nID ) ),
	RecvPropInt( RECVINFO( m_bSwitch ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( blackmesa_loading_screen_generator, C_LoadingScreenGenerator );

static int NextPowerOfTwo( int n )
{
	int nPow2 = 1;
	while ( nPow2 < n )
		nPow2 *= 2;
	return nPow2;
}

void C_LoadingScreenGenerator::GenerateImage( int nAspect )
{
	CUtlString strMapName( engine->GetLevelName() );
	strMapName = strMapName.GetBaseFilename();
	strMapName = strMapName.StripExtension();

	CUtlString strSrcDir = CUtlString( "" ) + "materialsrc\\vgui\\multiplayer\\map_backgrounds";
	CUtlString strBaseName = CUtlString( "" ) + strMapName + "_" + m_nID + s_pszAspectSuffix[nAspect];
	CUtlString strTGA = strBaseName + ".tga";
	CUtlString strTXT = strBaseName + ".txt";
	CUtlString strVMT = strBaseName + ".vmt";

	Msg( "Generating %s\n", strTGA.Get() );

	CViewSetup viewSetup = *view->GetPlayerViewSetup();
	CMatRenderContextPtr pRenderContext( materials );

#ifdef _MSC_VER
	switch ( nAspect )
	{
	case 1:
		viewSetup.fov = 115.66f;
		break;
	case 2:
		viewSetup.fov = 110.1f;
		break;
	default:
		viewSetup.fov = 100.0f;
		break;
	}
#else
	float flFov = 100.0f;
	if ( nAspect == 1 )
		flFov = 115.66f;
	else if ( nAspect == 2 )
		flFov = 110.1f;
	viewSetup.fov = flFov;
#endif

	float flAspectRatios[] = { 1.3333f, 1.7777f, 1.6f };
	viewSetup.angles = m_vAng;
	viewSetup.origin = m_vPos;
	float flAspect = flAspectRatios[nAspect];

	int nOldWidth = viewSetup.width;
	int nOldHeight = viewSetup.height;
	viewSetup.height = RoundFloatToInt( viewSetup.width / flAspect );
	if ( viewSetup.height > nOldHeight )
	{
		viewSetup.height = nOldHeight;
		viewSetup.width = RoundFloatToInt( viewSetup.height * flAspect );
		if ( viewSetup.width > nOldWidth )
			Error( "Failed to generate a texture smaller than the screen\n" );
	}

	clientdll->RenderView( viewSetup, VIEW_CLEAR_COLOR | VIEW_CLEAR_DEPTH | VIEW_CLEAR_FULL_TARGET, 0 );

	unsigned char *pImage = new unsigned char[ viewSetup.width * viewSetup.height * 4 ];
	pRenderContext->ReadPixels( 0, 0, viewSetup.width, viewSetup.height, pImage, IMAGE_FORMAT_RGBA8888 );
	for ( int i = 0; i < viewSetup.width * viewSetup.height; i++ )
		pImage[i * 4 + 3] = 255;

	int nPow2Wide = NextPowerOfTwo( viewSetup.width );
	int nPow2Tall = NextPowerOfTwo( viewSetup.height );

	unsigned char *pResized = ResizeImageRGBA( nPow2Wide, nPow2Tall, viewSetup.width, viewSetup.height, pImage );

	CUtlString strTGAPath = strSrcDir + "\\" + strTGA;
	filesystem->CreateDirHierarchy( strSrcDir.Get() );
	TGAWriter::WriteTGAFile( strTGAPath.Get(), nPow2Wide, nPow2Tall, IMAGE_FORMAT_RGBA8888, pResized, nPow2Wide * 4 );

	CUtlString strMaterialDir = CUtlString( "" ) + "vgui\\multiplayer\\map_backgrounds";
	WriteVMT( strMaterialDir, strBaseName );

	CUtlString strTXTPath = strSrcDir + "\\" + strTXT;
	const char *pszTXT = strTXTPath.Get();
	FileHandle_t hTXT = filesystem->Open( pszTXT, "w" );
	if ( hTXT )
	{
		filesystem->Write( "\"nonice\" \"1\"\n\"nolod\" \"1\"\n\"nomip\" \"1\"\n\"clamps\" \"1\"\n\"clampt\" \"1\"", 62, hTXT );
		filesystem->Close( hTXT );
	}

	m_VTexModule.RunVTex( strTXTPath.Get() );

	// The source files are only needed by vtex
	filesystem->RemoveFile( strTGAPath.Get() );
	filesystem->RemoveFile( strTXTPath.Get() );

	delete[] pImage;
	delete[] pResized;
}

inline void C_LoadingScreenGenerator::WriteVMT( const CUtlString &strMaterialDir, const CUtlString &strBaseName )
{
	CUtlString strMaterialPath = CUtlString( "" ) + "materials\\" + strMaterialDir;
	filesystem->CreateDirHierarchy( strMaterialPath.Get() );
	CUtlString strVMTPath = strMaterialPath + "\\" + strBaseName + ".vmt";
	CUtlString strOldVMTPath = strMaterialPath + "\\" + strBaseName + ".vmt";
	filesystem->RemoveFile( strOldVMTPath.Get() );

	FileHandle_t hVMT = filesystem->Open( strVMTPath.Get(), "w" );
	if ( hVMT )
	{
		CUtlString strBaseTexture = CUtlString( "" ) + "\"$basetexture\" \"" + strMaterialDir + "\\" + strBaseName + "\"\n";
		filesystem->Write( "\"UnlitGeneric\"\n{", 16, hVMT );
		filesystem->Write( strBaseTexture.Get(), strBaseTexture.Length(), hVMT );
		filesystem->Write( "\"$vertexalpha\" 1\n\"$gammaColorRead\" \"1\"\n\"$linearWrite\" \"1\"\n\"$ignorez\" \"1\"\n}", 74, hVMT );
		filesystem->Close( hVMT );
	}
}

inline void CVTexModule::RunVTex( const char *pszTXTPath )
{
	if ( !m_pVTex )
	{
		Warning( "Tried to call VTex with NULL pointer!\n" );
	}
	else
	{
		char szContentPath[512];
		GetModContentSubdirectory( pszTXTPath, szContentPath, sizeof( szContentPath ) );
		char *argv[64];
		int iArg = 0;
		argv[iArg++] = "";
		argv[iArg++] = "-quiet";
		argv[iArg++] = "-UseStandardError";
		argv[iArg++] = szContentPath;
		m_pVTex->VTex( VTexFileSystemFactory, engine->GetGameDirectory(), iArg, argv );
	}
}

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( C_InfoObserverMenu ) == 0x68c, "retail entity factory size" );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( C_LoadingScreenGenerator ) == 0x6b4, "retail entity factory size" );
#endif

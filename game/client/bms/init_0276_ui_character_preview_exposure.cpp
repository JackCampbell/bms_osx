//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: player model preview drawn over BlackMesaUI's multiplayer menus
//
//=============================================================================//

#include "cbase.h"
#include "bms_proxyui_characterpreview.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "materialsystem/itexture.h"
#include "istudiorender.h"
#include "datacache/imdlcache.h"
#include "studio.h"
#include "filesystem.h"
#include "tier1/fmtstr.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

struct CharacterPreviewLight_t
{
	Vector m_vecDirection;
	Vector m_vecColor;
};

static CharacterPreviewLight_t s_PreviewLights[] =
{
	{ Vector( 1.0f, -0.6f, -0.8f ), Vector( 0.6f, 0.57f, 0.51f ) },
	{ Vector( 1.0f, 0.8f, -0.2f ), Vector( 0.12f, 0.14f, 0.17f ) },
	{ Vector( -1.0f, 0.5f, -0.5f ), Vector( 0.33f, 0.35f, 0.39f ) },
};

ConVar ui_character_preview_exposure( "ui_character_preview_exposure", "1", 0, "Brightness of the model on the multiplayer character page." );

static KeyValues *s_pCharacterManifest = NULL;

void ProxyUICharacterPreview::PostPaint3D( IMatRenderContext *pRenderContext )
{
	pRenderContext->ClearColor4ub( 0, 0, 0, (unsigned char)( m_flOpacity * 255.0f + 0.5f ) );
	pRenderContext->ClearBuffersObeyStencilEx( false, true, false );
	pRenderContext->SetCascadedShadowMapping( m_bSavedCascadedShadowMapping );
	pRenderContext->SetToneMappingScaleLinear( Vector( 1.0f, 1.0f, 1.0f ) );
	pRenderContext->FogMode( m_nSavedFogMode );
}

void ProxyUICharacterPreview::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	SetBackgroundColor( 17, 17, 17 );
}

void ProxyUICharacterPreview::Paint()
{
	if ( m_flOpacity <= 0.0f )
		return;

	SetBackgroundColor( Color( 17, 17, 17, (int)( m_flOpacity * 255.0f + 0.5f ) ) );

	CMatRenderContextPtr pRenderContext( materials );
	Vector vecSavedScale = pRenderContext->GetToneMappingScaleLinear();
	pRenderContext->SetToneMappingScaleLinear( Vector( 1.0f, 1.0f, 1.0f ) );

	bool bModelChanged = m_bModelChanged;
	MaterialLock_t hLock = NULL;
	if ( bModelChanged )
		hLock = materials->Lock();

	BaseClass::Paint();

	if ( bModelChanged )
	{
		materials->Unlock( hLock );
		m_bModelChanged = false;
	}

	pRenderContext->SetToneMappingScaleLinear( vecSavedScale );
}

KeyValues *ProxyUI_GetCharacterManifest()
{
	if ( !s_pCharacterManifest )
	{
		KeyValues *pManifest = new KeyValues( "playermodel_manifest.txt" );
		if ( !pManifest->LoadFromFile( filesystem, "scripts/playermodel_manifest.txt", "MOD" ) )
		{
			Warning( "Failed to open scripts/playermodel_manifest.txt\n" );
			pManifest->deleteThis();
			return NULL;
		}
		s_pCharacterManifest = pManifest;
	}
	return s_pCharacterManifest;
}

void ProxyUI_ReleaseCharacterPreviewData()
{
	if ( s_pCharacterManifest )
	{
		s_pCharacterManifest->deleteThis();
		s_pCharacterManifest = NULL;
	}
}

KeyValues *ProxyUI_FindCharacter( const char *pName )
{
	KeyValues *pManifest = ProxyUI_GetCharacterManifest();
	if ( !pManifest || !pName )
		return NULL;

	for ( KeyValues *pCharacter = pManifest->GetFirstTrueSubKey(); pCharacter; pCharacter = pCharacter->GetNextTrueSubKey() )
	{
		if ( !V_stricmp( pCharacter->GetName(), pName ) )
			return pCharacter;
	}
	return NULL;
}

int ProxyUI_GetCharacterSkinCount( KeyValues *pCharacter )
{
	if ( !pCharacter )
		return 1;

	int nSkins = 1;
	MDLHandle_t hMDL = mdlcache->FindMDL( pCharacter->GetString( "model", "models/error.mdl" ) );
	if ( !mdlcache->IsErrorModel( hMDL ) )
	{
		studiohdr_t *pStudioHdr = mdlcache->GetStudioHdr( hMDL );
#ifdef _MSC_VER
		if ( pStudioHdr )
		{
			nSkins = pStudioHdr->numskinfamilies;
			if ( nSkins < 1 )
				nSkins = 1;
		}
#else
		if ( pStudioHdr && pStudioHdr->numskinfamilies > 0 )
			nSkins = pStudioHdr->numskinfamilies;
#endif
	}
	mdlcache->Release( hMDL );
	return nSkins;
}

ProxyUICharacterPreview::ProxyUICharacterPreview( vgui::Panel *pParent ) : BaseClass( pParent, "ProxyUICharacterPreview" ),
	m_nSkin( -1 ),
	m_flYaw( 180.0f ),
	m_bModelChanged( false ),
	m_flOpacity( 1.0f ),
	m_bSavedCascadedShadowMapping( false ),
	m_nSavedFogMode( MATERIAL_FOG_NONE )
{
	SetVisible( false );
	SetMouseInputEnabled( false );
	SetKeyBoardInputEnabled( false );
	SetBackgroundColor( 17, 17, 17 );

	static const char *s_pszEnvCubemap = "engine/cubemapdefault";
	static const char *s_pszHDREnvCubemap = "engine/cubemapdefault.hdr";
	m_EnvCubemap.Init( s_pszEnvCubemap, TEXTURE_GROUP_CUBE_MAP );
	m_HDREnvCubemap.Init( s_pszHDREnvCubemap, TEXTURE_GROUP_CUBE_MAP );
}

void ProxyUICharacterPreview::Hide()
{
	SetVisible( false );
}

void ProxyUICharacterPreview::SetOpacity( float flOpacity )
{
	m_flOpacity = clamp( flOpacity, 0.0f, 1.0f );
}

void ProxyUICharacterPreview::SetupLights( IMatRenderContext *pRenderContext )
{
	matrix3x4_t cameraToWorld;
	ComputeCameraTransform( &cameraToWorld );

	Vector vecForward, vecLeft, vecUp;
	MatrixGetColumn( cameraToWorld, 0, vecForward );
	MatrixGetColumn( cameraToWorld, 1, vecLeft );
	MatrixGetColumn( cameraToWorld, 2, vecUp );

	LightDesc_t lights[ ARRAYSIZE( s_PreviewLights ) ];
	for ( int i = 0; i < 3; i++ )
	{
		const Vector &dir = s_PreviewLights[i].m_vecDirection;
#ifdef _MSC_VER
		Vector vecDir = vecForward * dir.x + vecLeft * dir.y + vecUp * dir.z;
		VectorNormalize( vecDir );
		lights[i].InitDirectional( vecDir, s_PreviewLights[i].m_vecColor );
#else
		lights[i].InitDirectional( ( vecForward * dir.x + vecLeft * dir.y + vecUp * dir.z ).Normalized(), s_PreviewLights[i].m_vecColor );
#endif
		pRenderContext->SetLight( i, lights[i] );
	}

	LightDesc_t disabled;
	disabled.m_Type = MATERIAL_LIGHT_DISABLE;
	for ( int i = ARRAYSIZE( s_PreviewLights ); i < g_pMaterialSystemHardwareConfig->MaxNumLights(); ++i )
	{
		pRenderContext->SetLight( i, disabled );
	}

	Vector4D ambientCube[6];
	for ( int i = 0; i < 6; ++i )
	{
		float flAmbient = 0.05f;
		if ( i == 4 )
			flAmbient = 0.07f;
		else if ( i == 5 )
			flAmbient = 0.025f;
		ambientCube[i].Init( flAmbient, flAmbient, flAmbient, 1.0f );
	}

	pRenderContext->SetAmbientLightCube( ambientCube );
	g_pStudioRender->SetLocalLights( ARRAYSIZE( s_PreviewLights ), lights );
	g_pStudioRender->SetAmbientLightColors( ambientCube );
}

void ProxyUICharacterPreview::PrePaint3D( IMatRenderContext *pRenderContext )
{
	m_bSavedCascadedShadowMapping = pRenderContext->IsCascadedShadowMapping();
	m_nSavedFogMode = pRenderContext->GetFogMode();
	pRenderContext->SetGBufferMode( (GPU_GBUFFER_MODES_TYPE_T)2 );
	pRenderContext->SetCascadedShadowMapping( false );

	float flExposure = ui_character_preview_exposure.GetFloat();
	float flScale = ( 0.0f > flExposure ) ? 0.0f : flExposure;
	pRenderContext->SetToneMappingScaleLinear( Vector( flScale, flScale, flScale ) );
	pRenderContext->FogMode( MATERIAL_FOG_NONE );

	ITexture *pCubemap = g_pMaterialSystemHardwareConfig->GetHDRType() == HDR_TYPE_NONE ? m_EnvCubemap : m_HDREnvCubemap;
	if ( pCubemap && !pCubemap->IsError() )
	{
		pRenderContext->BindLocalCubemap( pCubemap, Vector( -32768.0f, -32768.0f, -32768.0f ) );
	}

	SetupLights( pRenderContext );
}

void ProxyUICharacterPreview::UpdateCamera()
{
	int w, h;
	GetSize( w, h );
	if ( w <= 0 || h <= 0 )
		return;

#ifdef _MSC_VER
	float flHeight = 72.0f;
	if ( m_RootMDL.m_MDL.GetMDL() != MDLHANDLE_INVALID )
	{
		studiohdr_t *pStudioHdr = mdlcache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() );
		if ( pStudioHdr )
		{
			float flHullHeight = pStudioHdr->hull_max.z - pStudioHdr->hull_min.z;
			if ( flHullHeight > 1.0f )
				flHeight = flHullHeight;
		}
	}

	flHeight *= 0.5f;
	float flFOV = RAD2DEG( 2.0f * atan( flHeight * 1.12f * w / h / 128.0f ) );
	SetCameraFOV( flFOV );
	SetCameraOffset( Vector( -128.0f, 0.0f, flHeight ) );
#else
	float flHeight = 72.0f;
	float flCenter = 36.0f;
	if ( m_RootMDL.m_MDL.GetMDL() != MDLHANDLE_INVALID )
	{
		studiohdr_t *pStudioHdr = mdlcache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() );
		if ( pStudioHdr )
		{
			float flHullHeight = pStudioHdr->hull_max.z - pStudioHdr->hull_min.z;
			if ( flHullHeight > 1.0f )
			{
				flHeight = flHullHeight;
				flCenter = flHullHeight * 0.5f;
			}
		}
	}

	float flFOV = RAD2DEG( 2.0f * atan( (float)w * 0.56f * flHeight / (float)h / 128.0f ) );
	SetCameraFOV( flFOV );
	SetCameraOffset( Vector( -128.0f, 0.0f, flCenter ) );
#endif
	SetCameraPositionAndAngles( vec3_origin, QAngle( 0.0f, m_flYaw, 0.0f ) );
}

static inline studiohdr_t *GetRootStudioHdr( CMDL &mdl )
{
	return mdlcache->GetStudioHdr( mdl.GetMDL() );
}

int ProxyUICharacterPreview::LookupSequence( const char *pActivityName )
{
	if ( m_RootMDL.m_MDL.GetMDL() == MDLHANDLE_INVALID )
		return 0;

	CStudioHdr studioHdr( GetRootStudioHdr( m_RootMDL.m_MDL ), mdlcache );
	if ( studioHdr.IsValid() )
	{
		int nCount = studioHdr.GetNumSeq();
		for ( int i = 0; i < nCount; ++i )
		{
			if ( !strcmp( pActivityName, studioHdr.pSeqdesc( i ).pszActivityName() ) )
				return i;
		}
	}
	return 0;
}

void ProxyUICharacterPreview::SetModel( const char *pName, int nSkin )
{
	bool bModelChanged = V_stricmp( m_ModelName.Get(), pName ) != 0;
	m_ModelName = pName;
	m_nSkin = nSkin;

	KeyValues *pCharacter = ProxyUI_FindCharacter( pName );
	if ( !pCharacter )
	{
		SetMDL( MDLHANDLE_INVALID );
		ClearMergeMDLs();
		return;
	}

	const char *pModel = pCharacter->GetString( "model", "models/error.mdl" );
	if ( bModelChanged )
	{
		KeyValues *pPreview = pCharacter->FindKey( "preview" );
		SetMDL( pModel );

		SetSequence( LookupSequence( pPreview ? pPreview->GetString( "body_activity", "ACT_BMMP_IDLE_CROWBAR" ) : "ACT_BMMP_IDLE_CROWBAR" ) );
		ClearMergeMDLs();
		const char *pWeapon = pPreview ? pPreview->GetString( "weapon", "" ) : "";

		if ( pWeapon[0] )
			SetMergeMDL( pWeapon );

		m_bModelChanged = true;
	}

	if ( m_RootMDL.m_MDL.GetMDL() == MDLHANDLE_INVALID )
		return;

	studiohdr_t *pStudioHdr = mdlcache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() );
	int nNumSkins = pStudioHdr ? pStudioHdr->numskinfamilies : 1;
	int nMaxSkin = Max( 0, nNumSkins - 1 );
	nSkin = clamp( nSkin, 0, nMaxSkin );
	SetSkin( nSkin );
	ResetBodygroups();

	KeyValues *pOverrides = pCharacter->FindKey( "bodygroup_overrides" );
	KeyValues *pSkinOverrides = pOverrides ? pOverrides->FindKey( CFmtStr( "%d", nSkin ) ) : NULL;
	if ( pSkinOverrides )
	{
		for ( KeyValues *pGroup = pSkinOverrides->GetFirstSubKey(); pGroup; pGroup = pGroup->GetNextKey() )
		{
			int iGroup = FindBodygroupByName( pGroup->GetName() );
			if ( iGroup >= 0 )
				SetBodygroup( iGroup, pGroup->GetInt() );
		}
	}

	if ( strstr( pModel, "mp_guard.mdl" ) )
	{
		int iGroup = FindBodygroupByName( "chest" );
		if ( iGroup >= 0 )
			SetBodygroup( iGroup, 1 );
	}
}

void ProxyUICharacterPreview::Show( const char *pModel, int nSkin, float flYaw, int x, int y, int w, int h )
{
	SetBounds( x, y, w, h );
	if ( V_stricmp( m_ModelName.Get(), pModel ) || m_nSkin != nSkin )
		SetModel( pModel, nSkin );
	m_flYaw = flYaw;
	UpdateCamera();
	SetVisible( true );
}

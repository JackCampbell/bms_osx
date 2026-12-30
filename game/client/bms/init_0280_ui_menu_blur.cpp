//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: root panel that hosts BlackMesaUI: forwards input, owns the shareable texture the
//			external UI renders into, blurs the game behind the in-game menu
//
//=============================================================================//

#include "cbase.h"
#include "bms_proxyui.h"
#include "bms_proxyui_characterpreview.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include <vgui/ISurface.h>
#include <vgui/IInput.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ProxyUIRootPanel *s_pRootPanel = NULL;

ProxyUIRootPanel::~ProxyUIRootPanel()
{
	vgui::ISurface *pSurface = BMSGameUI()->GetSurface();
	if ( m_nTextureID != -1 )
	{
		pSurface->DestroyTextureID( m_nTextureID );
		m_nTextureID = -1;
	}
}

void ProxyUIRootPanel::OnCursorMoved( int x, int y )
{
	BaseClass::OnCursorMoved( x, y );
	if ( m_pExternalUI )
		m_pExternalUI->onCursorMoved( x, y );
}

void ProxyUIRootPanel::OnMousePressed( vgui::MouseCode code )
{
	BaseClass::OnMousePressed( code );
	if ( m_pExternalUI )
		m_pExternalUI->onMousePressed( code );
}

void ProxyUIRootPanel::OnMouseDoublePressed( vgui::MouseCode code )
{
	BaseClass::OnMouseDoublePressed( code );
	if ( m_pExternalUI )
		m_pExternalUI->onMouseDoublePressed( code );
}

void ProxyUIRootPanel::OnMouseReleased( vgui::MouseCode code )
{
	BaseClass::OnMouseReleased( code );
	if ( m_pExternalUI )
		m_pExternalUI->onMouseReleased( code );
}

void ProxyUIRootPanel::OnMouseWheeled( int delta )
{
	BaseClass::OnMouseWheeled( delta );
	if ( m_pExternalUI )
		m_pExternalUI->onMouseWheeled( delta );
}

void ProxyUIRootPanel::OnKeyCodePressed( vgui::KeyCode code )
{
	BaseClass::OnKeyCodePressed( code );
	if ( m_pExternalUI )
		m_pExternalUI->onKeyCodePressed( code );
}

void ProxyUIRootPanel::OnKeyCodeReleased( vgui::KeyCode code )
{
	BaseClass::OnKeyCodeReleased( code );
	if ( m_pExternalUI )
		m_pExternalUI->onKeyCodeReleased( code );
}

void ProxyUIRootPanel::OnKeyTyped( wchar_t unichar )
{
	BaseClass::OnKeyTyped( unichar );
	if ( m_pExternalUI )
		m_pExternalUI->onKeyTyped( unichar );
}

void ProxyUIRootPanel::SetKeyBoardInputEnabled( bool state )
{
	BaseClass::SetKeyBoardInputEnabled( state );
}

void ProxyUIRootPanel::SetMouseInputEnabled( bool state )
{
	BaseClass::SetMouseInputEnabled( state );
	if ( state )
	{
		int x, y;
		BMSGameUI()->GetInput()->GetCursorPos( x, y );
		OnCursorMoved( x, y );
	}
}

CON_COMMAND( ui_reload, "Reload the user interface." )
{
	if ( s_pRootPanel )
		s_pRootPanel->Reload();
}

ConVar ui_theme( "ui_theme", "default", FCVAR_ARCHIVE, "The active visual theme for the user interface" );
ConVar ui_menu_blur( "ui_menu_blur", "1", FCVAR_ARCHIVE, "Blur the game behind the in-game menu" );

static inline int NextPowerOfTwo( int n )
{
	if ( n < 0 )
		n = 0;
	n--;
	n |= n >> 1;
	n |= n >> 2;
	n |= n >> 4;
	n |= n >> 8;
	return n + 1;
}

void GetScreenSizes( int *pWide, int *pTall, int *pTextureWide, int *pTextureTall )
{
	int nWide = 0, nTall = 0;
	BMSGameUI()->GetSurface()->GetScreenSize( nWide, nTall );
	*pWide = nWide;
	*pTall = nTall;
	if ( pTextureWide )
		*pTextureWide = NextPowerOfTwo( nWide );
	if ( pTextureTall )
		*pTextureTall = NextPowerOfTwo( nTall );
}

ProxyUIRootPanel::ProxyUIRootPanel() : BaseClass( NULL, "ProxyUIRootPanel" )
{
	m_nTextureID = -1;
	m_hShareableTexture = 0;
	m_nTextureWide = 0;
	m_nTextureTall = 0;
	m_bKeyCapture = false;
	m_pExternalUI = NULL;
	m_pCharacterPreview = NULL;
	m_bBackgroundBlur = false;
	m_flBackgroundBlur = 0.0f;

	MakePopup( false, false );
	SetProportional( true, 1 );
	SetPaintBackgroundEnabled( false );
	SetBgColor( Color( 255, 255, 255, 0 ) );
	SetBounds( 0, 0, 1280, 720 );
	SetPaintBorderEnabled( false );
	SetPaintEnabled( true );
	SetPostChildPaintEnabled( true );
	SetVisible( true );
}

ProxyUIRootPanel *GetProxyUIRootPanel()
{
	if ( !s_pRootPanel )
		s_pRootPanel = new ProxyUIRootPanel();
	return s_pRootPanel;
}

void ProxyUIRootPanel::Update( float flFrameTime )
{
	IVEngineClient *pEngine = BMSGameUI()->GetEngine();
	// Fades in over 0.15 s and goes at once. Only over a real level, not over the main menu's background map.
	if ( m_bBackgroundBlur && ui_menu_blur.GetBool() && pEngine->IsInGame() && !pEngine->IsDrawingLoadingImage() && !pEngine->IsLevelMainMenuBackground() )
	{
		float flBlur = m_flBackgroundBlur + flFrameTime / 0.15f;
		m_flBackgroundBlur = MIN( 1.0f, flBlur );
	}
	else
	{
		m_flBackgroundBlur = 0.0f;
	}

	if ( m_bKeyCapture )
	{
		ButtonCode_t code = BUTTON_CODE_INVALID;
		if ( BMSGameUI()->GetEngine()->CheckDoneKeyTrapping( code ) )
		{
			CancelKeyCapture();
			m_pExternalUI->onKeyCaptured( code );
		}
	}
}

void ProxyUIRootPanel::UpdateTexture()
{
	vgui::ISurface *pSurface = BMSGameUI()->GetSurface();

	int nWide, nTextureWide, nTall, nTextureTall;
	GetScreenSizes( &nWide, &nTall, &nTextureWide, &nTextureTall );
	if ( m_nTextureWide == nWide && m_nTextureTall == nTall )
		return;

	if ( m_nTextureID != -1 )
	{
		pSurface->DestroyTextureID( m_nTextureID );
		m_nTextureID = -1;
	}
	m_nTextureID = pSurface->CreateNewTextureID( true, true );

	int nSize = nTextureWide * nTextureTall * 4;
	unsigned char *pData = new unsigned char[nSize];
	memset( pData, 0, nSize );
	pSurface->DrawSetTextureRGBAEx( m_nTextureID, pData, nTextureWide, nTextureTall, IMAGE_FORMAT_RGBA8888 );
	delete[] pData;

	m_nTextureWide = nWide;
	m_nTextureTall = nTall;
	m_hShareableTexture = (uintp)pSurface->GetTextureShareableHandle( m_nTextureID );
	m_pExternalUI->setShareableTextureHandle( m_hShareableTexture, nWide, nTall );
	SetSize( nWide, nTall );
}

void ProxyUIRootPanel::SetExternalUI( IProxyExternalUI *pExternalUI )
{
	if ( m_pExternalUI )
		return;

	m_pExternalUI = pExternalUI;
	UpdateTexture();
}

void ProxyUIRootPanel::SetBackgroundBlur( bool bEnabled )
{
	m_bBackgroundBlur = bEnabled;
}

static IMaterial *s_pFadeBlur = NULL;
static IMaterial *s_pDownsample = NULL;
static IMaterial *s_pBlurX = NULL;
static IMaterial *s_pBlurY = NULL;
static ITexture *s_pFullFrameFB = NULL;
static ITexture *s_pSmallFB0 = NULL;
static ITexture *s_pSmallFB1 = NULL;

// Shrinks the frame to _rt_SmallFB0 and blurs it twice with the bloom materials, then draws it back over the game.
void ProxyUIRootPanel::PaintBackgroundBlur()
{
	if ( m_flBackgroundBlur < 1.0f / 16384.0f )
		return;

	if ( !s_pFadeBlur )
	{
		s_pDownsample = materials->FindMaterial( "dev/downsample", TEXTURE_GROUP_OTHER );
		s_pDownsample->IncrementReferenceCount();
		s_pBlurX = materials->FindMaterial( "dev/blurfilterx_nohdr", TEXTURE_GROUP_OTHER );
		s_pBlurX->IncrementReferenceCount();
		s_pBlurY = materials->FindMaterial( "dev/blurfiltery_nohdr", TEXTURE_GROUP_OTHER );
		s_pBlurY->IncrementReferenceCount();
		s_pFadeBlur = materials->FindMaterial( "dev/fade_blur", TEXTURE_GROUP_OTHER );
		s_pFadeBlur->IncrementReferenceCount();
		s_pFullFrameFB = materials->FindTexture( "_rt_FullFrameFB", TEXTURE_GROUP_RENDER_TARGET );
		s_pSmallFB0 = materials->FindTexture( "_rt_SmallFB0", TEXTURE_GROUP_RENDER_TARGET );
		s_pSmallFB1 = materials->FindTexture( "_rt_SmallFB1", TEXTURE_GROUP_RENDER_TARGET );
	}

	CMatRenderContextPtr pRenderContext( materials );
	pRenderContext->CopyRenderTargetToTextureEx( s_pFullFrameFB, 0, NULL, NULL );

	int nFullWide = s_pFullFrameFB->GetActualWidth();
	int nFullTall = s_pFullFrameFB->GetActualHeight();
	int nSmallWide = s_pSmallFB0->GetActualWidth();
	int nSmallTall = s_pSmallFB0->GetActualHeight();

	pRenderContext->PushRenderTargetAndViewport( s_pSmallFB0, 0, 0, nSmallWide, nSmallTall );
	pRenderContext->DrawScreenSpaceRectangle( s_pDownsample, 0, 0, nSmallWide, nSmallTall,
		0, 0, nSmallWide - 1, nSmallTall - 1, nSmallWide, nSmallTall );
	pRenderContext->PopRenderTargetAndViewport();

	IMaterialVar *pVar = s_pBlurY->FindVar( "$bloomamount", NULL );
	float flBloom = pVar->GetFloatValue();
	pVar->SetFloatValue( 1.0f );
	for ( int i = 0; i < 2; i++ )
	{
		pRenderContext->PushRenderTargetAndViewport( s_pSmallFB1, 0, 0, nSmallWide, nSmallTall );
		pRenderContext->DrawScreenSpaceRectangle( s_pBlurX, 0, 0, nSmallWide, nSmallTall,
			0, 0, nSmallWide - 1, nSmallTall - 1, nSmallWide, nSmallTall );
		pRenderContext->PopRenderTargetAndViewport();

		pRenderContext->PushRenderTargetAndViewport( s_pSmallFB0, 0, 0, nSmallWide, nSmallTall );
		pRenderContext->DrawScreenSpaceRectangle( s_pBlurY, 0, 0, nSmallWide, nSmallTall,
			0, 0, nSmallWide - 1, nSmallTall - 1, nSmallWide, nSmallTall );
		pRenderContext->PopRenderTargetAndViewport();
	}
	pVar->SetFloatValue( flBloom );

	pVar = s_pFadeBlur->FindVar( "$c0_x", NULL );
	pVar->SetFloatValue( powf( m_flBackgroundBlur, 0.7f ) );
	pVar = s_pFadeBlur->FindVar( "$c1_x", NULL );
	pVar->SetFloatValue( 0.0f );
	pRenderContext->DrawScreenSpaceRectangle( s_pFadeBlur, 0, 0, nFullWide, nFullTall,
		0, 0, nFullWide - 1, nFullTall - 1, nFullWide, nFullTall );

	pRenderContext->ClearColor4ub( 0, 0, 0, 0 );
	pRenderContext->PushRenderTargetAndViewport( s_pSmallFB0, 0, 0, nSmallWide, nSmallTall );
	pRenderContext->ClearBuffers( true, false );
	pRenderContext->PopRenderTargetAndViewport();
	pRenderContext->PushRenderTargetAndViewport( s_pSmallFB1, 0, 0, nSmallWide, nSmallTall );
	pRenderContext->ClearBuffers( true, false );
	pRenderContext->PopRenderTargetAndViewport();

	BMSGameUI()->GetSurface()->DrawSetTexture( -1 );
}

void ProxyUIRootPanel::Paint()
{
	vgui::ISurface *pSurface = BMSGameUI()->GetSurface();

	PaintBackgroundBlur();
	UpdateTexture();

	uintp hShareableTexture = (uintp)pSurface->GetTextureShareableHandle( m_nTextureID );
	bool bChanged = m_hShareableTexture != hShareableTexture;
	if ( bChanged )
	{
		int nWide = 0, nTall = 0;
		BMSGameUI()->GetSurface()->GetScreenSize( nWide, nTall );
		m_hShareableTexture = hShareableTexture;
		m_pExternalUI->setShareableTextureHandle( hShareableTexture, nWide, nTall );
	}

	if ( m_pExternalUI->requiresImageDataUpdate() )
		m_pExternalUI->requestImageData();

	if ( m_pExternalUI->isInitialized() )
	{
		int nWide, nTall;
		pSurface->DrawGetTextureSize( m_nTextureID, nWide, nTall );
		pSurface->DrawSetColor( Color( 255, 255, 255, 255 ) );
		pSurface->DrawSetTexture( m_nTextureID );
		pSurface->DrawTexturedRect( 0, nTall, nWide, 0 );
	}

	pSurface->DrawSetTexture( -1 );
}

void ProxyUIRootPanel::RequestKeyCapture()
{
	if ( m_bKeyCapture )
		return;

	m_bKeyCapture = true;
	RequestFocus();
	BMSGameUI()->GetInput()->SetMouseFocus( GetVPanel() );
	BMSGameUI()->GetInput()->SetMouseCapture( GetVPanel() );
	BMSGameUI()->GetEngine()->StartKeyTrapMode();
}

void ProxyUIRootPanel::CancelKeyCapture()
{
	if ( !m_bKeyCapture )
		return;

	m_bKeyCapture = false;
	BMSGameUI()->GetInput()->SetMouseFocus( NULL );
	RequestFocus();
	BMSGameUI()->GetInput()->SetMouseCapture( GetVPanel() );
}

unsigned int ProxyUIRootPanel::CompareExchangeShareableTextureLock( unsigned int nExchange, unsigned int nComparand )
{
#if defined( _MSC_VER ) && defined( _M_IX86 )
	return BMSGameUI()->GetSurface()->CompareExchangeShareableTextureLock( m_nTextureID, nExchange, nComparand );
#else
	return BMSGameUI()->GetSurface()->CompareExchangeTextureShareableLock( m_nTextureID, nExchange, nComparand );
#endif
}

unsigned int ProxyUIRootPanel::LoadShareableTextureLock()
{
#if defined( _MSC_VER ) && defined( _M_IX86 )
	return BMSGameUI()->GetSurface()->LoadShareableTextureLock( m_nTextureID );
#else
	return BMSGameUI()->GetSurface()->LoadTextureShareableLock( m_nTextureID );
#endif
}

void ProxyUIRootPanel::ShowCharacterPreview( const char *pModel, int nSkin, float flYaw, int x, int y, int w, int h )
{
	if ( !m_pCharacterPreview )
		m_pCharacterPreview = new ProxyUICharacterPreview( this );
	m_pCharacterPreview->Show( pModel, nSkin, flYaw, x, y, w, h );
}

void ProxyUIRootPanel::SetCharacterPreviewOpacity( float flOpacity )
{
	if ( !m_pCharacterPreview )
		m_pCharacterPreview = new ProxyUICharacterPreview( this );
	m_pCharacterPreview->SetOpacity( flOpacity );
}

void ProxyUIRootPanel::HideCharacterPreview()
{
	if ( m_pCharacterPreview )
		m_pCharacterPreview->Hide();
}

void ProxyUIRootPanel::Reload()
{
	if ( !m_pExternalUI )
		return;

	BMSGameUI()->StopAllAmbientSounds();
	if ( m_pCharacterPreview )
		m_pCharacterPreview->Hide();
	m_bBackgroundBlur = false;
	ProxyUI_ReleaseCharacterPreviewData();
	m_pExternalUI->reload();
}

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( ProxyUIRootPanel ) == 0x184, "retail operator new size" );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( ProxyUICharacterPreview ) == 0xcbc, "retail operator new size" );
#endif

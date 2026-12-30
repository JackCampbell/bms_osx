//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Render thread side of the UI instance
//
//===========================================================================//

#if defined( _WIN32 ) && defined( _M_IX86 )
// MSVC emits Qt imports in declaration order. Include these before the project headers.
#include <QGuiApplication>
#include <QDebug>
#include <QThread>
#include <QQuickRenderControl>
#include <QtMath>
#endif

#include "BlackMesaUIRenderer.h"
#include "BlackMesaUI.h"
#include "IProxyUIEngineClient.h"

#include <QCoreApplication>
#include <QThread>
#include <QtMath>
#include <QDateTime>
#include <QDebug>
#include <QVector2D>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOffscreenSurface>
#include <QQuickWindow>
#include <QQuickRenderControl>
#include <math.h>
#ifdef Q_OS_WIN
#include <QGuiApplication>
#include <qpa/qplatformnativeinterface.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <intrin.h>
#endif

static const QEvent::Type INITIALIZE = QEvent::Type( QEvent::User + 1 );
static const QEvent::Type RENDER = QEvent::Type( QEvent::User + 2 );
static const QEvent::Type CLEANUP = QEvent::Type( QEvent::User + 3 );

static const unsigned int SHAREABLE_TEXTURE_LOCK_UI = 0x21d;	// 0 is free, 0x4c7 the material system

static const GLfloat g_attributeUVArray[] =
{
	0.0f, 0.0f,
	0.0f, 1.0f,
	1.0f, 0.0f,
	0.0f, 1.0f,
	1.0f, 0.0f,
	1.0f, 1.0f,
};

static const GLfloat g_attributePositionArray[] =
{
	-1.0f, -1.0f,
	-1.0f, 1.0f,
	1.0f, -1.0f,
	-1.0f, 1.0f,
	1.0f, -1.0f,
	1.0f, 1.0f,
};

void BlackMesaUIRenderer::requestInitialization( IProxyUIEngineClient *pEngineClient )
{
	m_pEngineClient = pEngineClient;
	QCoreApplication::postEvent( this, new QEvent( INITIALIZE ) );
}

void BlackMesaUIRenderer::requestRender()
{
	QCoreApplication::postEvent( this, new QEvent( RENDER ) );
}

void BlackMesaUIRenderer::requestCleanup()
{
	QCoreApplication::postEvent( this, new QEvent( CLEANUP ) );
}

void BlackMesaUIRenderer::initialize()
{
	m_context->makeCurrent( m_surface );
	m_renderControl->initialize( m_context );
}

#if defined( Q_OS_WIN ) && !defined( _WIN64 )
Q_ALWAYS_INLINE void BlackMesaUIRenderer::releaseExternalFramebuffer( QOpenGLFunctions *f )
{
	if ( m_externalFramebuffer )
	{
		f->glBindFramebuffer( GL_FRAMEBUFFER, 0 );
		f->glBindRenderbuffer( GL_RENDERBUFFER, 0 );
		f->glBindTexture( GL_TEXTURE_2D, m_sharedTexture );
		eglReleaseTexImage( m_eglDisplay, m_eglSurface, EGL_BACK_BUFFER );
		f->glBindTexture( GL_TEXTURE_2D, 0 );
		f->glDeleteTextures( 1, &m_sharedTexture );
		eglDestroySurface( m_eglDisplay, m_eglSurface );
		f->glDeleteRenderbuffers( 1, &m_externalRenderbuffer );
		f->glDeleteFramebuffers( 1, &m_externalFramebuffer );
		m_eglSurface = nullptr;
		m_sharedTexture = 0;
		m_externalRenderbuffer = 0;
		m_externalFramebuffer = 0;
	}
}
#endif

void BlackMesaUIRenderer::cleanup()
{
	if ( !m_context->makeCurrent( m_surface ) )
	{
		qWarning() << "Failed To Make Context Current During Cleanup";
#ifdef PLATFORM_64BITS
		m_cond.wakeOne();
#endif
		return;
	}

	QOpenGLFunctions *f = m_context->functions();

	m_renderControl->invalidate();

	if ( m_internalFramebuffer )
	{
		f->glBindFramebuffer( GL_FRAMEBUFFER, 0 );
		f->glBindRenderbuffer( GL_RENDERBUFFER, 0 );
		f->glBindTexture( GL_TEXTURE_2D, 0 );
		f->glDeleteTextures( 1, &m_internalTexture );
		f->glDeleteRenderbuffers( 1, &m_internalRenderbuffer );
		f->glDeleteFramebuffers( 1, &m_internalFramebuffer );
		m_internalTexture = 0;
		m_internalRenderbuffer = 0;
		m_internalFramebuffer = 0;
	}

#if defined( Q_OS_WIN ) && !defined( _WIN64 )
	releaseExternalFramebuffer( f );
#else
	if ( m_externalFramebuffer )
	{
		f->glBindFramebuffer( GL_FRAMEBUFFER, 0 );
		f->glBindRenderbuffer( GL_RENDERBUFFER, 0 );
		f->glDeleteRenderbuffers( 1, &m_externalRenderbuffer );
		f->glDeleteFramebuffers( 1, &m_externalFramebuffer );
		m_externalRenderbuffer = 0;
		m_externalFramebuffer = 0;
	}
#endif

#if defined( Q_OS_WIN ) && defined( _WIN64 )
	releaseSharedSurface();
#endif
	m_context->doneCurrent();
	m_context->moveToThread( QCoreApplication::instance()->thread() );

	m_cond.wakeOne();
}

bool BlackMesaUIRenderer::ensureInternalFramebufferObject()
{
	QOpenGLFunctions *f = m_context->functions();

	bool unchanged = true;
	if ( m_width != m_internalWidth || m_height != m_internalHeight )
	{
		if ( m_internalFramebuffer )
		{
			f->glBindFramebuffer( GL_FRAMEBUFFER, 0 );
			f->glBindRenderbuffer( GL_RENDERBUFFER, 0 );
			f->glBindTexture( GL_TEXTURE_2D, 0 );
			f->glDeleteTextures( 1, &m_internalTexture );
			f->glDeleteRenderbuffers( 1, &m_internalRenderbuffer );
			f->glDeleteFramebuffers( 1, &m_internalFramebuffer );
			m_internalTexture = 0;
			m_internalRenderbuffer = 0;
			m_internalFramebuffer = 0;
		}

		f->glGenTextures( 1, &m_internalTexture );
		f->glGenRenderbuffers( 1, &m_internalRenderbuffer );
		f->glGenFramebuffers( 1, &m_internalFramebuffer );

		f->glBindTexture( GL_TEXTURE_2D, m_internalTexture );
		f->glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT );
		f->glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT );
		f->glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
		f->glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
#ifdef Q_OS_WIN
		// ANGLE uses the GLES 2.0 unsized internal format.
		const GLint format = GL_RGBA;
#else
		const GLint format = GL_RGBA8;
#endif
		f->glTexImage2D( GL_TEXTURE_2D, 0, format, uiRoundUpPowerOfTwo( m_width ), uiRoundUpPowerOfTwo( m_height ), 0, GL_RGBA, GL_UNSIGNED_BYTE, 0 );
		f->glBindTexture( GL_TEXTURE_2D, 0 );

		f->glBindRenderbuffer( GL_RENDERBUFFER, m_internalRenderbuffer );
		f->glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, uiRoundUpPowerOfTwo( m_width ), uiRoundUpPowerOfTwo( m_height ) );
		f->glBindRenderbuffer( GL_RENDERBUFFER, 0 );

		f->glBindFramebuffer( GL_FRAMEBUFFER, m_internalFramebuffer );
		f->glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_internalTexture, 0 );
		f->glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_internalRenderbuffer );
		f->glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_internalRenderbuffer );
		f->glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT );
		f->glBindFramebuffer( GL_FRAMEBUFFER, 0 );

		m_quickWindow->setRenderTarget( m_internalFramebuffer, QSize( uiRoundUpPowerOfTwo( m_width ), uiRoundUpPowerOfTwo( m_height ) ) );

		m_internalWidth = m_width;
		m_internalHeight = m_height;
		unchanged = false;
	}

	return unchanged;
}

#if defined( Q_OS_WIN ) && defined( _WIN64 )
void BlackMesaUIRenderer::releaseSharedSurface()
{
	if ( m_eglSurface )
	{
		eglReleaseTexImage( m_eglDisplay, m_eglSurface, EGL_BACK_BUFFER );
		eglDestroySurface( m_eglDisplay, m_eglSurface );
		m_eglSurface = nullptr;
	}
	if ( m_sharedTexture )
	{
		m_context->functions()->glDeleteTextures( 1, &m_sharedTexture );
		m_sharedTexture = 0;
	}
	m_lastExternalTexture = 0;
}
#endif

bool BlackMesaUIRenderer::ensureExternalFramebufferObject()
{
	QOpenGLFunctions *f = m_context->functions();

	bool unchanged = true;
	if ( m_externalTexture != m_lastExternalTexture )
	{
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
		releaseExternalFramebuffer( f );

		qDebug() << qPrintable( QString( "EGL Vendor: %1" ).arg( eglQueryString( m_eglDisplay, EGL_VENDOR ) ) );
		qDebug() << qPrintable( QString( "EGL Version: %1" ).arg( eglQueryString( m_eglDisplay, EGL_VERSION ) ) );
		qDebug() << qPrintable( QString( "EGL Extensions: %1" ).arg( eglQueryString( m_eglDisplay, EGL_EXTENSIONS ) ) );
		qDebug() << qPrintable( QString( "m_eglClientBuffer = 0x%1, m_renderTargetWidth = %2, m_renderTargetHeight = %3" )
			.arg( m_externalTexture, 0, 16 ).arg( m_width ).arg( m_height ) );

		const EGLint attributes[] = {
			EGL_WIDTH, uiRoundUpPowerOfTwo( m_width ), EGL_HEIGHT, uiRoundUpPowerOfTwo( m_height ),
			EGL_TEXTURE_FORMAT, EGL_TEXTURE_RGBA, EGL_TEXTURE_TARGET, EGL_TEXTURE_2D, EGL_NONE
		};
		if ( m_externalTexture )
		{
			m_eglSurface = eglCreatePbufferFromClientBuffer( m_eglDisplay, EGL_D3D_TEXTURE_2D_SHARE_HANDLE_ANGLE,
				reinterpret_cast<EGLClientBuffer>( m_externalTexture ), m_eglConfig, attributes );
		}

		const EGLint error = eglGetError();
		qDebug() << qPrintable( QString( "eglErrorValue = 0x%1, m_eglSurface = 0x%2" )
			.arg( error, 0, 16 ).arg( reinterpret_cast<quintptr>( m_eglSurface ), 0, 16 ) );

		if ( m_eglSurface )
		{
			f->glGenTextures( 1, &m_sharedTexture );
			f->glGenRenderbuffers( 1, &m_externalRenderbuffer );
			f->glGenFramebuffers( 1, &m_externalFramebuffer );

			f->glBindTexture( GL_TEXTURE_2D, m_sharedTexture );
			f->glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT );
			f->glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT );
			f->glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
			f->glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
			eglBindTexImage( m_eglDisplay, m_eglSurface, EGL_BACK_BUFFER );
			f->glBindTexture( GL_TEXTURE_2D, 0 );

			f->glBindRenderbuffer( GL_RENDERBUFFER, m_externalRenderbuffer );
			f->glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, uiRoundUpPowerOfTwo( m_width ), uiRoundUpPowerOfTwo( m_height ) );
			f->glBindRenderbuffer( GL_RENDERBUFFER, 0 );

			f->glBindFramebuffer( GL_FRAMEBUFFER, m_externalFramebuffer );
			f->glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_sharedTexture, 0 );
			f->glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_externalRenderbuffer );
			f->glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_externalRenderbuffer );
			f->glBindFramebuffer( GL_FRAMEBUFFER, 0 );
		}
#else
		if ( m_externalFramebuffer )
		{
			f->glBindFramebuffer( GL_FRAMEBUFFER, 0 );
			f->glBindRenderbuffer( GL_RENDERBUFFER, 0 );
			f->glDeleteRenderbuffers( 1, &m_externalRenderbuffer );
			f->glDeleteFramebuffers( 1, &m_externalFramebuffer );
			m_externalRenderbuffer = 0;
			m_externalFramebuffer = 0;
		}

#ifdef Q_OS_WIN
		releaseSharedSurface();
		if ( !m_externalTexture )
			return false;
		QPlatformNativeInterface *native = QGuiApplication::platformNativeInterface();
		if ( !native )
			return false;
		m_eglDisplay = native->nativeResourceForContext( "eglDisplay", m_context );
		EGLConfig config = native->nativeResourceForContext( "eglConfig", m_context );
		if ( !config || !m_eglDisplay )
			return false;
		const EGLint attributes[] = {
			EGL_WIDTH, uiRoundUpPowerOfTwo( m_width ), EGL_HEIGHT, uiRoundUpPowerOfTwo( m_height ),
			EGL_TEXTURE_FORMAT, EGL_TEXTURE_RGBA, EGL_TEXTURE_TARGET, EGL_TEXTURE_2D, EGL_NONE
		};
		m_eglSurface = eglCreatePbufferFromClientBuffer( m_eglDisplay, EGL_D3D_TEXTURE_2D_SHARE_HANDLE_ANGLE,
			reinterpret_cast<EGLClientBuffer>( m_externalTexture ), config, attributes );
		if ( !m_eglSurface )
		{
			qWarning() << "Cannot import shared texture" << eglGetError() << eglQueryString( m_eglDisplay, EGL_VENDOR );
			return false;
		}
		f->glGenTextures( 1, &m_sharedTexture );
		f->glBindTexture( GL_TEXTURE_2D, m_sharedTexture );
		if ( !eglBindTexImage( m_eglDisplay, m_eglSurface, EGL_BACK_BUFFER ) )
		{
			releaseSharedSurface();
			return false;
		}
		f->glBindTexture( GL_TEXTURE_2D, 0 );
#endif
		f->glGenRenderbuffers( 1, &m_externalRenderbuffer );
		f->glGenFramebuffers( 1, &m_externalFramebuffer );

		f->glBindRenderbuffer( GL_RENDERBUFFER, m_externalRenderbuffer );
		f->glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, uiRoundUpPowerOfTwo( m_width ), uiRoundUpPowerOfTwo( m_height ) );
		f->glBindRenderbuffer( GL_RENDERBUFFER, 0 );

		f->glBindFramebuffer( GL_FRAMEBUFFER, m_externalFramebuffer );
#ifdef Q_OS_MAC
		// Under -metal (tometal) the engine's texture is an IOSurface, which GL binds only as a rectangle
		// texture; BlackMesaUIInstance marks those names with the top bit.
		f->glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, ( m_externalTexture & 0x80000000u ) ? 0x84F5 /* GL_TEXTURE_RECTANGLE */ : GL_TEXTURE_2D,
			m_externalTexture & 0x7FFFFFFFu, 0 );
#elif defined( Q_OS_WIN )
		f->glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_sharedTexture, 0 );
#else
		f->glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_externalTexture, 0 );
#endif
		f->glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_externalRenderbuffer );
		f->glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_externalRenderbuffer );
		f->glBindFramebuffer( GL_FRAMEBUFFER, 0 );
#endif

		m_lastExternalTexture = m_externalTexture;
		unchanged = false;
	}

	return unchanged;
}

void BlackMesaUIRenderer::aboutToQuit()
{
	QMutexLocker lock( &m_quitMutex );
	m_quit = true;
}

// Yields to other threads more often the longer the wait lasts.
static inline void spinWait( unsigned int &spinCount )
{
	const unsigned int remaining = 0x10000u - qMin( 0xffffu, spinCount );
	unsigned int yieldInterval = ( 1u << ( 31u ^ qCountLeadingZeroBits( remaining ) ) ) >> 1;
	yieldInterval = qMax( 1u, yieldInterval );
#if defined( _MSC_VER )
	_mm_pause();
#elif defined( __i386__ ) || defined( __x86_64__ )
	__asm__ __volatile__( "pause" );
#elif defined( __aarch64__ )
	__asm__ __volatile__( "yield" );
#endif
	if ( spinCount % yieldInterval == 0 )
		QThread::usleep( 0 );
	++spinCount;
}

// Draws the QML scene into a texture of our own, then copies it to the texture the game paints the menu with. Both are
// the screen size rounded up to powers of two. If the material system holds the game's texture for 200 ms, the copy is
// skipped and the previous menu picture stays up for this frame.
void BlackMesaUIRenderer::render( QMutexLocker *lock )
{
	QOpenGLFunctions *f = m_context->functions();

	if ( Q_UNLIKELY( m_bNeedsBlitProgram ) )
	{
		if ( !m_context->makeCurrent( m_surface ) )
		{
			qWarning() << "Failed To Make Context Current On Render Thread";
#ifdef PLATFORM_64BITS
			m_cond.wakeOne();
#endif
			return;
		}

		m_blitProgram = QSharedPointer<QOpenGLShaderProgram>( new QOpenGLShaderProgram );
		m_blitProgram->addCacheableShaderFromSourceFile( QOpenGLShader::Vertex, ":/GLSL/BlitFrameBufferVertexShader.glsl" );
		m_blitProgram->addCacheableShaderFromSourceFile( QOpenGLShader::Fragment, ":/GLSL/BlitFrameBufferFragmentShader.glsl" );
		m_blitProgram->bindAttributeLocation( "attributePosition", 0 );
		m_blitProgram->bindAttributeLocation( "attributeUV", 1 );
		m_blitProgram->link();
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
		QPlatformNativeInterface *native = QGuiApplication::platformNativeInterface();
		m_eglDisplay = native->nativeResourceForContext( "eglDisplay", m_context );
		m_eglConfig = native->nativeResourceForContext( "eglConfig", m_context );
#endif
		m_bNeedsBlitProgram = false;
	}

	ensureInternalFramebufferObject();

	m_renderControl->sync();
	m_cond.wakeOne();

#ifdef Q_OS_MAC
	// Qt Quick's batch renderer can inherit a color-mask/blend state from the
	// shared engine context on CGL. Translucent QML fills then write RGB with
	// alpha left at 0, so the console/dialog skrim never composites.
	f->glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
	f->glDisable( GL_DEPTH_TEST );
	f->glEnable( GL_BLEND );
	f->glBlendFunc( GL_ONE, GL_ONE_MINUS_SRC_ALPHA );
	f->glClearColor( 0.0f, 0.0f, 0.0f, 0.0f );
#endif
	m_renderControl->render();
	f->glFinish();

#ifdef PLATFORM_64BITS
	qint64 startTime = QDateTime::currentMSecsSinceEpoch();
#endif
	bool acquired = false;
	for ( ; ; )
	{
		qint64 elapsed;
		bool locked;
#ifndef PLATFORM_64BITS
		qint64 startTime = QDateTime::currentMSecsSinceEpoch();
#endif
		unsigned int spinCount = 0;
		if ( m_pEngineClient->CompareExchangeShareableTextureLock( SHAREABLE_TEXTURE_LOCK_UI, 0 ) == 0 )
		{
			acquired = true;
			break;
		}

		do
		{
			elapsed = QDateTime::currentMSecsSinceEpoch() - startTime;
			spinWait( spinCount );
			locked = m_pEngineClient->LoadShareableTextureLock() != 0;
		}
		while ( locked && elapsed < 200 );

		if ( elapsed >= 200 )
			break;
	}

	if ( acquired )
	{
		ensureExternalFramebufferObject();
#if defined( Q_OS_WIN ) && defined( _WIN64 )
		if ( m_externalFramebuffer )
#endif
		{
#ifndef PLATFORM_64BITS
			const QVector2D region( (float)m_width / uiRoundUpPowerOfTwo( m_width ),
				(float)m_height / uiRoundUpPowerOfTwo( m_height ) );
			QVector2D uvRegion;
			uvRegion = QVector2D( qCeil( region.x() * 256.0f ), qCeil( region.y() * 256.0f ) ) / 256.0f;
#else
			QVector2D uvRegion( (int)ceil( (float)m_width / (float)uiRoundUpPowerOfTwo( m_width ) * 256.0 ) / 256.0f,
				(int)ceil( (float)m_height / (float)uiRoundUpPowerOfTwo( m_height ) * 256.0 ) / 256.0f );
#endif

			f->glBindFramebuffer( GL_FRAMEBUFFER, m_externalFramebuffer );
			f->glViewport( 0, uiRoundUpPowerOfTwo( m_height ) - m_height, m_width, m_height );
			f->glBindBuffer( GL_ARRAY_BUFFER, 0 );
			f->glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, 0 );
			f->glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

			m_blitProgram->bind();
			m_blitProgram->enableAttributeArray( 0 );
			m_blitProgram->enableAttributeArray( 1 );
			m_blitProgram->setAttributeArray( 0, g_attributePositionArray, 2 );
			m_blitProgram->setAttributeArray( 1, g_attributeUVArray, 2 );
			f->glBindTexture( GL_TEXTURE_2D, m_internalTexture );
			m_blitProgram->setUniformValue( "textureSampler2D", 0 );
			m_blitProgram->setUniformValue( "uvRegion", uvRegion );
			f->glDrawArrays( GL_TRIANGLES, 0, 6 );
			f->glBindTexture( GL_TEXTURE_2D, 0 );
			m_blitProgram->disableAttributeArray( 0 );
			m_blitProgram->disableAttributeArray( 1 );
			m_blitProgram->release();

			f->glBindFramebuffer( GL_FRAMEBUFFER, 0 );
			f->glFinish();
		}

		m_pEngineClient->CompareExchangeShareableTextureLock( 0, SHAREABLE_TEXTURE_LOCK_UI );
	}

	if ( lock )
		lock->unlock();

	QMutexLocker quitLock( &m_quitMutex );
}

bool BlackMesaUIRenderer::event( QEvent *e )
{
	const ushort type = e->type();
	switch ( type )
	{
	case INITIALIZE:
	case RENDER:
	case CLEANUP:
		{
			QMutexLocker lock( &m_mutex );
#if defined( _WIN32 ) && defined( _M_IX86 )
			switch ( type )
			{
			case INITIALIZE: initialize(); break;
			case RENDER: render( &lock ); break;
			default: cleanup(); break;
			}
#else
			if ( type == RENDER )
				render( &lock );
			else if ( type == CLEANUP )
				cleanup();
			else
				initialize();
#endif
		}
		return true;
	default:
		return QObject::event( e );
	}
}

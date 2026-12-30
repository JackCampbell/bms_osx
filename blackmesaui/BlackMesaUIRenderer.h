#ifndef BLACKMESAUIRENDERER_H
#define BLACKMESAUIRENDERER_H

#include <QObject>
#include <QWaitCondition>
#include <QMutex>
#include <QSharedPointer>
#include <qopengl.h>

class QOpenGLContext;
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
class QOpenGLFunctions;
#endif
class QOffscreenSurface;
class QQuickWindow;
class QQuickRenderControl;
class QOpenGLShaderProgram;
class QMutexLocker;
class IProxyUIEngineClient;

#ifdef _WIN64
typedef quintptr ExternalTexture_t;	// full-width D3D share handle
#else
typedef GLuint ExternalTexture_t;
#endif

// Runs the Qt Quick scene graph's sync and render phases on the render thread, then blits the
// result into the engine's shareable texture (see Qt's examples/quick/rendercontrol).
class BlackMesaUIRenderer : public QObject
{
	Q_OBJECT
public:
	void requestInitialization( IProxyUIEngineClient *pEngineClient );
	void requestRender();
	void requestCleanup();

	QWaitCondition *cond() { return &m_cond; }
	QMutex *mutex() { return &m_mutex; }

	void setContext( QOpenGLContext *pContext ) { m_context = pContext; }
	void setSurface( QOffscreenSurface *pSurface ) { m_surface = pSurface; }
	void setQuickWindow( QQuickWindow *pQuickWindow ) { m_quickWindow = pQuickWindow; }
	void setRenderControl( QQuickRenderControl *pRenderControl ) { m_renderControl = pRenderControl; }

	int width() const { return m_width; }
	int height() const { return m_height; }
	void setExternalTexture( ExternalTexture_t texture, int width, int height )
	{
		m_externalTexture = texture;
		m_width = width;
		m_height = height;
	}

	void aboutToQuit();

private:
#if defined( _WIN32 ) && defined( _M_IX86 )
	// The Win32 instance sets up the renderer and writes its texture fields under the renderer mutex.
	friend class BlackMesaUIInstance;
#endif
	bool event( QEvent *e ) Q_DECL_OVERRIDE;
	void initialize();
	void cleanup();
	bool ensureInternalFramebufferObject();
	bool ensureExternalFramebufferObject();
	void render( QMutexLocker *lock );

	QWaitCondition m_cond;
	QMutex m_mutex;
	QOpenGLContext *m_context = nullptr;
	QOffscreenSurface *m_surface = nullptr;
	QQuickWindow *m_quickWindow = nullptr;
	QQuickRenderControl *m_renderControl = nullptr;
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
	// D3D share handle. ANGLE allocates the GL texture name separately.
	GLuint m_externalTexture = 0;
#endif
	int m_width = 0;
	int m_height = 0;
	IProxyUIEngineClient *m_pEngineClient = nullptr;
	GLuint m_internalTexture = 0;
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
	GLuint m_sharedTexture = 0;
#else
	ExternalTexture_t m_externalTexture = 0;
#endif
	GLuint m_internalRenderbuffer = 0;
	GLuint m_externalRenderbuffer = 0;
	GLuint m_internalFramebuffer = 0;
	GLuint m_externalFramebuffer = 0;
	QSharedPointer<QOpenGLShaderProgram> m_blitProgram;
#ifdef Q_OS_WIN
#ifdef _WIN64
	void releaseSharedSurface();
#else
	void releaseExternalFramebuffer( QOpenGLFunctions *f );
#endif
	void *m_eglDisplay = nullptr;
#ifdef _WIN64
	void *m_eglSurface = nullptr;
	GLuint m_sharedTexture = 0;
#else
	void *m_eglConfig = nullptr;
	void *m_eglSurface = nullptr;
#endif
#endif
	ExternalTexture_t m_lastExternalTexture = 0;
	int m_internalWidth = 0;
	int m_internalHeight = 0;
	QMutex m_quitMutex;
	bool m_bNeedsBlitProgram = true;
	bool m_quit = false;
};

#endif // BLACKMESAUIRENDERER_H

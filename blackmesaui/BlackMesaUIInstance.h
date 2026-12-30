#ifndef BLACKMESAUIINSTANCE_H
#define BLACKMESAUIINSTANCE_H

#include <QObject>
#include <QString>
#include <QPointF>

#include "IProxyExternalUI.h"

class IProxyUIEngineClient;
class BlackMesaUIEngineClient;
class BlackMesaUIRenderer;
class BlackMesaQuickImageProvider;
class BlackMesaUINetworkAccessManagerFactory;
class QThread;
class QTimer;
class QElapsedTimer;
class QOpenGLContext;
class QOffscreenSurface;
class QQuickRenderControl;
class QQuickWindow;
class QQmlEngine;
class QQmlComponent;
class QQuickItem;

// The Qt Quick UI instance client.so drives through IProxyExternalUI (retail sizeof 112).
class BlackMesaUIInstance : public QObject, public IProxyExternalUI
{
	Q_OBJECT
public:
	BlackMesaUIInstance();
	virtual ~BlackMesaUIInstance();

	virtual bool event( QEvent *pEvent );

	// IProxyExternalUI
	virtual void initialize( IProxyUIEngineClient *pEngineClient, int argc, const char **argv );
	virtual void reload();
	virtual void shutdown();
	virtual bool isInitialized() const;
	virtual const void *requestImageData();
	virtual bool requiresImageDataUpdate() const;
	virtual void onCursorMoved( int x, int y );
	virtual void onMousePressed( int code );
	virtual void onMouseDoublePressed( int code );
	virtual void onMouseReleased( int code );
	virtual void onMouseWheeled( int delta );
	virtual void onKeyCodePressed( int code );
	virtual void onKeyCodeReleased( int code );
	virtual void onKeyTyped( wchar_t unichar );
	virtual void setShareableTextureHandle( ShareableTextureHandle_t handle, int width, int height );
	virtual void onLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog );
	virtual void onLevelLoadingFinished( bool bError, const char *failureReason, const char *extendedReason );
	virtual void onDisconnectedFromServer();
	virtual void onUpdateProgressValue( float progress, const char *statusText );
	virtual void onGameUIActiaved();
	virtual void onGameUIHidden();
	virtual void onKeyCaptured( int code );
	virtual void onGameConsoleActived();
	virtual void onGameConsoleHidden();
	virtual void onGameConsoleCleared();
	virtual void onGameConsoleMessage( const char *pszMessage );
	virtual void onGameConsoleDeveloperMessage( const char *pszMessage );
	virtual void onGameConsoleColoredMessage( const ProxyUIVector3D &color, float alpha, const char *pszMessage );
	virtual void onMatchmakingServerResponded( const ProxyUIServerEntry &server, void *pQuery );
	virtual void onMatchmakingQueryCompleted( void *pQuery );
	virtual void onMessageReceived( const char *pszMessage );
	virtual void releaseHeldKeys();

	IProxyUIEngineClient *engineUIClient() const;
	BlackMesaUIEngineClient *publicEngineUIClient() const;

	static BlackMesaUIInstance *lastCreatedInstance();

private slots:
	void startInstance();
	void requestUpdate();
	void polishSyncAndRender();
	void performKeyboardAutoRepeatFinisher();

private:
	void updateWindowGeometry();
	void createQmlEngine();
	void destroyQmlEngine();
	bool constructInstance( int argc, const char **argv );
	void startQuickScene( const QString &fileName );

	static BlackMesaUIInstance *s_lastCreatedInstanceReference;

	BlackMesaUIRenderer *m_pRenderer;
	QThread *m_pRenderThread;
	QOpenGLContext *m_pEngineContext;
	QOpenGLContext *m_pContext;
	QOffscreenSurface *m_pOffscreenSurface;
	QQuickRenderControl *m_pRenderControl;
	QQuickWindow *m_pQuickWindow;
	QQmlEngine *m_pQmlEngine;
	QQmlComponent *m_pQmlComponent;
	QQuickItem *m_pRootItem;
	QElapsedTimer *m_pFrameTimer;
	IProxyUIEngineClient *m_pEngineClient;
	BlackMesaUIEngineClient *m_pPublicEngineClient;
	BlackMesaQuickImageProvider *m_pImageProvider;
	BlackMesaUINetworkAccessManagerFactory *m_pNetworkAccessManagerFactory;
	bool m_bInitialized;
	bool m_bRendererInitialized;
	bool m_bUpdateRequested;
	bool m_bShuttingDown;
	QPointF m_cursorPosition;
	Qt::MouseButtons m_mouseButtons;
	Qt::KeyboardModifiers m_keyboardModifiers;
	QTimer *m_pKeyRepeatTimer;
	int m_nRepeatKey;
	QString m_sceneFileName;
};

#endif // BLACKMESAUIINSTANCE_H

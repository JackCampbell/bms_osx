#ifndef IPROXYEXTERNALUI_H
#define IPROXYEXTERNALUI_H

class IProxyUIEngineClient;
struct ProxyUIVector3D;
struct ProxyUIServerEntry;

// The menu as the client sees it. The client loads the BlackMesaUI library and calls these; the menu itself is QML
// (ui/main.qml and ui/themes/). Client and library share this layout by slot order, so only ever add at the end.

// A pointer to the engine's shared texture description (a uintp on the engine side).
#ifdef __LP64__
typedef unsigned long long ShareableTextureHandle_t;
#else
typedef unsigned int ShareableTextureHandle_t;
#endif

class IProxyExternalUI
{
public:
#if defined( _WIN32 ) && defined( _M_IX86 )
	virtual ~IProxyExternalUI() = default;
#else
	virtual ~IProxyExternalUI() {}
#endif

	virtual void initialize( IProxyUIEngineClient *pEngineClient, int argc, const char **argv ) = 0;
	virtual void reload() = 0;							// the ui_reload command: loads all QML again
	virtual void shutdown() = 0;
	virtual bool isInitialized() const = 0;
	virtual const void *requestImageData() = 0;			// runs and draws one menu frame; returns null
	virtual bool requiresImageDataUpdate() const = 0;	// always the same as isInitialized()
	virtual void onCursorMoved( int x, int y ) = 0;
	virtual void onMousePressed( int code ) = 0;
	virtual void onMouseDoublePressed( int code ) = 0;
	virtual void onMouseReleased( int code ) = 0;
	virtual void onMouseWheeled( int delta ) = 0;
	virtual void onKeyCodePressed( int code ) = 0;
	virtual void onKeyCodeReleased( int code ) = 0;
	virtual void onKeyTyped( wchar_t unichar ) = 0;
	virtual void setShareableTextureHandle( ShareableTextureHandle_t handle, int width, int height ) = 0;
	virtual void onLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog ) = 0;	// bLocalServer is true for a menu background map
	virtual void onLevelLoadingFinished( bool bError, const char *failureReason, const char *extendedReason ) = 0;
	virtual void onDisconnectedFromServer() = 0;
	virtual void onUpdateProgressValue( float progress, const char *statusText ) = 0;
	virtual void onGameUIActiaved() = 0;
	virtual void onGameUIHidden() = 0;
	virtual void onKeyCaptured( int code ) = 0;
	virtual void onGameConsoleActived() = 0;
	virtual void onGameConsoleHidden() = 0;
	virtual void onGameConsoleCleared() = 0;
	virtual void onGameConsoleMessage( const char *pszMessage ) = 0;
	virtual void onGameConsoleDeveloperMessage( const char *pszMessage ) = 0;
	virtual void onGameConsoleColoredMessage( const ProxyUIVector3D &color, float alpha, const char *pszMessage ) = 0;
	virtual void onMatchmakingServerResponded( const ProxyUIServerEntry &server, void *pQuery ) = 0;
	virtual void onMatchmakingQueryCompleted( void *pQuery ) = 0;
	virtual void onMessageReceived( const char *pszMessage ) = 0;	// a JSON object from the client, see ProxyUIMessage
	virtual void releaseHeldKeys() = 0;
};

#endif // IPROXYEXTERNALUI_H

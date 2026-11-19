#ifndef BLACKMESAUIINSTANCE_H
#define BLACKMESAUIINSTANCE_H

#include <QObject>
#include <QString>

#include "IProxyExternalUI.h"

class IProxyUIEngineClient;

// The Qt Quick UI instance client.so drives through IProxyExternalUI (retail sizeof 332).
// Method list from the retail .symtab; the data members are not recovered yet.
class BlackMesaUIInstance : public QObject, public IProxyExternalUI
{
	Q_OBJECT
public:
	BlackMesaUIInstance();
	virtual ~BlackMesaUIInstance();

	virtual bool event( QEvent *pEvent );

	// IProxyExternalUI
	virtual bool initialize( IProxyUIEngineClient *pEngineClient, int argc, const char **argv );
	virtual void reload();
	virtual void shutdown();
	virtual bool isInitialized() const;
	virtual void requestImageData();
	virtual bool requiresImageDataUpdate() const;
	virtual void onCursorMoved( int x, int y );
	virtual void onMousePressed( int code );
	virtual void onMouseDoublePressed( int code );
	virtual void onMouseReleased( int code );
	virtual void onMouseWheeled( int delta );
	virtual void onKeyCodePressed( int code );
	virtual void onKeyCodeReleased( int code );
	virtual void onKeyTyped( wchar_t unichar );
	virtual void setShareableTextureHandle( unsigned int handle, int width, int height );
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
	IProxyUIEngineClient *publicEngineUIClient() const;

	static BlackMesaUIInstance *lastCreatedInstance();

private:
	void requestUpdate();
	void performKeyboardAutoRepeatFinisher();
	void polishSyncAndRender();
	void updateWindowGeometry();
	void createQmlEngine();
	void destroyQmlEngine();
	void startInstance();
	void constructInstance( int argc, const char **argv );
	void startQuickScene( const QString &fileName );
};

#endif // BLACKMESAUIINSTANCE_H

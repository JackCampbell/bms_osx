# BlackMesaUI

Interfaces provided by `BlackMesaUI.dll` on Windows and `BlackMesaUI.so` on Linux. [Back to the index](README.md).

## IProxyExternalUI

- **Version name:** none; `CreateInterface` returns it for any name
- **Declared in:** [blackmesaui/IProxyExternalUI.h](../../blackmesaui/IProxyExternalUI.h#L18)
- **Provided by:** `BlackMesaUIInstance` in [blackmesaui/BlackMesaUI.cpp](../../blackmesaui/BlackMesaUI.cpp#L88)
- **New in Black Mesa**

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IProxyExternalUI()` |  |
| 2 | 1 | `void initialize( IProxyUIEngineClient *pEngineClient, int argc, const char **argv )` |  |
| 3 | 2 | `void reload()` | the ui_reload command: loads all QML again |
| 4 | 3 | `void shutdown()` |  |
| 5 | 4 | `bool isInitialized() const` |  |
| 6 | 5 | `const void *requestImageData()` | runs and draws one menu frame; returns null |
| 7 | 6 | `bool requiresImageDataUpdate() const` | always the same as isInitialized() |
| 8 | 7 | `void onCursorMoved( int x, int y )` |  |
| 9 | 8 | `void onMousePressed( int code )` |  |
| 10 | 9 | `void onMouseDoublePressed( int code )` |  |
| 11 | 10 | `void onMouseReleased( int code )` |  |
| 12 | 11 | `void onMouseWheeled( int delta )` |  |
| 13 | 12 | `void onKeyCodePressed( int code )` |  |
| 14 | 13 | `void onKeyCodeReleased( int code )` |  |
| 15 | 14 | `void onKeyTyped( wchar_t unichar )` |  |
| 16 | 15 | `void setShareableTextureHandle( ShareableTextureHandle_t handle, int width, int height )` |  |
| 17 | 16 | `void onLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog )` | bLocalServer is true for a menu background map |
| 18 | 17 | `void onLevelLoadingFinished( bool bError, const char *failureReason, const char *extendedReason )` |  |
| 19 | 18 | `void onDisconnectedFromServer()` |  |
| 20 | 19 | `void onUpdateProgressValue( float progress, const char *statusText )` |  |
| 21 | 20 | `void onGameUIActiaved()` |  |
| 22 | 21 | `void onGameUIHidden()` |  |
| 23 | 22 | `void onKeyCaptured( int code )` |  |
| 24 | 23 | `void onGameConsoleActived()` |  |
| 25 | 24 | `void onGameConsoleHidden()` |  |
| 26 | 25 | `void onGameConsoleCleared()` |  |
| 27 | 26 | `void onGameConsoleMessage( const char *pszMessage )` |  |
| 28 | 27 | `void onGameConsoleDeveloperMessage( const char *pszMessage )` |  |
| 29 | 28 | `void onGameConsoleColoredMessage( const ProxyUIVector3D &color, float alpha, const char *pszMessage )` |  |
| 30 | 29 | `void onMatchmakingServerResponded( const ProxyUIServerEntry &server, void *pQuery )` |  |
| 31 | 30 | `void onMatchmakingQueryCompleted( void *pQuery )` |  |
| 32 | 31 | `void onMessageReceived( const char *pszMessage )` | a JSON object from the client, see ProxyUIMessage |
| 33 | 32 | `void releaseHeldKeys()` |  |

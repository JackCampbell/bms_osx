//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: BlackMesaEngine in QML ("import CrowbarCollective 1.0"): everything the menus can read from the
//			game or tell it to do. Each Q_PROPERTY is a value QML can bind to, each signal an on<Name> handler,
//			each Q_INVOKABLE a function QML can call.
//
//			A Workshop theme uses only this, so it needs no C++. A menu page needing something new from the
//			game can do it without a new function here: see sendMessage and messageReceived.
//
//===========================================================================//

#ifndef BLACKMESAUIENGINECLIENT_H
#define BLACKMESAUIENGINECLIENT_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector3D>
#include <QColor>
#include <QRectF>
#include <QJsonArray>
#include <QMutex>

class QTimer;
class IProxyUIEngineClient;

class BlackMesaUIEngineClient : public QObject
{
	Q_OBJECT
	Q_PROPERTY( bool isInGame READ isInGame NOTIFY isInGameChanged )
	Q_PROPERTY( bool isInMultiplayerMode READ isInMultiplayerMode NOTIFY isInMultiplayerModeChanged )
	Q_PROPERTY( bool isLevelMainMenuBackground READ isLevelMainMenuBackground NOTIFY isLevelMainMenuBackgroundChanged )
	Q_PROPERTY( int maxClients READ maxClients NOTIFY maxClientsChanged )
	Q_PROPERTY( QString gameDirectory READ gameDirectory NOTIFY gameDirectoryChanged )
	Q_PROPERTY( QString chapterName READ chapterName NOTIFY chapterNameChanged )
	Q_PROPERTY( QString mainMenuBackgroundName READ mainMenuBackgroundName NOTIFY mainMenuBackgroundNameChanged )
	Q_PROPERTY( QString levelName READ levelName NOTIFY levelNameChanged )
	Q_PROPERTY( QString levelNameShort READ levelNameShort NOTIFY levelNameShortChanged )
	Q_PROPERTY( int levelVersion READ levelVersion NOTIFY levelVersionChanged )
	Q_PROPERTY( int engineBuildNumber READ engineBuildNumber NOTIFY engineBuildNumberChanged )
	Q_PROPERTY( QString productVersionString READ productVersionString NOTIFY productVersionStringChanged )
	Q_PROPERTY( int clientVersion READ clientVersion NOTIFY clientVersionChanged )
	Q_PROPERTY( bool isWindowedMode READ isWindowedMode NOTIFY isWindowedModeChanged )
	Q_PROPERTY( bool isWindowedBorderlessMode READ isWindowedBorderlessMode NOTIFY isWindowedBorderlessModeChanged )
	Q_PROPERTY( int steamApplicationId READ steamApplicationId NOTIFY steamApplicationIdChanged )
	Q_PROPERTY( QString currentSceneName READ currentSceneName NOTIFY currentSceneNameChanged )
	Q_PROPERTY( QString currentScenePath READ currentScenePath NOTIFY currentScenePathChanged )
	Q_PROPERTY( QString controllerType READ controllerType NOTIFY controllerTypeChanged )
	Q_PROPERTY( bool shouldUpdateProgressBar READ shouldUpdateProgressBar WRITE setShouldUpdateProgressBar NOTIFY shouldUpdateProgressBarChanged )
	Q_PROPERTY( bool rootPanelVisibility READ rootPanelVisibility WRITE setRootPanelVisibility NOTIFY rootPanelVisibilityChanged )


public:
	// The engine's ButtonCode_t values (public/inputsystem/ButtonCode.h). keyCaptured and the key... functions use these;
	// QML Keys handlers get Qt's own key codes instead (BlackMesaEngineKeyCodes.cpp).
	enum KeyCode
	{
		BUTTON_CODE_INVALID = -1,
		BUTTON_CODE_NONE = 0,
		KEY_FIRST = 0,
		KEY_NONE = 0,
		KEY_0 = 1,
		KEY_1 = 2,
		KEY_2 = 3,
		KEY_3 = 4,
		KEY_4 = 5,
		KEY_5 = 6,
		KEY_6 = 7,
		KEY_7 = 8,
		KEY_8 = 9,
		KEY_9 = 10,
		KEY_A = 11,
		KEY_B = 12,
		KEY_C = 13,
		KEY_D = 14,
		KEY_E = 15,
		KEY_F = 16,
		KEY_G = 17,
		KEY_H = 18,
		KEY_I = 19,
		KEY_J = 20,
		KEY_K = 21,
		KEY_L = 22,
		KEY_M = 23,
		KEY_N = 24,
		KEY_O = 25,
		KEY_P = 26,
		KEY_Q = 27,
		KEY_R = 28,
		KEY_S = 29,
		KEY_T = 30,
		KEY_U = 31,
		KEY_V = 32,
		KEY_W = 33,
		KEY_X = 34,
		KEY_Y = 35,
		KEY_Z = 36,
		KEY_PAD_0 = 37,
		KEY_PAD_1 = 38,
		KEY_PAD_2 = 39,
		KEY_PAD_3 = 40,
		KEY_PAD_4 = 41,
		KEY_PAD_5 = 42,
		KEY_PAD_6 = 43,
		KEY_PAD_7 = 44,
		KEY_PAD_8 = 45,
		KEY_PAD_9 = 46,
		KEY_PAD_DIVIDE = 47,
		KEY_PAD_MULTIPLY = 48,
		KEY_PAD_MINUS = 49,
		KEY_PAD_PLUS = 50,
		KEY_PAD_ENTER = 51,
		KEY_PAD_DECIMAL = 52,
		KEY_LBRACKET = 53,
		KEY_RBRACKET = 54,
		KEY_SEMICOLON = 55,
		KEY_APOSTROPHE = 56,
		KEY_BACKQUOTE = 57,
		KEY_COMMA = 58,
		KEY_PERIOD = 59,
		KEY_SLASH = 60,
		KEY_BACKSLASH = 61,
		KEY_MINUS = 62,
		KEY_EQUAL = 63,
		KEY_ENTER = 64,
		KEY_SPACE = 65,
		KEY_BACKSPACE = 66,
		KEY_TAB = 67,
		KEY_CAPSLOCK = 68,
		KEY_NUMLOCK = 69,
		KEY_ESCAPE = 70,
		KEY_SCROLLLOCK = 71,
		KEY_INSERT = 72,
		KEY_DELETE = 73,
		KEY_HOME = 74,
		KEY_END = 75,
		KEY_PAGEUP = 76,
		KEY_PAGEDOWN = 77,
		KEY_BREAK = 78,
		KEY_LSHIFT = 79,
		KEY_RSHIFT = 80,
		KEY_LALT = 81,
		KEY_RALT = 82,
		KEY_LCONTROL = 83,
		KEY_RCONTROL = 84,
		KEY_LWIN = 85,
		KEY_RWIN = 86,
		KEY_APP = 87,
		KEY_UP = 88,
		KEY_LEFT = 89,
		KEY_DOWN = 90,
		KEY_RIGHT = 91,
		KEY_F1 = 92,
		KEY_F2 = 93,
		KEY_F3 = 94,
		KEY_F4 = 95,
		KEY_F5 = 96,
		KEY_F6 = 97,
		KEY_F7 = 98,
		KEY_F8 = 99,
		KEY_F9 = 100,
		KEY_F10 = 101,
		KEY_F11 = 102,
		KEY_F12 = 103,
		KEY_CAPSLOCKTOGGLE = 104,
		KEY_NUMLOCKTOGGLE = 105,
		KEY_SCROLLLOCKTOGGLE = 106,
		KEY_LAST = 106,
		KEY_COUNT = 107,
		MOUSE_FIRST = 107,
		MOUSE_LEFT = 107,
		MOUSE_RIGHT = 108,
		MOUSE_MIDDLE = 109,
		MOUSE_4 = 110,
		MOUSE_5 = 111,
		MOUSE_WHEEL_UP = 112,
		MOUSE_WHEEL_DOWN = 113,
		MOUSE_LAST = 113,
		MOUSE_COUNT = 7,
		JOYSTICK_FIRST = 114,
		JOYSTICK_FIRST_BUTTON = 114,
		JOYSTICK_LAST_BUTTON = 145,
		JOYSTICK_FIRST_POV_BUTTON = 146,
		JOYSTICK_LAST_POV_BUTTON = 149,
		JOYSTICK_FIRST_AXIS_BUTTON = 150,
		JOYSTICK_LAST_AXIS_BUTTON = 161,
		JOYSTICK_LAST = 161,
		NOVINT_FIRST = 163,
		NOVINT_LOGO_0 = 163,
		NOVINT_TRIANGLE_0 = 164,
		NOVINT_BOLT_0 = 165,
		NOVINT_PLUS_0 = 166,
		NOVINT_LOGO_1 = 167,
		NOVINT_TRIANGLE_1 = 168,
		NOVINT_BOLT_1 = 169,
		NOVINT_PLUS_1 = 170,
		NOVINT_LAST = 170,
		STEAMCONTROLLER_FIRST = 171,
		STEAMCONTROLLER_FIRST_BUTTON = 171,
		STEAMCONTROLLER_LAST_BUTTON = 506,
		STEAMCONTROLLER_FIRST_AXIS_BUTTON = 507,
		STEAMCONTROLLER_LAST_AXIS_BUTTON = 634,
		STEAMCONTROLLER_LAST = 634,
		BUTTON_CODE_LAST = 635,
		BUTTON_CODE_COUNT = 636,
		KEY_XBUTTON_UP = 146,
		KEY_XBUTTON_RIGHT = 147,
		KEY_XBUTTON_DOWN = 148,
		KEY_XBUTTON_LEFT = 149,
		KEY_XBUTTON_A = 114,
		KEY_XBUTTON_B = 115,
		KEY_XBUTTON_X = 116,
		KEY_XBUTTON_Y = 117,
		KEY_XBUTTON_LEFT_SHOULDER = 118,
		KEY_XBUTTON_RIGHT_SHOULDER = 119,
		KEY_XBUTTON_BACK = 120,
		KEY_XBUTTON_START = 121,
		KEY_XBUTTON_STICK1 = 122,
		KEY_XBUTTON_STICK2 = 123,
		KEY_XSTICK1_RIGHT = 150,
		KEY_XSTICK1_LEFT = 151,
		KEY_XSTICK1_DOWN = 152,
		KEY_XSTICK1_UP = 153,
		KEY_XBUTTON_LTRIGGER = 154,
		KEY_XBUTTON_RTRIGGER = 155,
		KEY_XSTICK2_RIGHT = 156,
		KEY_XSTICK2_LEFT = 157,
		KEY_XSTICK2_DOWN = 158,
		KEY_XSTICK2_UP = 159,
		STEAMCONTROLLER_A = 171,
		STEAMCONTROLLER_B = 172,
		STEAMCONTROLLER_X = 173,
		STEAMCONTROLLER_Y = 174,
		STEAMCONTROLLER_DPAD_UP = 175,
		STEAMCONTROLLER_DPAD_RIGHT = 176,
		STEAMCONTROLLER_DPAD_DOWN = 177,
		STEAMCONTROLLER_DPAD_LEFT = 178,
		STEAMCONTROLLER_LEFT_BUMPER = 179,
		STEAMCONTROLLER_RIGHT_BUMPER = 180,
		STEAMCONTROLLER_LEFT_TRIGGER = 181,
		STEAMCONTROLLER_RIGHT_TRIGGER = 182,
		STEAMCONTROLLER_LEFT_GRIP = 183,
		STEAMCONTROLLER_RIGHT_GRIP = 184,
		STEAMCONTROLLER_LEFT_PAD_FINGERDOWN = 185,
		STEAMCONTROLLER_RIGHT_PAD_FINGERDOWN = 186,
		STEAMCONTROLLER_LEFT_PAD_CLICK = 187,
		STEAMCONTROLLER_RIGHT_PAD_CLICK = 188,
		STEAMCONTROLLER_LEFT_PAD_UP = 189,
		STEAMCONTROLLER_LEFT_PAD_RIGHT = 190,
		STEAMCONTROLLER_LEFT_PAD_DOWN = 191,
		STEAMCONTROLLER_LEFT_PAD_LEFT = 192,
		STEAMCONTROLLER_RIGHT_PAD_UP = 193,
		STEAMCONTROLLER_RIGHT_PAD_RIGHT = 194,
		STEAMCONTROLLER_RIGHT_PAD_DOWN = 195,
		STEAMCONTROLLER_RIGHT_PAD_LEFT = 196,
		STEAMCONTROLLER_SELECT = 197,
		STEAMCONTROLLER_START = 198,
		STEAMCONTROLLER_STEAM = 199,
		STEAMCONTROLLER_INACTIVE_START = 200,
		STEAMCONTROLLER_F1 = 201,
		STEAMCONTROLLER_F2 = 202,
		STEAMCONTROLLER_F3 = 203,
		STEAMCONTROLLER_F4 = 204,
		STEAMCONTROLLER_F5 = 205,
		STEAMCONTROLLER_F6 = 206,
		STEAMCONTROLLER_F7 = 207,
		STEAMCONTROLLER_F8 = 208,
		STEAMCONTROLLER_F9 = 209,
		STEAMCONTROLLER_F10 = 210,
		STEAMCONTROLLER_F11 = 211,
		STEAMCONTROLLER_F12 = 212,
	};
	Q_ENUM( KeyCode )

	explicit BlackMesaUIEngineClient( IProxyUIEngineClient *pEngineClient, QObject *parent = 0 );
	virtual ~BlackMesaUIEngineClient();

	bool isInGame() const { return m_isInGame; }
	bool isInMultiplayerMode() const { return m_isInMultiplayerMode; }
	bool isLevelMainMenuBackground() const { return m_isLevelMainMenuBackground; }
	int maxClients() const { return m_maxClients; }
	QString gameDirectory() const { return m_gameDirectory; }
	QString chapterName() const { return m_chapterName; }
	QString mainMenuBackgroundName() const { return m_mainMenuBackgroundName; }
	QString levelName() const { return m_levelName; }
	QString levelNameShort() const { return m_levelNameShort; }
	int levelVersion() const { return m_levelVersion; }
	int engineBuildNumber() const { return m_engineBuildNumber; }
	QString productVersionString() const { return m_productVersionString; }
	int clientVersion() const { return m_clientVersion; }
	bool isWindowedMode() const { return m_isWindowedMode; }
	bool isWindowedBorderlessMode() const { return m_isWindowedBorderlessMode; }
	int steamApplicationId() const { return m_steamApplicationId; }
	QString currentSceneName() const { return m_currentSceneName; }
	QString currentScenePath() const { return m_currentScenePath; }
	QString controllerType() const { return m_controllerType; }
	bool shouldUpdateProgressBar() const { return m_shouldUpdateProgressBar; }
	bool rootPanelVisibility() const { return m_rootPanelVisibility; }

	bool fileExists( const QString &fileName, const QString &pathId ) const;
	QString workshopPreviewSource( unsigned long long publishedFileId );

signals:
	void isInGameChanged( const bool &value );
	void isInMultiplayerModeChanged( const bool &value );
	void isLevelMainMenuBackgroundChanged( const bool &value );
	void maxClientsChanged( const int &value );
	void gameDirectoryChanged( const QString &value );
	void chapterNameChanged( const QString &value );
	void mainMenuBackgroundNameChanged( const QString &value );
	void levelNameChanged( const QString &value );
	void levelNameShortChanged( const QString &value );
	void levelVersionChanged( const int &value );
	void engineBuildNumberChanged( const int &value );
	void productVersionStringChanged( const QString &value );
	void clientVersionChanged( const int &value );
	void isWindowedModeChanged( const bool &value );
	void isWindowedBorderlessModeChanged( const bool &value );
	void steamApplicationIdChanged( const int &value );
	void currentSceneNameChanged( const QString &value );
	void currentScenePathChanged( const QString &value );
	void controllerTypeChanged( const QString &value );
	void shouldUpdateProgressBarChanged( const bool &value );
	void rootPanelVisibilityChanged( const bool &value );
	// levelName is empty for a saved game, and for a server until its map is known
	void levelLoadingStarted( const QString &levelName, bool isBackgroundLevel, bool showProgressDialog );
	void levelLoadingFinished( bool isError, const QString &failureReason, const QString &extendedReason );
	void disconnectedFromServer();
	void updateProgressValue( float progressValue, const QString &statusText );
	void gameUIActived();
	void gameUIHidden();
	void keyCaptured( KeyCode keyButtonCode );
	void gameConsoleActived();
	void gameConsoleHidden();
	void gameConsoleCleared();
	void gameConsoleMessagesReceived( const QVariantList &messagesList );
	void matchmakingServerResponded( const QVariantMap &serverEntry, const QString &queryHandle );
	void matchmakingQueryCompleted( const QString &queryHandle );
	void navigationSourceChanged( unsigned int type );	// sent on every key press: 0 keyboard, 1 controller
	void messageReceived( const QVariantMap &message );	// message.id names it; the ids are listed in game/client/bms/bms_proxyui.h

protected slots:
	void setIsInGame( const bool &value ) { if ( m_isInGame == value ) return; m_isInGame = value; emit isInGameChanged( value ); }
	void setIsInMultiplayerMode( const bool &value ) { if ( m_isInMultiplayerMode == value ) return; m_isInMultiplayerMode = value; emit isInMultiplayerModeChanged( value ); }
	void setIsLevelMainMenuBackground( const bool &value ) { if ( m_isLevelMainMenuBackground == value ) return; m_isLevelMainMenuBackground = value; emit isLevelMainMenuBackgroundChanged( value ); }
	void setMaxClients( const int &value ) { if ( m_maxClients == value ) return; m_maxClients = value; emit maxClientsChanged( value ); }
	void setGameDirectory( const QString &value ) { if ( m_gameDirectory == value ) return; m_gameDirectory = value; emit gameDirectoryChanged( value ); }
	void setChapterName( const QString &value ) { if ( m_chapterName == value ) return; m_chapterName = value; emit chapterNameChanged( value ); }
	void setMainMenuBackgroundName( const QString &value ) { if ( m_mainMenuBackgroundName == value ) return; m_mainMenuBackgroundName = value; emit mainMenuBackgroundNameChanged( value ); }
	void setLevelName( const QString &value ) { if ( m_levelName == value ) return; m_levelName = value; emit levelNameChanged( value ); }
	void setLevelNameShort( const QString &value ) { if ( m_levelNameShort == value ) return; m_levelNameShort = value; emit levelNameShortChanged( value ); }
	void setLevelVersion( const int &value ) { if ( m_levelVersion == value ) return; m_levelVersion = value; emit levelVersionChanged( value ); }
	void setEngineBuildNumber( const int &value ) { if ( m_engineBuildNumber == value ) return; m_engineBuildNumber = value; emit engineBuildNumberChanged( value ); }
	void setProductVersionString( const QString &value ) { if ( m_productVersionString == value ) return; m_productVersionString = value; emit productVersionStringChanged( value ); }
	void setClientVersion( const int &value ) { if ( m_clientVersion == value ) return; m_clientVersion = value; emit clientVersionChanged( value ); }
	void setIsWindowedMode( const bool &value ) { if ( m_isWindowedMode == value ) return; m_isWindowedMode = value; emit isWindowedModeChanged( value ); }
	void setIsWindowedBorderlessMode( const bool &value ) { if ( m_isWindowedBorderlessMode == value ) return; m_isWindowedBorderlessMode = value; emit isWindowedBorderlessModeChanged( value ); }
	void setSteamApplicationId( const int &value ) { if ( m_steamApplicationId == value ) return; m_steamApplicationId = value; emit steamApplicationIdChanged( value ); }
	void setCurrentSceneName( const QString &value ) { if ( m_currentSceneName == value ) return; m_currentSceneName = value; emit currentSceneNameChanged( value ); }
	void setCurrentScenePath( const QString &value ) { if ( m_currentScenePath == value ) return; m_currentScenePath = value; emit currentScenePathChanged( value ); }
	void setControllerType( const QString &value ) { if ( m_controllerType == value ) return; m_controllerType = value; emit controllerTypeChanged( value ); }

public slots:
	void setShouldUpdateProgressBar( const bool &value ) { if ( m_shouldUpdateProgressBar == value ) return; m_shouldUpdateProgressBar = value; emit shouldUpdateProgressBarChanged( value ); }
	void setRootPanelVisibility( const bool &value ) { if ( m_rootPanelVisibility == value ) return; m_rootPanelVisibility = value; emit rootPanelVisibilityChanged( value ); }
	void updateInitializationProperties();
	void updateSessionProperties();
	void updateInterfaceProperties();
	void updateInputProperties();
	void updateConfigurationProperties();
	void updateVideoProperties();

private slots:
	void spewConsoleMessages();
	void updateSimpleProperties();
	void updateComplexProperties();

public:
	Q_INVOKABLE void executeServerCommand( const QString &commandString );
	Q_INVOKABLE void executeClientCommand( const QString &commandString );	// on a server that restricts client commands, only the allowed ones run
	Q_INVOKABLE void executeClientCommandUnrestricted( const QString &commandString );	// any console command, as if typed
	Q_INVOKABLE void writeHostMultiplayerSettings();	// replaces cfg/server.cfg with 5 cvars
	Q_INVOKABLE QVariantList getAvailableMultiplayerModels();
	Q_INVOKABLE QVariantMap getCurrentMultiplayerModel();
	Q_INVOKABLE int getCurrentMultiplayerModelSkins( const QString &model );
	Q_INVOKABLE void setCurrentMultiplayerModel( const QString &model, int skin );
	Q_INVOKABLE void showCharacterPreview( const QString &model, int skin, double yaw, const QRectF &rectangle );
	Q_INVOKABLE void hideCharacterPreview();
	Q_INVOKABLE void sendMessage( const QVariantMap &message );	// needs an "id"; handled in ProxyUIEngineClient::SendMessage
	Q_INVOKABLE QString keyLookupBinding( const QString &bindingString );
	Q_INVOKABLE QStringList keyLookupBindingList( const QString &bindingString );
	Q_INVOKABLE QString keyLookupBindingExact( const QString &bindingString );
	Q_INVOKABLE QStringList keyLookupBindingListExact( const QString &bindingString );
	Q_INVOKABLE QString keyBindingForKey( KeyCode keyButtonCode );
	Q_INVOKABLE QString keyButtonCodeToString( KeyCode keyButtonCode );
	Q_INVOKABLE KeyCode keyButtonStringToCode( const QString &keyButtonString );
	Q_INVOKABLE void requestKeyCapture();				// the next key pressed arrives in keyCaptured
	Q_INVOKABLE QVariantList listVideoModes();
	Q_INVOKABLE void playSoundEffect( const QString &soundName );
	Q_INVOKABLE int playAmbientSound( const QString &soundName, float volume );	// returns the id the other sound functions take
	Q_INVOKABLE bool isSoundStillPlaying( int soundId ) const;
	Q_INVOKABLE void stopSoundById( int soundId );
	Q_INVOKABLE void setVolumeById( int soundId, float volume );
	Q_INVOKABLE void stopAllAmbientSounds();
	Q_INVOKABLE QString getLocalizedString( const QString &stringId ) const;
	Q_INVOKABLE bool isDirectory( const QString &fileName, const QString &pathId ) const;
	Q_INVOKABLE QStringList listDirectoryEntries( const QString &wildCard, const QString &pathId );
	Q_INVOKABLE float getConsoleVariableAsFloat( const QString &variableName ) const;
	Q_INVOKABLE int getConsoleVariableAsInt( const QString &variableName ) const;
	Q_INVOKABLE bool getConsoleVariableAsBoolean( const QString &variableName ) const;
	Q_INVOKABLE QVector3D getConsoleVariableAsVector( const QString &variableName ) const;
	Q_INVOKABLE QString getConsoleVariableAsString( const QString &variableName ) const;
	Q_INVOKABLE void setConsoleVariableAsFloat( const QString &variableName, float value );
	Q_INVOKABLE void setConsoleVariableAsInt( const QString &variableName, int value );
	Q_INVOKABLE void setConsoleVariableAsBoolean( const QString &variableName, bool value );
	Q_INVOKABLE void setConsoleVariableAsVector( const QString &variableName, const QVector3D &value );
	Q_INVOKABLE void setConsoleVariableAsString( const QString &variableName, const QString &value );
	Q_INVOKABLE QStringList listConsoleAutocompleteEntries( const QString &partialCommandString );
	Q_INVOKABLE QStringList listConsoleSuggestions( const QString &commandString, const QString &partialArgumentString );
	Q_INVOKABLE void grabInputForGameUI();
	Q_INVOKABLE void releaseInputFromGameUI();
	Q_INVOKABLE QVariantList listSaveEntries();
	Q_INVOKABLE bool removeSaveEntry( const QString &saveEntryName );
	Q_INVOKABLE void activateSteamOverlay( const QString &dialogName );
	Q_INVOKABLE void activateSteamOverlayToWebPage( const QString &url );
	Q_INVOKABLE void matchmakingCancelQuery( const QString &queryHandle );
	Q_INVOKABLE QString requestFavoritesServerList();
	Q_INVOKABLE QString requestFriendsServerList();
	Q_INVOKABLE QString requestHistoryServerList();
	Q_INVOKABLE QString requestInternetServerList();
	Q_INVOKABLE QString requestLANServerList();
	Q_INVOKABLE QString requestSpectatorServerList();
	Q_INVOKABLE QVariantList listAchievementEntries();
	Q_INVOKABLE QVariantList listDlcEntries();
	Q_INVOKABLE void printConsoleMessage( const QColor &color, const QString &text );
#ifdef Q_OS_MAC
	void clearConsoleMessages();
#endif
	Q_INVOKABLE QString readAllText( const QString &fileName, const QString &pathId );
	Q_INVOKABLE QJsonArray listCampaignEntries();
	Q_INVOKABLE QVariantList listWorkshopItems();
	Q_INVOKABLE QVariantList listWorkshopMaps();
	Q_INVOKABLE QVariantList listModEntries();

private:
	bool m_isInGame;
	bool m_isInMultiplayerMode;
	bool m_isLevelMainMenuBackground;
	int m_maxClients;
	QString m_gameDirectory;
	QString m_chapterName;
	QString m_mainMenuBackgroundName;
	QString m_levelName;
	QString m_levelNameShort;
	int m_levelVersion;
	int m_engineBuildNumber;
	QString m_productVersionString;
	int m_clientVersion;
	bool m_isWindowedMode;
	bool m_isWindowedBorderlessMode;
	int m_steamApplicationId;
	QString m_currentSceneName;
	QString m_currentScenePath;
	QString m_controllerType;
	bool m_shouldUpdateProgressBar;
	bool m_rootPanelVisibility;

	IProxyUIEngineClient *m_pEngineClient;
	QMutex m_ConsoleMutex;
	QVariantList m_ConsoleMessages;
	QTimer *m_pConsoleTimer;
	QTimer *m_pSimplePropertiesTimer;
	QTimer *m_pComplexPropertiesTimer;
};

#endif // BLACKMESAUIENGINECLIENT_H

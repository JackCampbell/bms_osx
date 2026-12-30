//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The engine as seen from QML
//
//===========================================================================//

#if defined( _WIN32 ) && defined( _M_IX86 )
// MSVC emits Qt imports in declaration order. Include these before the project headers.
#include <QObject>
#include <QVariant>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#endif

#include "BlackMesaUIEngineClient.h"
#include "IProxyUIEngineClient.h"

#include <QTimer>
#include <QCoreApplication>
#include <QMutexLocker>
#include <QFileInfo>
#include <QDateTime>
#include <QTextCodec>
#include <QJsonObject>
#include <QJsonDocument>
#include <QVector>
#include <QList>
#include <QSet>
#include <QJsonValue>
#include <algorithm>

#ifndef Q_OS_MAC
// QJsonArray::iterator dereferences to a QJsonValueRef proxy, which std::swap can't take
#if defined( _MSC_VER ) && !defined( PLATFORM_64BITS )
namespace std
{
	template<>
	inline void iter_swap( QJsonArray::iterator a, QJsonArray::iterator b )
	{
		QJsonValue value = *a;
		*a = QJsonValue( *b );
		*b = value;
	}
}
#else
inline void swap( QJsonValueRef left, QJsonValueRef right )
{
	QJsonValue value( left );
	left = QJsonValue( right );
	right = value;
}
#endif
#endif

// Called every 50 ms and does nothing. isInGame, levelName, maxClients and the other session values change only when a level
// starts or finishes loading, on disconnect, and when a message from the game arrives (updateSessionProperties).
void BlackMesaUIEngineClient::updateSimpleProperties()
{
}

void BlackMesaUIEngineClient::executeServerCommand( const QString &commandString )
{
	m_pEngineClient->ExecuteServerCommand( commandString.toLocal8Bit().constData() );
}

void BlackMesaUIEngineClient::executeClientCommand( const QString &commandString )
{
	m_pEngineClient->ExecuteClientCommand( commandString.toLocal8Bit().constData() );
}

void BlackMesaUIEngineClient::executeClientCommandUnrestricted( const QString &commandString )
{
	m_pEngineClient->ExecuteClientCommandUnrestricted( commandString.toLocal8Bit().constData() );
}

void BlackMesaUIEngineClient::writeHostMultiplayerSettings()
{
	m_pEngineClient->WriteHostMultiplayerSettings();
}

int BlackMesaUIEngineClient::getCurrentMultiplayerModelSkins( const QString &model )
{
	return m_pEngineClient->GetMultiplayerModelSkins( model.toLatin1().constData() );
}

void BlackMesaUIEngineClient::setCurrentMultiplayerModel( const QString &model, int skin )
{
	m_pEngineClient->SetCurrentMultiplayerModel( model.toLatin1().constData(), skin );
}

void BlackMesaUIEngineClient::showCharacterPreview( const QString &model, int skin, double yaw, const QRectF &rectangle )
{
	QRect rect = rectangle.toRect();
	m_pEngineClient->ShowCharacterPreview( model.toLatin1().constData(), skin, yaw, rect.x(), rect.y(), rect.width(), rect.height() );
}

void BlackMesaUIEngineClient::hideCharacterPreview()
{
	m_pEngineClient->HideCharacterPreview();
}

void BlackMesaUIEngineClient::sendMessage( const QVariantMap &message )
{
	QByteArray messageData = QJsonDocument( QJsonObject::fromVariantMap( message ) ).toJson( QJsonDocument::Compact );
	m_pEngineClient->SendMessage( messageData.constData() );
}

QString BlackMesaUIEngineClient::keyLookupBinding( const QString &bindingString )
{
	return QString::fromLatin1( m_pEngineClient->KeyLookupBinding( bindingString.toLatin1().constData() ) );
}

// Splits on ':', but the engine joins the key names with spaces, so all the keys come back as one string.
// keyLookupBindingListExact has the same problem. The shipped menu calls neither.
QStringList BlackMesaUIEngineClient::keyLookupBindingList( const QString &bindingString )
{
	char szBuffer[16384];
	m_pEngineClient->KeyLookupBindingList( bindingString.toLatin1().constData(), szBuffer, sizeof( szBuffer ) );
	return QString( szBuffer ).split( ':', QString::SkipEmptyParts );
}

QString BlackMesaUIEngineClient::keyLookupBindingExact( const QString &bindingString )
{
	return QString::fromLatin1( m_pEngineClient->KeyLookupBindingExact( bindingString.toLatin1().constData() ) );
}

QStringList BlackMesaUIEngineClient::keyLookupBindingListExact( const QString &bindingString )
{
	char szBuffer[16384];
	m_pEngineClient->KeyLookupBindingListExact( bindingString.toLatin1().constData(), szBuffer, sizeof( szBuffer ) );
	return QString( szBuffer ).split( ':', QString::SkipEmptyParts );
}

QString BlackMesaUIEngineClient::keyBindingForKey( KeyCode keyButtonCode )
{
	return QString::fromLatin1( m_pEngineClient->KeyBindingForKey( keyButtonCode ) );
}

QString BlackMesaUIEngineClient::keyButtonCodeToString( KeyCode keyButtonCode )
{
	return QString::fromLatin1( m_pEngineClient->KeyButtonCodeToString( keyButtonCode ) );
}

BlackMesaUIEngineClient::KeyCode BlackMesaUIEngineClient::keyButtonStringToCode( const QString &keyButtonString )
{
	return (KeyCode)m_pEngineClient->KeyButtonStringToCode( keyButtonString.toLatin1().constData() );
}

void BlackMesaUIEngineClient::requestKeyCapture()
{
	m_pEngineClient->RequestKeyCapture();
}

void BlackMesaUIEngineClient::playSoundEffect( const QString &soundName )
{
	m_pEngineClient->PlaySoundEffect( soundName.toLatin1().constData() );
}

int BlackMesaUIEngineClient::playAmbientSound( const QString &soundName, float volume )
{
	return m_pEngineClient->PlayAmbientSound( soundName.toLatin1().constData(), volume );
}

bool BlackMesaUIEngineClient::isSoundStillPlaying( int soundId ) const
{
	return m_pEngineClient->IsSoundStillPlaying( soundId );
}

void BlackMesaUIEngineClient::stopSoundById( int soundId )
{
	m_pEngineClient->StopSoundById( soundId );
}

void BlackMesaUIEngineClient::setVolumeById( int soundId, float volume )
{
	m_pEngineClient->SetVolumeById( soundId, volume );
}

void BlackMesaUIEngineClient::stopAllAmbientSounds()
{
	m_pEngineClient->StopAllAmbientSounds();
}

// Text without a leading '#' is returned as it is, so campaign and theme files may hold plain titles.
QString BlackMesaUIEngineClient::getLocalizedString( const QString &stringId ) const
{
	return stringId.startsWith( "#" ) ? QString::fromUtf8( m_pEngineClient->GetLocalizedString( stringId.toLatin1().constData() ) ) : stringId;
}

bool BlackMesaUIEngineClient::isDirectory( const QString &fileName, const QString &pathId ) const
{
	return m_pEngineClient->IsDirectory( fileName.toLatin1().constData(), pathId.toLatin1().constData() );
}

bool BlackMesaUIEngineClient::fileExists( const QString &fileName, const QString &pathId ) const
{
	void *hFile = m_pEngineClient->OpenFile( fileName.toLatin1().constData(), "rb", pathId.toLatin1().constData() );
	if ( !hFile )
		return false;

	m_pEngineClient->CloseFile( hFile );
	return true;
}

// Paths from the game root, sorted, folders included. Path id "GAME" sees every search path: loose files, VPKs and
// Workshop items.
QStringList BlackMesaUIEngineClient::listDirectoryEntries( const QString &wildCard, const QString &pathId )
{
	char *pBuffer = new char[1048576];
	m_pEngineClient->ListDirectoryEntries( wildCard.toLatin1().constData(), pBuffer, 1048576, pathId.toLatin1().constData() );
	QStringList entries = QString( pBuffer ).split( ':', QString::SkipEmptyParts );
	delete[] pBuffer;
	return entries;
}

float BlackMesaUIEngineClient::getConsoleVariableAsFloat( const QString &variableName ) const
{
	return m_pEngineClient->GetConsoleVariableAsFloat( variableName.toLatin1().constData() );
}

int BlackMesaUIEngineClient::getConsoleVariableAsInt( const QString &variableName ) const
{
	return m_pEngineClient->GetConsoleVariableAsInt( variableName.toLatin1().constData() );
}

bool BlackMesaUIEngineClient::getConsoleVariableAsBoolean( const QString &variableName ) const
{
	return m_pEngineClient->GetConsoleVariableAsBoolean( variableName.toLatin1().constData() );
}

QVector3D BlackMesaUIEngineClient::getConsoleVariableAsVector( const QString &variableName ) const
{
	ProxyUIVector3D value = m_pEngineClient->GetConsoleVariableAsVector( variableName.toLatin1().constData() );
	return QVector3D( value.x, value.y, value.z );
}

QString BlackMesaUIEngineClient::getConsoleVariableAsString( const QString &variableName ) const
{
	const char *pValue = m_pEngineClient->GetConsoleVariableAsString( variableName.toLatin1().constData() );
	return QString::fromLatin1( pValue );
}

void BlackMesaUIEngineClient::setConsoleVariableAsFloat( const QString &variableName, float value )
{
	m_pEngineClient->SetConsoleVariableAsFloat( variableName.toLatin1().constData(), value );
}

void BlackMesaUIEngineClient::setConsoleVariableAsInt( const QString &variableName, int value )
{
	m_pEngineClient->SetConsoleVariableAsInt( variableName.toLatin1().constData(), value );
}

void BlackMesaUIEngineClient::setConsoleVariableAsBoolean( const QString &variableName, bool value )
{
	m_pEngineClient->SetConsoleVariableAsBoolean( variableName.toLatin1().constData(), value );
}

void BlackMesaUIEngineClient::setConsoleVariableAsVector( const QString &variableName, const QVector3D &value )
{
	m_pEngineClient->SetConsoleVariableAsVector( variableName.toLatin1().constData(), ProxyUIVector3D{ value.x(), value.y(), value.z() } );
}

void BlackMesaUIEngineClient::setConsoleVariableAsString( const QString &variableName, const QString &value )
{
	m_pEngineClient->SetConsoleVariableAsString( variableName.toLatin1().constData(), value.toLatin1().constData() );
}

QStringList BlackMesaUIEngineClient::listConsoleAutocompleteEntries( const QString &partialCommandString )
{
	char *pBuffer = new char[4194304];
	m_pEngineClient->ListConsoleAutocompleteEntries( partialCommandString.toLatin1().constData(), pBuffer, 4194304 );
	QStringList entries = QString( pBuffer ).split( '\n', QString::SkipEmptyParts );
	delete[] pBuffer;
	return entries;
}

QStringList BlackMesaUIEngineClient::listConsoleSuggestions( const QString &commandString, const QString &partialArgumentString )
{
	char *pBuffer = new char[4194304];
	m_pEngineClient->ListConsoleSuggestions( commandString.toLatin1().constData(), partialArgumentString.toLatin1().constData(), pBuffer, 4194304 );
	QStringList entries = QString( pBuffer ).split( '\n', QString::SkipEmptyParts );
	delete[] pBuffer;
	return entries;
}

void BlackMesaUIEngineClient::grabInputForGameUI()
{
	m_pEngineClient->GrabInputForGameUI();
}

void BlackMesaUIEngineClient::releaseInputFromGameUI()
{
	m_pEngineClient->ReleaseInputFromGameUI();
}

bool BlackMesaUIEngineClient::removeSaveEntry( const QString &saveEntryName )
{
	return m_pEngineClient->RemoveSaveEntry( saveEntryName.toLatin1().constData() );
}

void BlackMesaUIEngineClient::activateSteamOverlay( const QString &dialogName )
{
	m_pEngineClient->ActivateSteamOverlay( dialogName.toLatin1().constData() );
}

void BlackMesaUIEngineClient::activateSteamOverlayToWebPage( const QString &url )
{
	m_pEngineClient->ActivateSteamOverlayToWebPage( url.toLatin1().constData() );
}

void BlackMesaUIEngineClient::matchmakingCancelQuery( const QString &queryHandle )
{
#if defined( __LP64__ ) || defined( _WIN64 )
	void *hQuery = (void *)queryHandle.toULongLong( NULL, 16 );
#else
	void *hQuery = (void *)queryHandle.toUInt( NULL, 16 );
#endif
	m_pEngineClient->MatchmakingCancelQuery( hQuery );
}

#if defined( __LP64__ ) || defined( _WIN64 )
static QString HandleToHex( void *p )
{
	return QString::number( (qulonglong)p, 16 );
}
#endif

QString BlackMesaUIEngineClient::requestFavoritesServerList()
{
#if defined( __LP64__ ) || defined( _WIN64 )
	return HandleToHex( m_pEngineClient->RequestFavoritesServerList() );
#elif defined( _WIN32 ) && defined( _M_IX86 )
	const uint handle = (uint)m_pEngineClient->RequestFavoritesServerList();
	return QString::number( handle, 16 );
#else
	return QString::number( (uint)m_pEngineClient->RequestFavoritesServerList(), 16 );
#endif
}

QString BlackMesaUIEngineClient::requestFriendsServerList()
{
#if defined( __LP64__ ) || defined( _WIN64 )
	return HandleToHex( m_pEngineClient->RequestFriendsServerList() );
#elif defined( _WIN32 ) && defined( _M_IX86 )
	const uint handle = (uint)m_pEngineClient->RequestFriendsServerList();
	return QString::number( handle, 16 );
#else
	return QString::number( (uint)m_pEngineClient->RequestFriendsServerList(), 16 );
#endif
}

QString BlackMesaUIEngineClient::requestHistoryServerList()
{
#if defined( __LP64__ ) || defined( _WIN64 )
	return HandleToHex( m_pEngineClient->RequestHistoryServerList() );
#elif defined( _WIN32 ) && defined( _M_IX86 )
	const uint handle = (uint)m_pEngineClient->RequestHistoryServerList();
	return QString::number( handle, 16 );
#else
	return QString::number( (uint)m_pEngineClient->RequestHistoryServerList(), 16 );
#endif
}

QString BlackMesaUIEngineClient::requestInternetServerList()
{
#if defined( __LP64__ ) || defined( _WIN64 )
	return HandleToHex( m_pEngineClient->RequestInternetServerList() );
#elif defined( _WIN32 ) && defined( _M_IX86 )
	const uint handle = (uint)m_pEngineClient->RequestInternetServerList();
	return QString::number( handle, 16 );
#else
	return QString::number( (uint)m_pEngineClient->RequestInternetServerList(), 16 );
#endif
}

QString BlackMesaUIEngineClient::requestLANServerList()
{
#if defined( __LP64__ ) || defined( _WIN64 )
	return HandleToHex( m_pEngineClient->RequestLANServerList() );
#elif defined( _WIN32 ) && defined( _M_IX86 )
	const uint handle = (uint)m_pEngineClient->RequestLANServerList();
	return QString::number( handle, 16 );
#else
	return QString::number( (uint)m_pEngineClient->RequestLANServerList(), 16 );
#endif
}

QString BlackMesaUIEngineClient::requestSpectatorServerList()
{
#if defined( __LP64__ ) || defined( _WIN64 )
	return HandleToHex( m_pEngineClient->RequestSpectatorServerList() );
#elif defined( _WIN32 ) && defined( _M_IX86 )
	const uint handle = (uint)m_pEngineClient->RequestSpectatorServerList();
	return QString::number( handle, 16 );
#else
	return QString::number( (uint)m_pEngineClient->RequestSpectatorServerList(), 16 );
#endif
}

QString BlackMesaUIEngineClient::readAllText( const QString &fileName, const QString &pathId )
{
	void *hFile = m_pEngineClient->OpenFile( fileName.toLatin1().constData(), "rb", pathId.toLatin1().constData() );
	if ( !hFile )
		return QString();

#if defined( _WIN32 ) && defined( _M_IX86 )
	const unsigned int size = m_pEngineClient->SizeFile( hFile );
	QByteArray fileData( size, 0 );
#else
	QByteArray fileData( m_pEngineClient->SizeFile( hFile ), 0 );
#endif
	m_pEngineClient->ReadFile( fileData.data(), fileData.size(), hFile );
	m_pEngineClient->CloseFile( hFile );

	return QTextCodec::codecForUtfText( fileData, QTextCodec::codecForName( "UTF-8" ) )->toUnicode( fileData );
}

void BlackMesaUIEngineClient::updateInitializationProperties()
{
	setGameDirectory( QString::fromLatin1( m_pEngineClient->GetGameDirectory() ).trimmed() );
	setEngineBuildNumber( m_pEngineClient->GetEngineBuildNumber() );
	setProductVersionString( QString::fromLatin1( m_pEngineClient->GetProductVersionString() ).trimmed() );
	setClientVersion( m_pEngineClient->GetClientVersion() );
	setSteamApplicationId( m_pEngineClient->GetSteamApplicationId() );
}

void BlackMesaUIEngineClient::updateSessionProperties()
{
	setIsInGame( m_pEngineClient->IsInGame() );
	setIsInMultiplayerMode( m_pEngineClient->IsInMultiplayerMode() );
	setIsLevelMainMenuBackground( m_pEngineClient->IsLevelMainMenuBackground() );
	setMaxClients( m_pEngineClient->GetMaxClients() );

	char szBuffer[16384];
	m_pEngineClient->GetChapterName( szBuffer, sizeof( szBuffer ) );
	setChapterName( QString::fromLatin1( szBuffer ).trimmed() );
	m_pEngineClient->GetMainMenuBackgroundName( szBuffer, sizeof( szBuffer ) );
	setMainMenuBackgroundName( QString::fromLatin1( szBuffer ).trimmed() );

	setLevelName( QString::fromLatin1( m_pEngineClient->GetLevelName() ).trimmed() );
	setLevelNameShort( QString::fromLatin1( m_pEngineClient->GetLevelNameShort() ).trimmed() );
	setLevelVersion( m_pEngineClient->GetLevelVersion() );
}

void BlackMesaUIEngineClient::updateInterfaceProperties()
{
	setShouldUpdateProgressBar( m_pEngineClient->ShouldUpdateProgressBar() );
	setRootPanelVisibility( m_pEngineClient->GetRootPanelVisibility() );
}

void BlackMesaUIEngineClient::updateInputProperties()
{
	setControllerType( QString::fromLatin1( m_pEngineClient->GetControllerType() ).trimmed() );
}

// ui_theme is read again every 500 ms, so changing it in the console switches the theme without a restart.
void BlackMesaUIEngineClient::updateConfigurationProperties()
{
	setCurrentSceneName( getConsoleVariableAsString( "ui_theme" ) );
}

void BlackMesaUIEngineClient::updateVideoProperties()
{
	setIsWindowedMode( m_pEngineClient->IsWindowedMode() );
	setIsWindowedBorderlessMode( m_pEngineClient->IsWindowedBorderlessMode() );
}

void BlackMesaUIEngineClient::updateComplexProperties()
{
	updateInputProperties();
	updateConfigurationProperties();
	updateVideoProperties();
}

// The Workshop item's preview picture, which the game keeps in addons/preview; empty until it is there.
QString BlackMesaUIEngineClient::workshopPreviewSource( unsigned long long publishedFileId )
{
	const QStringList entries = listDirectoryEntries( QString( "addons/preview/previewfile_%1.*" ).arg( publishedFileId ), "MOD" );
	return entries.isEmpty() ? QString() : "image://game/" + entries.first();
}

BlackMesaUIEngineClient::~BlackMesaUIEngineClient()
{
	delete m_pConsoleTimer;
	m_pConsoleTimer = NULL;
	delete m_pSimplePropertiesTimer;
	m_pSimplePropertiesTimer = NULL;
	delete m_pComplexPropertiesTimer;
	m_pComplexPropertiesTimer = NULL;
}

BlackMesaUIEngineClient::BlackMesaUIEngineClient( IProxyUIEngineClient *pEngineClient, QObject *parent ) : QObject( parent ),
	m_isInGame( false ),
	m_isInMultiplayerMode( false ),
	m_isLevelMainMenuBackground( false ),
	m_maxClients( 0 ),
	m_levelVersion( 0 ),
	m_engineBuildNumber( 0 ),
	m_clientVersion( 0 ),
	m_isWindowedMode( false ),
	m_isWindowedBorderlessMode( false ),
	m_steamApplicationId( 0 ),
	m_shouldUpdateProgressBar( false ),
	m_rootPanelVisibility( false ),
	m_pEngineClient( pEngineClient ),
	m_pConsoleTimer( NULL ),
	m_pSimplePropertiesTimer( NULL ),
	m_pComplexPropertiesTimer( NULL )
{
	m_pConsoleTimer = new QTimer();
	m_pConsoleTimer->setSingleShot( false );
	m_pConsoleTimer->setInterval( 100 );
	connect( m_pConsoleTimer, &QTimer::timeout, this, &BlackMesaUIEngineClient::spewConsoleMessages );
	m_pConsoleTimer->start();

	// In Qt 5.9 the three-argument overload uses the sender as context and connects directly.
#if defined( _WIN32 ) && defined( _M_IX86 )
#define CONNECT_PROPERTY( signal, handler ) connect( this, &BlackMesaUIEngineClient::signal, handler )
#else
#define CONNECT_PROPERTY( signal, handler ) connect( this, &BlackMesaUIEngineClient::signal, this, handler, Qt::DirectConnection )
#endif
	CONNECT_PROPERTY( shouldUpdateProgressBarChanged, [this]( const bool &value )
	{
		m_pEngineClient->SetShouldUpdateProgressBar( value );
	} );

	CONNECT_PROPERTY( rootPanelVisibilityChanged, [this]( const bool &value )
	{
		m_pEngineClient->SetRootPanelVisibility( value );
	} );

	// A theme is ui/themes/<ui_theme>/main.qml. A name without that file gets the default theme.
	CONNECT_PROPERTY( currentSceneNameChanged, [this]( const QString &sceneName )
	{
		QString scenePath = QString( "ui/themes/%1/main.qml" ).arg( sceneName );
		void *hFile = m_pEngineClient->OpenFile( scenePath.toLatin1().constData(), "rb", "GAME" );
		if ( !hFile )
		{
			setCurrentScenePath( "vfs:///ui/themes/default/main.qml" );
			return;
		}

		m_pEngineClient->CloseFile( hFile );
		setCurrentScenePath( QString( "vfs:///%1" ).arg( scenePath ) );
	} );
#undef CONNECT_PROPERTY

	m_pSimplePropertiesTimer = new QTimer();
	m_pSimplePropertiesTimer->setSingleShot( false );
	m_pSimplePropertiesTimer->setInterval( 50 );
	connect( m_pSimplePropertiesTimer, &QTimer::timeout, this, &BlackMesaUIEngineClient::updateSimpleProperties );
	m_pSimplePropertiesTimer->start();
	updateSimpleProperties();

	m_pComplexPropertiesTimer = new QTimer();
	m_pComplexPropertiesTimer->setSingleShot( false );
	m_pComplexPropertiesTimer->setInterval( 500 );
	connect( m_pComplexPropertiesTimer, &QTimer::timeout, this, &BlackMesaUIEngineClient::updateComplexProperties );
	m_pComplexPropertiesTimer->start();
	updateComplexProperties();

	updateInitializationProperties();
	updateSessionProperties();
	updateInterfaceProperties();
	updateInputProperties();
	updateConfigurationProperties();
	updateVideoProperties();

	QCoreApplication::processEvents();
}

void BlackMesaUIEngineClient::spewConsoleMessages()
{
	QMutexLocker locker( &m_ConsoleMutex );
	emit gameConsoleMessagesReceived( m_ConsoleMessages );
	m_ConsoleMessages.clear();
}

#ifdef Q_OS_MAC
void BlackMesaUIEngineClient::clearConsoleMessages()
{
	QMutexLocker locker( &m_ConsoleMutex );
	m_ConsoleMessages.clear();
	emit gameConsoleCleared();
}
#endif

QVariantList BlackMesaUIEngineClient::getAvailableMultiplayerModels()
{
	int nCount = 0;
	m_pEngineClient->GetAvailableMultiplayerModels( &nCount, NULL );
	QVector<ProxyUIMultiplayerModel> models( nCount );
	m_pEngineClient->GetAvailableMultiplayerModels( &nCount, models.data() );

	QVariantList list;
	for ( const ProxyUIMultiplayerModel &model : models )
	{
		QVariantMap map;
		map["name"] = QString( model.name );
		map["model"] = QString( model.model );
		map["skins"] = model.skins;
		list.append( QVariant::fromValue( map ) );
	}
	return list;
}

// The key is "skin" here (the chosen one) and "skins" (how many) in getAvailableMultiplayerModels.
QVariantMap BlackMesaUIEngineClient::getCurrentMultiplayerModel()
{
	ProxyUIMultiplayerModel model;
	m_pEngineClient->GetCurrentMultiplayerModel( &model );

	QVariantMap map;
	map["name"] = model.name;
	map["model"] = model.model;
	map["skin"] = model.skins;
	return map;
}

QVariantList BlackMesaUIEngineClient::listVideoModes()
{
	int nCount = 0;
	m_pEngineClient->ListVideoModes( &nCount, NULL );
	QVector<ProxyUIVideoModeDescription> modes( nCount );
	m_pEngineClient->ListVideoModes( &nCount, modes.data() );

	QVariantList list;
	for ( const ProxyUIVideoModeDescription &mode : modes )
	{
		QVariantMap map;
		map["width"] = mode.width;
		map["height"] = mode.height;
		map["bitsPerPixel"] = mode.bitsPerPixel;
		map["refreshRate"] = mode.refreshRate;
		list.append( QVariant::fromValue( map ) );
	}
	return list;
}

QVariantList BlackMesaUIEngineClient::listSaveEntries()
{
	int nCount = 0;
	m_pEngineClient->ListSaveEntries( &nCount, NULL );
	QVector<ProxyUISaveEntry> entries( nCount );
	m_pEngineClient->ListSaveEntries( &nCount, entries.data() );

	QVariantList list;
	for ( const ProxyUISaveEntry &entry : entries )
	{
		QVariantMap map;
		QString baseName = QFileInfo( QString( entry.fileName ) ).baseName();
		map["name"] = baseName;
		map["comment"] = QString( entry.comment );
		map["map"] = QString( entry.map );
		map["chapter"] = QString( entry.chapter );
		map["elapsedSeconds"] = entry.elapsedSeconds;
		map["dateCreated"] = QDateTime::fromSecsSinceEpoch( entry.dateCreated );
		map["fileSize"] = entry.fileSize;
		map["thumbnailUrl"] = QString( "image://game/save/%1.tga" ).arg( baseName );
		map["skillLevel"] = entry.skillLevel;
		map["skillPuzzleLevel"] = entry.skillPuzzleLevel;
		list.append( QVariant::fromValue( map ) );
	}
	return list;
}

QVariantList BlackMesaUIEngineClient::listAchievementEntries()
{
	int nCount = 0;
	m_pEngineClient->ListAchievementEntries( &nCount, NULL );
	QVector<ProxyUIAchievementEntry> entries( nCount );
	m_pEngineClient->ListAchievementEntries( &nCount, entries.data() );

	QVariantList list;
	for ( const ProxyUIAchievementEntry &entry : entries )
	{
		QVariantMap map;
		QString name = QString::fromUtf8( entry.name );
		map["name"] = getLocalizedString( QString( "#%1_NAME" ).arg( name ) );
		map["description"] = getLocalizedString( QString( "#%1_DESC" ).arg( name ) );
		map["count"] = entry.count;
		map["goal"] = entry.goal;
		map["isAchieved"] = entry.isAchieved;
		map["shouldHideUntilAchieved"] = entry.shouldHideUntilAchieved;
		map["imageSourceUnlocked"] = QString( "image://game/materials/vgui/achievements/%1.vtf" ).arg( name.toLower() );
		map["imageSourceLocked"] = QString( "image://game/materials/vgui/achievements/%1_bw.vtf" ).arg( name.toLower() );
		list.append( QVariant::fromValue( map ) );
	}
	return list;
}

QVariantList BlackMesaUIEngineClient::listDlcEntries()
{
	int nCount = 0;
	m_pEngineClient->ListDlcEntries( &nCount, NULL );
	QVector<ProxyUIDlcEntry> entries( nCount );
	m_pEngineClient->ListDlcEntries( &nCount, entries.data() );

	QVariantList list;
	for ( const ProxyUIDlcEntry &entry : entries )
	{
		if ( !entry.appId )
			continue;

		QVariantMap map;
		map["appId"] = entry.appId;
		map["name"] = QString::fromUtf8( entry.name, qstrnlen( entry.name, sizeof( entry.name ) ) );
		map["isOwned"] = entry.isOwned;
		map["isInstalled"] = entry.isInstalled;

		QString imagePath = QString( "ui/campaign/images/dlc/%1.png" ).arg( entry.appId );
		QString cachedImagePath = QString( "cache/dlc/%1.jpg" ).arg( entry.appId );
		map["imageSource"] = fileExists( imagePath, "GAME" ) ? "image://game/" + imagePath :
			fileExists( cachedImagePath, "GAME" ) ? "image://game/" + cachedImagePath : QString();
		list.append( QVariant::fromValue( map ) );
	}
	return list;
}

// Lines collect here and reach QML together every 100 ms (spewConsoleMessages).
void BlackMesaUIEngineClient::printConsoleMessage( const QColor &color, const QString &text )
{
	QMutexLocker locker( &m_ConsoleMutex );
	QStringList lines = ( text.endsWith( '\n' ) ? text.left( text.length() - 1 ) : text ).split( '\n' );
	for ( const QString &line : lines )
	{
		QVariantMap map;
		map["color"] = color;
		map["text"] = line;
		m_ConsoleMessages.append( QVariant::fromValue( map ) );
	}
}

// Every campaigns/*.json in the search paths, as parsed: extra keys pass through to QML untouched. This is how a Workshop
// campaign gets on the menu. See campaigns/blackmesa.json for the format. Added or changed here:
//   isOfficial   true only for the file named campaigns/blackmesa.json; that one sorts first
//   imageSource  one chapter with a picture: that picture; no picture that exists: the Workshop item's preview
// A file that isn't valid JSON is skipped without a message.
QJsonArray BlackMesaUIEngineClient::listCampaignEntries()
{
	QJsonArray campaigns;
	QStringList campaignFiles = listDirectoryEntries( "campaigns/*.json", "GAME" );
	for ( const QString &campaignFile : campaignFiles )
	{
		if ( isDirectory( campaignFile, "GAME" ) )
			continue;

		QString campaignText = readAllText( campaignFile, "GAME" );
		if ( campaignText.isNull() )
			continue;

		QJsonDocument campaignDocument = QJsonDocument::fromJson( campaignText.toUtf8() );
		if ( campaignDocument.isObject() )
		{
			QJsonObject campaign = campaignDocument.object();
			bool isOfficial = campaignFile == "campaigns/blackmesa.json";
			campaign.insert( "isOfficial", QJsonValue( isOfficial ) );

			static const QString gameImagePrefix = "image://game/";

			auto hasGameImage = [this]( const QString &source )
			{
				return source.startsWith( gameImagePrefix ) && fileExists( source.mid( gameImagePrefix.length() ), "GAME" );
			};

			QJsonArray chapters = campaign["chapters"].toArray();
			QString chapterImageSource = chapters.size() == 1 ? chapters.first().toObject()[QString( "imageSource" )].toString() : QString();

			bool hasImage = true;
			if ( !isOfficial && hasGameImage( chapterImageSource ) )
				campaign.insert( "imageSource", QJsonValue( chapterImageSource ) );
			else
				hasImage = hasGameImage( campaign["imageSource"].toString() );

			const quint64 workshopItemId = !isOfficial && !hasImage
				? m_pEngineClient->GetWorkshopItemIdForFile( campaignFile.toLatin1().constData(), "GAME" ) : 0;
			QString workshopImageSource = workshopItemId ? workshopPreviewSource( workshopItemId ) : QString();

			if ( !workshopImageSource.isEmpty() )
				campaign.insert( "imageSource", QJsonValue( workshopImageSource ) );

			campaigns.append( campaign );
		}
	}


#ifdef Q_OS_MAC
	QList<QJsonValue> items;
	for ( int i = 0; i < campaigns.size(); ++i )
		items.append( campaigns.at( i ) );
	std::sort( items.begin(), items.end(), []( const QJsonValue &a, const QJsonValue &b )
	{
#ifdef PLATFORM_64BITS
		return a.toObject()["isOfficial"].toBool() && !b.toObject()["isOfficial"].toBool();
#else
		return a.toObject()["isOfficial"].toBool();
#endif
	} );
	QJsonArray sorted;
	for ( const QJsonValue &v : items )
		sorted.append( v );
	return sorted;
#else
	std::sort( campaigns.begin(), campaigns.end(), []( const QJsonValue &a, const QJsonValue &b )
	{
		return a.toObject()["isOfficial"].toBool();
	} );
	return campaigns;
#endif
}

// Subscribed items, without those that provide a campaign: they are already in listCampaignEntries.
QVariantList BlackMesaUIEngineClient::listWorkshopItems()
{
	int nCount = 0;
	m_pEngineClient->ListWorkshopItems( &nCount, NULL );
	QVector<ProxyUIWorkshopItem> items( nCount );
	if ( nCount > 0 )
	{
		m_pEngineClient->ListWorkshopItems( &nCount, items.data() );
		items.resize( nCount );
	}

	QSet<quint64> campaignItems;
	for ( const QString &campaignFile : listDirectoryEntries( "campaigns/*.json", "GAME" ) )
	{
		if ( campaignFile == "campaigns/blackmesa.json" || isDirectory( campaignFile, "GAME" ) )
			continue;

		quint64 workshopItemId = m_pEngineClient->GetWorkshopItemIdForFile( campaignFile.toLatin1().constData(), "GAME" );
		if ( workshopItemId )
			campaignItems.insert( workshopItemId );
	}

	QVariantList list;
	for ( const ProxyUIWorkshopItem &item : items )
	{
		if ( !item.id || campaignItems.contains( item.id ) )
			continue;

		QString title = QString::fromUtf8( item.title, qstrnlen( item.title, sizeof( item.title ) ) ).trimmed();

		QVariantMap map;
		map["id"] = QString::number( item.id );
		map["title"] = title.isEmpty() ? QString::number( item.id ) : title;
		map["imageSource"] = workshopPreviewSource( item.id );
		map["isMounted"] = item.isMounted;
		list.append( QVariant::fromValue( map ) );
	}

	std::sort( list.begin(), list.end(), []( const QVariant &a, const QVariant &b )
	{
		return a.toMap()["title"].toString().localeAwareCompare( b.toMap()["title"].toString() ) < 0;
	} );
	return list;
}

// Multiplayer maps from Workshop items. Only names starting with dm_ or tdm_ are listed. The picture is
// materials/vgui/multiplayer/map_backgrounds/<map>_0_widescreen_16_10.vtf, else the item's preview.
QVariantList BlackMesaUIEngineClient::listWorkshopMaps()
{
	QVariantList list;
	QSet<QString> mapNames;
	for ( const QString &mapFile : listDirectoryEntries( "maps/*.bsp", "GAME" ) )
	{
		QString mapName = QFileInfo( mapFile ).completeBaseName();
		const bool isDeathmatch = mapName.startsWith( "dm_", Qt::CaseInsensitive ) || mapName.startsWith( "tdm_", Qt::CaseInsensitive );
		if ( !isDeathmatch || mapNames.contains( mapName.toLower() ) )
			continue;

		quint64 workshopItemId = m_pEngineClient->GetWorkshopItemIdForFile( mapFile.toLatin1().constData(), "GAME" );
		if ( !workshopItemId )
			continue;

		mapNames.insert( mapName.toLower() );

		QString imagePath = QString( "materials/vgui/multiplayer/map_backgrounds/%1_0_widescreen_16_10.vtf" ).arg( mapName );

		QVariantMap map;
		map["name"] = mapName;
		map["imageSource"] = fileExists( imagePath, "GAME" ) ? "image://game/" + imagePath : workshopPreviewSource( workshopItemId );
		map["workshopItemId"] = QString::number( workshopItemId );
		list.append( QVariant::fromValue( map ) );
	}

	std::sort( list.begin(), list.end(), []( const QVariant &a, const QVariant &b )
	{
		return a.toMap()["name"].toString().compare( b.toMap()["name"].toString(), Qt::CaseInsensitive ) < 0;
	} );
	return list;
}

QVariantList BlackMesaUIEngineClient::listModEntries()
{
	int nCount = 0;
	m_pEngineClient->ListModEntries( &nCount, NULL );
	QVector<ProxyUIModEntry> entries( nCount );
	m_pEngineClient->ListModEntries( &nCount, entries.data() );

	QVariantList list;
	for ( const ProxyUIModEntry &entry : entries )
	{
		QVariantMap map;
		map["workshopId"] = QString::number( entry.workshopId );
		map["title"] = QString::fromUtf8( entry.title );
		map["developer"] = QString::fromUtf8( entry.developer );
		map["gameDirectory"] = QString::fromUtf8( entry.gameDirectory );
		map["isLocal"] = entry.isLocal;
		map["isActive"] = entry.isActive;
		list.append( QVariant::fromValue( map ) );
	}
	return list;
}

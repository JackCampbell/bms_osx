#if defined( _WIN32 ) && defined( _M_IX86 )
// MSVC emits Qt imports in declaration order. Include these before the project headers.
#include <QMetaObject>
#include <QIODevice>
#include <QVariant>
#endif

#include "BlackMesaUINetworkAccessManager.h"
#include "BlackMesaUIInstance.h"
#include "IProxyUIEngineClient.h"

#include <QVariant>
#include <QDebug>

qint64 BlackMesaUINetworkReply::size() const
{
	return m_nSize;
}

bool BlackMesaUINetworkReply::isSequential() const
{
	return true;
}

void BlackMesaUINetworkReply::abort()
{
	close();
}

qint64 BlackMesaUINetworkReply::readData( char *data, qint64 maxSize )
{
#ifdef Q_OS_MAC
	if ( m_macSource.isOpen() )
		return m_macSource.atEnd() ? -1 : m_macSource.read( data, maxSize );
#endif
	IProxyUIEngineClient *pEngineClient = m_pInstance->engineUIClient();
	if ( !m_hFile )
		return -1;

	qint64 nRead = pEngineClient->ReadFile( data, maxSize, m_hFile );

	if ( bytesAvailable() == 0 )
	{
		pEngineClient->CloseFile( m_hFile );
		m_hFile = NULL;
	}

	if ( nRead == 0 && bytesAvailable() == 0 )
		return -1;

	setAttribute( QNetworkRequest::HttpStatusCodeAttribute, 200 );
	setAttribute( QNetworkRequest::HttpReasonPhraseAttribute, QLatin1String( "OK" ) );
	return nRead;
}

void BlackMesaUINetworkReply::doFinished()
{
	setFinished( true );
	QMetaObject::invokeMethod( this, "finished", Qt::QueuedConnection );
}

BlackMesaUINetworkReply::BlackMesaUINetworkReply( const QNetworkRequest &request, BlackMesaUIInstance *pInstance )
	: QNetworkReply( NULL ), m_hFile( NULL ), m_nSize( 0 ), m_pInstance( pInstance )
{
	IProxyUIEngineClient *pEngineClient = m_pInstance->engineUIClient();

	setRequest( request );
	setUrl( request.url() );
	setOperation( QNetworkAccessManager::GetOperation );
	open( QIODevice::ReadOnly );

	QString path = url().path( QUrl::FullyDecoded );
	path = path.right( path.length() - 1 );

	m_hFile = pEngineClient->OpenFile( path.toLocal8Bit().constData(), "rb", "GAME" );
	if ( !m_hFile )
	{
		setError( QNetworkReply::ContentNotFoundError, QString( "VFS, Error Opening %1" ).arg( path ) );
		QMetaObject::invokeMethod( this, "error", Qt::QueuedConnection, Q_ARG( QNetworkReply::NetworkError, QNetworkReply::ContentNotFoundError ) );
		qDebug() << errorString().toUtf8().constData();
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
		doFinished();
		return;
#endif
	}
	else
	{
		m_nSize = pEngineClient->SizeFile( m_hFile );
#ifdef Q_OS_MAC
		serveMacSource( path );
#endif
#line 93
		setHeader( QNetworkRequest::ContentLengthHeader, QVariant( m_nSize ) );
		QMetaObject::invokeMethod( this, "metaDataChanged", Qt::QueuedConnection );
		QMetaObject::invokeMethod( this, "downloadProgress", Qt::QueuedConnection, Q_ARG( qint64, m_nSize ), Q_ARG( qint64, m_nSize ) );
		QMetaObject::invokeMethod( this, "readyRead", Qt::QueuedConnection );
	}

	doFinished();
}

#ifdef Q_OS_MAC
// The macOS port's rows of the Video options page, inserted into the retail page as it is read from the game's
// files, so a Steam update to that page is used as shipped. A row whose anchor is not found is left out (and
// logged); the page itself is then served unchanged.
static bool InsertMacRetinaRow( QByteArray &source )
{
	const int fovLabel = source.indexOf( "label: labels.video_fov," );
	const int index = fovLabel >= 0 ? source.lastIndexOf( "append({", fovLabel ) : -1;
	if ( source.contains( "key: \"video_retinaResolution\"" ) )
		return false;
	if ( index < 0 )
	{
		qWarning( "Video options: the Field of View row was not found; the Retina Resolution row is left out" );
		return false;
	}

	source.insert( index, R"QML(append({
                    label: "Retina Resolution",
                    type: "select",
                    valueType: "int",
                    value: "",
                    key: "video_retinaResolution",
                    cvar: "mat_hidpi",
                    options: [
                        { label: "Native pixels", value: "1" },
                        { label: "Window points", value: "0" }
                    ],
                    description_main: "Render at the display's backing resolution or use fewer pixels."
                });

                )QML" );
	return true;
}

#if defined( __aarch64__ ) || defined( __arm64__ )
// OpenGL or Metal (launcher.cpp: mat_renderer_mac, saved per install, applies at the next start), first under
// Advanced Settings. The Metal renderer is built for Apple silicon only.
static bool InsertMacRendererRow( QByteArray &source )
{
	if ( source.contains( "key: \"video_renderer_mac\"" ) )
		return false;
	static const char s_anchor[] = "label: L10n.strings.headers.advancedSettings,";
	const int label = source.indexOf( s_anchor );
	const int end = label >= 0 && source.indexOf( s_anchor, label + 1 ) < 0 ? source.indexOf( "});", label ) : -1;
	const int lineEnd = end >= 0 ? source.indexOf( '\n', end ) : -1;
	if ( lineEnd < 0 )
	{
		qWarning( "Video options: the Advanced Settings separator was not found; the Renderer row is left out" );
		return false;
	}

	source.insert( lineEnd + 1, R"QML(
                // macOS port: which renderer the next start uses (launcher.cpp, mat_renderer_mac).
                append({
                    label: "Renderer",
                    type: "select",
                    valueType: "int",
                    value: "",
                    key: "video_renderer_mac",
                    cvar: "mat_renderer_mac",
                    options: [
                        { label: "OpenGL", value: "0" },
                        { label: "Metal", value: "1" }
                    ],
                    description_main: "OpenGL or Metal. The change applies after restarting Black Mesa."
                });
)QML" );
	return true;
}
#endif

// utils.qml (BlackMesaUtils) scans only the router's current page for keyboard and controller navigation. It finds
// the router by its class name, which Qt 5.9 gives as QQuickStackView_QML_<n> and Qt 5.15 as
// StackView_QMLTYPE_<n>_QML_<n>. Without the second name the scan walks every page in the router, and navigation
// reaches the items of pages that are hidden or leaving.
static bool MatchMacStackView( QByteArray &source )
{
	static const char s_retail[] = "new RegExp(/^QQuickStackView.*$/)";
	const int index = source.indexOf( s_retail );
	if ( index < 0 )
	{
		qWarning( "BlackMesaUtils: the router's class pattern was not found; navigation may reach hidden pages" );
		return false;
	}

	source.replace( index, sizeof( s_retail ) - 1, "new RegExp(/^(QQuickStackView|StackView_QMLTYPE_).*$/)" );
	return true;
}

void BlackMesaUINetworkReply::serveMacSource( const QString &path )
{
	// The default theme lives in the game VPK. Change its pages as they are read, without writing an override into
	// the game content.
	const bool bVideo = path == QLatin1String( "ui/themes/default/routeview-video.qml" );
	const bool bUtils = path == QLatin1String( "ui/themes/default/utils.qml" );
	if ( !bVideo && !bUtils )
		return;

	IProxyUIEngineClient *pEngineClient = m_pInstance->engineUIClient();
	if ( m_nSize <= 0 || m_nSize > INT_MAX )
		return;

	QByteArray source( (int)m_nSize, Qt::Uninitialized );
	if ( pEngineClient->ReadFile( source.data(), source.size(), m_hFile ) != source.size() )
	{
		pEngineClient->SeekFile( m_hFile, 0, SEEK_SET );
		return;
	}

	bool bChanged = false;
	if ( bUtils )
		bChanged = MatchMacStackView( source );
	else
	{
		bChanged = InsertMacRetinaRow( source );
#if defined( __aarch64__ ) || defined( __arm64__ )
		bChanged = InsertMacRendererRow( source ) || bChanged;
#endif
	}
	if ( !bChanged )
	{
		pEngineClient->SeekFile( m_hFile, 0, SEEK_SET );
		return;
	}

	pEngineClient->CloseFile( m_hFile );
	m_hFile = NULL;
	m_macSource.setData( source );
	m_macSource.open( QIODevice::ReadOnly );
	m_nSize = source.size();
	setAttribute( QNetworkRequest::HttpStatusCodeAttribute, 200 );
	setAttribute( QNetworkRequest::HttpReasonPhraseAttribute, QLatin1String( "OK" ) );
}
#endif
#line 139

BlackMesaUINetworkAccessManager::BlackMesaUINetworkAccessManager( BlackMesaUIInstance *pInstance )
	: QNetworkAccessManager( NULL ), m_pInstance( pInstance )
{
}

QNetworkAccessManager *BlackMesaUINetworkAccessManagerFactory::create( QObject *parent )
{
	return new BlackMesaUINetworkAccessManager( m_pInstance );
}

BlackMesaUINetworkAccessManagerFactory::BlackMesaUINetworkAccessManagerFactory( BlackMesaUIInstance *pInstance )
	: m_pInstance( pInstance )
{
}

void BlackMesaUINetworkReply::close()
{
	IProxyUIEngineClient *pEngineClient = m_pInstance->engineUIClient();
	QNetworkReply::close();
#ifdef Q_OS_MAC
	m_macSource.close();
#endif
	if ( m_hFile )
	{
		pEngineClient->CloseFile( m_hFile );
		m_hFile = NULL;
	}
}

qint64 BlackMesaUINetworkReply::bytesAvailable() const
{
#ifdef Q_OS_MAC
	if ( m_macSource.isOpen() )
		return m_macSource.bytesAvailable() + QIODevice::bytesAvailable();
#endif
	IProxyUIEngineClient *pEngineClient = m_pInstance->engineUIClient();
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
	if ( !m_hFile )
		return QIODevice::bytesAvailable();

	return ( m_nSize - pEngineClient->TellFile( m_hFile ) ) + QIODevice::bytesAvailable();
#else
	if ( m_hFile )
		return ( m_nSize - pEngineClient->TellFile( m_hFile ) ) + QIODevice::bytesAvailable();

	return QIODevice::bytesAvailable();
#endif
}

QNetworkReply *BlackMesaUINetworkAccessManager::createRequest( Operation op, const QNetworkRequest &request, QIODevice *outgoingData )
{
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
	if ( request.url().scheme() != "vfs" )
		return QNetworkAccessManager::createRequest( op, request, outgoingData );

	return new BlackMesaUINetworkReply( request, m_pInstance );
#else
#ifdef Q_OS_MAC
	if ( request.url().scheme() == "vfs" || request.url().scheme() == "bmsfile" )
#else
	if ( request.url().scheme() == "vfs" )
#endif
		return new BlackMesaUINetworkReply( request, m_pInstance );

	return QNetworkAccessManager::createRequest( op, request, outgoingData );
#endif
}

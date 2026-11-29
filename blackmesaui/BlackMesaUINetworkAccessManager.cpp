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
	if ( m_videoOptions.isOpen() )
		return m_videoOptions.atEnd() ? -1 : m_videoOptions.read( data, maxSize );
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
	}
	else
	{
		m_nSize = pEngineClient->SizeFile( m_hFile );
#ifdef Q_OS_MAC
		if ( path == QLatin1String( "ui/themes/default/routeview-video.qml" ) )
			addMacVideoOptions();
#endif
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

// MSAA (mat_antialias: retail caps it at 0 on Windows and Linux; the Mac build allows 2x/4x/8x), right after the
// retail Anti-Aliasing row, which is FXAA. Only the sample counts the renderer supports are listed (the engine
// publishes them in mat_antialias_modes_mac); with none the row is left out. Apply runs the page's own
// "mat_savechanges", which resets the device with the new count and saves it in the video config.
static bool InsertMacMsaaRow( QByteArray &source, IProxyUIEngineClient *pEngineClient )
{
	if ( source.contains( "key: \"video_msaa_mac\"" ) )
		return false;
	const QStringList modes = QString::fromUtf8( pEngineClient->GetConsoleVariableAsString( "mat_antialias_modes_mac" ) )
		.split( QLatin1Char( ' ' ), Qt::SkipEmptyParts );
	if ( modes.isEmpty() )
		return false;
	static const char s_anchor[] = "key: \"video_antialiasing\",";
	const int key = source.indexOf( s_anchor );
	const int end = key >= 0 && source.indexOf( s_anchor, key + 1 ) < 0 ? source.indexOf( "});", key ) : -1;
	const int lineEnd = end >= 0 ? source.indexOf( '\n', end ) : -1;
	if ( lineEnd < 0 )
	{
		qWarning( "Video options: the Anti-Aliasing row was not found; the Multisample Anti-Aliasing row is left out" );
		return false;
	}

	QByteArray options = "{ label: values.off, value: \"0\" }";
	for ( const QString &mode : modes )
		options += QStringLiteral( ",\n                        { label: \"%1x\", value: \"%1\" }" ).arg( mode.toInt() ).toUtf8();
	source.insert( lineEnd + 1, QByteArray( R"QML(
                // macOS port: multisample anti-aliasing (mat_antialias).
                append({
                    label: "Multisample Anti-Aliasing",
                    type: "select",
                    valueType: "int",
                    value: "",
                    key: "video_msaa_mac",
                    cvar: "mat_antialias",
                    options: [
                        )QML" ) + options + R"QML(
                    ],
                    description_main: "Smooths the edges of geometry by rendering several samples per pixel. Works alongside FXAA. Higher values cost more."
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

void BlackMesaUINetworkReply::addMacVideoOptions()
{
	// The default theme lives in the game VPK. Insert the platform options
	// without writing an override into the game content.
	IProxyUIEngineClient *pEngineClient = m_pInstance->engineUIClient();
	if ( m_nSize <= 0 || m_nSize > INT_MAX )
		return;

	QByteArray source( (int)m_nSize, Qt::Uninitialized );
	if ( pEngineClient->ReadFile( source.data(), source.size(), m_hFile ) != source.size() )
	{
		pEngineClient->SeekFile( m_hFile, 0, SEEK_SET );
		return;
	}

	bool bChanged = InsertMacRetinaRow( source );
	bChanged = InsertMacMsaaRow( source, pEngineClient ) || bChanged;
#if defined( __aarch64__ ) || defined( __arm64__ )
	bChanged = InsertMacRendererRow( source ) || bChanged;
#endif
	if ( !bChanged )
	{
		pEngineClient->SeekFile( m_hFile, 0, SEEK_SET );
		return;
	}

	pEngineClient->CloseFile( m_hFile );
	m_hFile = NULL;
	m_videoOptions.setData( source );
	m_videoOptions.open( QIODevice::ReadOnly );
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
	m_videoOptions.close();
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
	if ( m_videoOptions.isOpen() )
		return m_videoOptions.bytesAvailable() + QIODevice::bytesAvailable();
#endif
	IProxyUIEngineClient *pEngineClient = m_pInstance->engineUIClient();
	if ( m_hFile )
		return ( m_nSize - pEngineClient->TellFile( m_hFile ) ) + QIODevice::bytesAvailable();

	return QIODevice::bytesAvailable();
}

QNetworkReply *BlackMesaUINetworkAccessManager::createRequest( Operation op, const QNetworkRequest &request, QIODevice *outgoingData )
{
#ifdef Q_OS_MAC
	if ( request.url().scheme() == "vfs" || request.url().scheme() == "bmsfile" )
#else
	if ( request.url().scheme() == "vfs" )
#endif
		return new BlackMesaUINetworkReply( request, m_pInstance );

	return QNetworkAccessManager::createRequest( op, request, outgoingData );
}

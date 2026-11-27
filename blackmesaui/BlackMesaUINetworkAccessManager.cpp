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
void BlackMesaUINetworkReply::addMacVideoOptions()
{
	// The default theme lives in the game VPK. Insert the platform option
	// beside Display Mode without writing an override into the game content.
	IProxyUIEngineClient *pEngineClient = m_pInstance->engineUIClient();
	if ( m_nSize <= 0 || m_nSize > INT_MAX )
		return;

	QByteArray source( (int)m_nSize, Qt::Uninitialized );
	if ( pEngineClient->ReadFile( source.data(), source.size(), m_hFile ) != source.size() )
	{
		pEngineClient->SeekFile( m_hFile, 0, SEEK_SET );
		return;
	}

	const int fovLabel = source.indexOf( "label: labels.video_fov," );
	const int index = fovLabel >= 0 ? source.lastIndexOf( "append({", fovLabel ) : -1;
	if ( index < 0 || source.contains( "video_retinaResolution" ) )
	{
		pEngineClient->SeekFile( m_hFile, 0, SEEK_SET );
		return;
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
	pEngineClient->CloseFile( m_hFile );
	m_hFile = NULL;
	m_videoOptions.setData( source );
	m_videoOptions.open( QIODevice::ReadOnly );
	m_nSize = source.size();
	setAttribute( QNetworkRequest::HttpStatusCodeAttribute, 200 );
	setAttribute( QNetworkRequest::HttpReasonPhraseAttribute, QLatin1String( "OK" ) );
}
#endif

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

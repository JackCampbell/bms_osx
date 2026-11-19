#include "BlackMesaUINetworkAccessManager.h"
#include "BlackMesaUIInstance.h"
#include "IProxyUIEngineClient.h"

#include <QVariant>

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
	if ( m_hFile )
	{
		pEngineClient->CloseFile( m_hFile );
		m_hFile = NULL;
	}
}

qint64 BlackMesaUINetworkReply::bytesAvailable() const
{
	IProxyUIEngineClient *pEngineClient = m_pInstance->engineUIClient();
	if ( m_hFile )
		return ( m_nSize - pEngineClient->TellFile( m_hFile ) ) + QIODevice::bytesAvailable();

	return QIODevice::bytesAvailable();
}

QNetworkReply *BlackMesaUINetworkAccessManager::createRequest( Operation op, const QNetworkRequest &request, QIODevice *outgoingData )
{
	if ( request.url().scheme() == "vfs" )
		return new BlackMesaUINetworkReply( request, m_pInstance );

	return QNetworkAccessManager::createRequest( op, request, outgoingData );
}

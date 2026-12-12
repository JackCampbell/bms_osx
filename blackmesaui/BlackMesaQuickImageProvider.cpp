//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: QML image provider reading through the engine's filesystem
//
//===========================================================================//

#include "BlackMesaQuickImageProvider.h"
#include "BlackMesaUIInstance.h"
#include "IProxyUIEngineClient.h"

#include <QDebug>
#include <QPainter>
#include <QSvgRenderer>
#include <string.h>

#if defined( _WIN32 ) && defined( _M_IX86 )
static QImage RenderSvg( const QByteArray &data, QSize *size, const QSize &requestedSize )
{
	QSvgRenderer renderer( data );
	if ( !renderer.isValid() )
		return QImage();

	QSize imageSize = renderer.defaultSize();
	if ( size )
		*size = imageSize;

	QSize scaledSize = imageSize;
	if ( requestedSize.width() > 0 && requestedSize.height() > 0 )
		scaledSize = requestedSize;
	else if ( requestedSize.width() > 0 && imageSize.width() > 0 )
		scaledSize = QSize( requestedSize.width(), qRound( qreal( imageSize.height() * requestedSize.width() ) / imageSize.width() ) );
	else if ( requestedSize.height() > 0 && imageSize.height() > 0 )
		scaledSize = QSize( qRound( qreal( imageSize.width() * requestedSize.height() ) / imageSize.height() ), requestedSize.height() );

	if ( scaledSize.isEmpty() )
		return QImage();

	QImage image( scaledSize, QImage::Format_ARGB32_Premultiplied );
	image.fill( Qt::transparent );
	QPainter painter( &image );
	painter.setRenderHint( QPainter::Antialiasing, true );
	renderer.render( &painter );
	painter.end();
	return image;
}
#endif

static QImage ScaleToRequestedSize( const QImage &image, const QSize &requestedSize )
{
#if defined( _WIN32 ) && defined( _M_IX86 )
	if ( image.isNull() )
		return image;
#else
	if ( !image.isNull() )
#endif
	{
		QSize scaledSize = image.size();
		if ( requestedSize.width() > 0 && requestedSize.height() > 0 )
			scaledSize = requestedSize;
		else if ( requestedSize.width() > 0 )
			scaledSize = QSize( requestedSize.width(), qMax( 1, qRound( qreal( requestedSize.width() * image.height() ) / image.width() ) ) );
		else if ( requestedSize.height() > 0 )
			scaledSize = QSize( qMax( 1, qRound( qreal( requestedSize.height() * image.width() ) / image.height() ) ), requestedSize.height() );

		if ( scaledSize != image.size() )
			return image.scaled( scaledSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation );
	}

	return image;
}

static bool ReadGameFile( IProxyUIEngineClient *pEngineClient, const QString &fileName, QByteArray *pData )
{
	void *hFile = pEngineClient->OpenFile( fileName.toLatin1().constData(), "rb", "GAME" );
	if ( !hFile )
		return false;

	pData->resize( pEngineClient->SizeFile( hFile ) );
	pEngineClient->ReadFile( pData->data(), pData->size(), hFile );
	pEngineClient->CloseFile( hFile );
	return true;
}

QPixmap BlackMesaQuickImageProvider::requestPixmap( const QString &id, QSize *size, const QSize &requestedSize )
{
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
	if ( !m_pParentInstance )
		return QPixmap();
	if ( !m_pParentInstance->engineUIClient() )
		return QPixmap();

	return QPixmap::fromImage( requestImage( id, size, requestedSize ) );
#else
	if ( m_pParentInstance && m_pParentInstance->engineUIClient() )
		return QPixmap::fromImage( requestImage( id, size, requestedSize ) );

	return QPixmap();
#endif
}

BlackMesaQuickImageProvider::~BlackMesaQuickImageProvider()
{
	qDebug() << "Attached QuickImageProvider Types Are Deleted With QML Engine";
}

BlackMesaQuickImageProvider::BlackMesaQuickImageProvider( ImageType type, Flags flags )
	: QQuickImageProvider( type, flags ),
	m_pParentInstance( nullptr )
{
}

void BlackMesaQuickImageProvider::setParentInstance( BlackMesaUIInstance *pParentInstance )
{
	m_pParentInstance = pParentInstance;
}

QImage BlackMesaQuickImageProvider::requestImage( const QString &id, QSize *size, const QSize &requestedSize )
{
#if defined( _WIN32 ) && defined( _M_IX86 )
	if ( !m_pParentInstance )
		return QImage();
	if ( !m_pParentInstance->engineUIClient() )
#else
	if ( !m_pParentInstance || !m_pParentInstance->engineUIClient() )
#endif
		return QImage();

	IProxyUIEngineClient *pEngineClient = m_pParentInstance->engineUIClient();

	QString format;
	if ( id.endsWith( ".png", Qt::CaseInsensitive ) )
		format = "PNG";
	if ( id.endsWith( ".jpg", Qt::CaseInsensitive ) || id.endsWith( ".jpeg", Qt::CaseInsensitive ) )
		format = "JPG";
	if ( id.endsWith( ".gif", Qt::CaseInsensitive ) )
		format = "GIF";
	if ( id.endsWith( ".webp", Qt::CaseInsensitive ) )
		format = "WEBP";

	if ( id.endsWith( ".svg", Qt::CaseInsensitive ) )
	{
		QByteArray data;
		if ( !ReadGameFile( pEngineClient, id, &data ) )
			return QImage();

#if defined( _WIN32 ) && defined( _M_IX86 )
		return RenderSvg( data, size, requestedSize );
#else
		QSvgRenderer renderer( data );
		if ( !renderer.isValid() )
			return QImage();

		QSize imageSize = renderer.defaultSize();
		if ( size )
			*size = imageSize;

		QSize scaledSize = imageSize;
		if ( requestedSize.width() > 0 )
		{
			if ( requestedSize.height() > 0 )
				scaledSize = requestedSize;
			else if ( imageSize.width() > 0 )
				scaledSize = QSize( requestedSize.width(), qRound( qreal( imageSize.height() * requestedSize.width() ) / imageSize.width() ) );
		}
		else if ( requestedSize.height() > 0 && imageSize.height() > 0 )
		{
			scaledSize = QSize( qRound( qreal( imageSize.width() * requestedSize.height() ) / imageSize.height() ), requestedSize.height() );
		}

		if ( scaledSize.isEmpty() )
			return QImage();

		QImage image( scaledSize, QImage::Format_ARGB32_Premultiplied );
		image.fill( Qt::transparent );
		QPainter painter( &image );
		painter.setRenderHint( QPainter::Antialiasing, true );
		renderer.render( &painter );
		painter.end();
		return image;
#endif
	}
	else if ( !format.isEmpty() )
	{
		QByteArray data;
		if ( !ReadGameFile( pEngineClient, id, &data ) )
			return QImage();

		QImage image;
		image.loadFromData( data, format.toLatin1().constData() );
		*size = image.size();
		return ScaleToRequestedSize( image, requestedSize );
	}
	else if ( id.endsWith( ".vtf", Qt::CaseInsensitive ) || id.endsWith( ".tga", Qt::CaseInsensitive ) )
	{
		int width = 0;
		int height = 0;
		if ( id.endsWith( ".vtf", Qt::CaseInsensitive ) )
			pEngineClient->LoadVTFImage( id.toLatin1().constData(), &width, &height, nullptr );
		else
			pEngineClient->LoadTGAImage( id.toLatin1().constData(), &width, &height, nullptr );

		if ( width && height )
		{
			QByteArray data;
			data.resize( width * height * 4 );
			if ( id.endsWith( ".vtf", Qt::CaseInsensitive ) )
				pEngineClient->LoadVTFImage( id.toLatin1().constData(), &width, &height, (unsigned char *)data.data() );
			else
				pEngineClient->LoadTGAImage( id.toLatin1().constData(), &width, &height, (unsigned char *)data.data() );

			QImage image( width, height, QImage::Format_RGBA8888 );
			for ( int y = 0; y < image.height(); y++ )
				memcpy( image.scanLine( y ), data.constData() + image.bytesPerLine() * y, image.bytesPerLine() );

			*size = image.size();
			return ScaleToRequestedSize( image, requestedSize );
		}
#if defined( _WIN32 ) && defined( _M_IX86 )
		return QImage();
#endif
	}

	return QImage();
}

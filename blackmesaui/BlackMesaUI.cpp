//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Module entry point and Qt message routing
//
//===========================================================================//

#include "BlackMesaUI.h"
#include "BlackMesaUIInstance.h"
#include "BlackMesaUIEngineClient.h"

#include <QThread>
#include <QColor>
#include <stdio.h>
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
#include <qt_windows.h>
#endif

// Prints Qt and QML messages (console.log, QML errors) to the game console. Installed only when the game was started
// with -dev, -developer or -verbose; without one of those a QML error shows nothing in the console.
void uiMessageHandler( QtMsgType type, const QMessageLogContext &context, const QString &message )
{
	Qt::HANDLE threadId = QThread::currentThreadId();

	QString typeName( "Qt:" );
	switch ( type )
	{
	case QtDebugMsg:
		typeName += "Debug";
		break;
	case QtInfoMsg:
		typeName += "Info";
		break;
	case QtWarningMsg:
		typeName += "Warning";
		break;
	case QtCriticalMsg:
		typeName += "Critical";
		break;
	case QtFatalMsg:
		typeName += "Fatal";
		break;
	}

	QString formattedMessage = QString( "%1 (Thread Id: %2): %3 (%4:%5, %6)\n" )
		.arg( typeName )
		.arg( reinterpret_cast<quintptr>( threadId ) )
		.arg( message )
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
		.arg( context.file )
		.arg( context.line )
		.arg( context.function );
#else
		.arg( QString( context.file ) )
		.arg( context.line )
		.arg( QString( context.function ) );
#endif

#if defined( Q_OS_WIN ) && !defined( _WIN64 )
	OutputDebugStringA( formattedMessage.toLatin1().constData() );
	printf( "[BlackMesaUI]: %s", formattedMessage.toLatin1().constData() );
#else
	printf( "[BlackMesaUI]: %s", formattedMessage.toLocal8Bit().constData() );
#endif

	BlackMesaUIInstance *pInstance = BlackMesaUIInstance::lastCreatedInstance();
	if ( pInstance )
	{
		BlackMesaUIEngineClient *pEngineClient = pInstance->publicEngineUIClient();
		if ( pEngineClient )
			pEngineClient->printConsoleMessage( QColor( Qt::lightGray ), QString( "[BlackMesaUI]: %1" ).arg( formattedMessage ) );
	}
}

int uiRoundUpPowerOfTwo( int value )
{
#if defined( Q_OS_WIN ) && !defined( _WIN64 )
	value = ( value < 0 ? 0 : value ) - 1;
#else
	value = qMax( value, 0 ) - 1;
#endif
	value |= value >> 1;
	value |= value >> 2;
	value |= value >> 4;
	value |= value >> 8;
	return value + 1;
}

extern "C" Q_DECL_EXPORT void *CreateInterface( const char *pName, int *pReturnCode )
{
	if ( pReturnCode )
		*pReturnCode = 0;

	return static_cast<IProxyExternalUI *>( new BlackMesaUIInstance );
}

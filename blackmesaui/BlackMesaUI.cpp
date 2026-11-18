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
		.arg( QString( context.file ) )
		.arg( context.line )
		.arg( QString( context.function ) );

	printf( "[BlackMesaUI]: %s", formattedMessage.toLocal8Bit().constData() );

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
	value = qMax( value, 0 ) - 1;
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

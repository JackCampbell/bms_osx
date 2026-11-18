//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The engine as seen from QML
//
//===========================================================================//

#include "BlackMesaUIEngineClient.h"
#include "IProxyUIEngineClient.h"

#include <QTimer>
#include <QCoreApplication>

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

	connect( this, &BlackMesaUIEngineClient::shouldUpdateProgressBarChanged, this, [this]( const bool &value )
	{
		m_pEngineClient->SetShouldUpdateProgressBar( value );
	}, Qt::DirectConnection );

	connect( this, &BlackMesaUIEngineClient::rootPanelVisibilityChanged, this, [this]( const bool &value )
	{
		m_pEngineClient->SetRootPanelVisibility( value );
	}, Qt::DirectConnection );

	connect( this, &BlackMesaUIEngineClient::currentSceneNameChanged, this, [this]( const QString &sceneName )
	{
		QString scenePath = QString( "ui/themes/%1/main.qml" ).arg( sceneName );
		void *hFile = m_pEngineClient->OpenFile( scenePath.toLatin1().data(), "rb", "GAME" );
		if ( hFile )
		{
			m_pEngineClient->CloseFile( hFile );
			setCurrentScenePath( QString( "vfs:///%1" ).arg( scenePath ) );
		}
		else
		{
			setCurrentScenePath( "vfs:///ui/themes/default/main.qml" );
		}
	}, Qt::DirectConnection );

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

void BlackMesaUIEngineClient::updateSimpleProperties()
{
}

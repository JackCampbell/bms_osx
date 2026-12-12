// Lane bms-r13-settingscrash TEST-ONLY hook (never committed into blackmesaui/): drives the menu without OS input.
// BMS_UI_TESTCMD=<file>: the file is consumed (renamed to <file>.taken) and its lines run one per UI frame:
//   key NAME|CODE    engine key press (BlackMesaUIInstance::onKeyCodePressed, the engine's own path); keyup NAME|CODE
//   tap NAME|CODE    press now, release next frame
//   move X Y         onCursorMoved;  down NAME / up NAME   mouse buttons (MOUSE_LEFT)
//   js EXPR          evaluated in the theme main.qml's context (QQmlExpression), result printed
//   wait N           skip N frames
#include <QFile>
#include <QStringList>
#include <QMetaEnum>
#include <QQmlExpression>
#include <QQmlContext>
#include <QPointer>

static QStringList s_uiHookQueue;
static int s_uiHookWait = 0;
static int s_uiHookRelease = -1;

static int UIHook_Code( const QString &name )
{
	bool ok = false;
	int code = name.toInt( &ok );
	if ( ok )
		return code;
	QMetaEnum e = QMetaEnum::fromType<BlackMesaUIEngineClient::KeyCode>();
	QString full = name.startsWith( "KEY_" ) || name.startsWith( "MOUSE_" ) || name.startsWith( "JOY" ) ? name : "KEY_" + name;
	return e.keyToValue( full.toUtf8().constData() );
}

#include <QTimer>
static void UIHook_Poll( BlackMesaUIInstance *pInstance, QQuickItem *pRoot );
static void UIHook_Start( BlackMesaUIInstance *pInstance, QQuickItem *pRoot )
{
	static bool s_started = false;
	if ( s_started || qgetenv( "BMS_UI_TESTCMD_TIMER" ).isEmpty() )
		return;
	s_started = true;
	QTimer *t = new QTimer( pInstance );
	QObject::connect( t, &QTimer::timeout, [pInstance, pRoot]() { UIHook_Poll( pInstance, pRoot ); } );
	t->start( 16 );
}

static void UIHook_Poll( BlackMesaUIInstance *pInstance, QQuickItem *pRoot )
{
	static QByteArray s_path = qgetenv( "BMS_UI_TESTCMD" );
	if ( s_path.isEmpty() || !pRoot )
		return;

	if ( s_uiHookRelease >= 0 )
	{
		pInstance->onKeyCodeReleased( s_uiHookRelease );
		s_uiHookRelease = -1;
		return;
	}

	QFile f( QString::fromUtf8( s_path ) );
	if ( f.exists() && f.open( QIODevice::ReadOnly ) )
	{
		QString text = QString::fromUtf8( f.readAll() );
		f.close();
		QFile::remove( QString::fromUtf8( s_path ) + ".taken" );
		f.rename( QString::fromUtf8( s_path ) + ".taken" );
		s_uiHookQueue += text.split( '\n', Qt::SkipEmptyParts );
	}

	if ( s_uiHookWait > 0 )
	{
		--s_uiHookWait;
		return;
	}

	while ( !s_uiHookQueue.isEmpty() )
	{
		QString line = s_uiHookQueue.takeFirst().trimmed();
		if ( line.isEmpty() || line.startsWith( '#' ) )
			continue;
		QString cmd = line.section( ' ', 0, 0 );
		QString arg = line.section( ' ', 1 );
		qInfo().noquote() << "[uihook]" << line;
		if ( cmd == "wait" )
		{
			s_uiHookWait = arg.toInt();
			return;
		}
		if ( cmd == "key" )
			pInstance->onKeyCodePressed( UIHook_Code( arg ) );
		else if ( cmd == "keyup" )
			pInstance->onKeyCodeReleased( UIHook_Code( arg ) );
		else if ( cmd == "tap" )
		{
			s_uiHookRelease = UIHook_Code( arg );
			pInstance->onKeyCodePressed( s_uiHookRelease );
			return;
		}
		else if ( cmd == "move" )
			pInstance->onCursorMoved( arg.section( ' ', 0, 0 ).toInt(), arg.section( ' ', 1, 1 ).toInt() );
		else if ( cmd == "down" )
			pInstance->onMousePressed( UIHook_Code( arg ) );
		else if ( cmd == "up" )
			pInstance->onMouseReleased( UIHook_Code( arg ) );
		else if ( cmd == "chk" || cmd == "js" )
		{
			// The theme's main.qml (appRoot: ids router, footer, ...) is the item of vfs:///ui/main.qml's Loader.
			static QPointer<QObject> s_scope;
			if ( !s_scope )
			{
				s_scope = pRoot;
				const QList<QObject *> all = pRoot->findChildren<QObject *>();
				for ( QObject *pObj : all )
				{
					QQmlContext *pCtx = qmlContext( pObj );
					QObject *pApp = pCtx ? pCtx->contextProperty( "appRoot" ).value<QObject *>() : nullptr;
					if ( pApp && pCtx->contextProperty( "router" ).value<QObject *>() )
					{
						s_scope = pApp;
						break;
					}
				}
				qInfo() << "[uihook] scope" << s_scope.data();
			}
			QObject *pScope = s_scope;
			QQmlExpression expr( qmlContext( pScope ), pScope, arg );
			QVariant v = expr.evaluate();
			if ( cmd == "chk" )
			{
				QString out;
				const QVariantList list = v.canConvert<QVariantList>() ? v.toList() : QVariantList{ v };
				for ( const QVariant &e : list )
				{
					QObject *o = e.value<QObject *>();
					out += o ? QString( "%1:%2 " ).arg( o->metaObject()->className() ).arg( qmlEngine( o ) ? "ctx" : "NOCTX" ) : QString( "null " );
				}
				qInfo().noquote() << "[uihook] chk =" << out;
				return;
			}
			if ( expr.hasError() )
				qInfo().noquote() << "[uihook] js error" << expr.error().toString();
			else
				qInfo().noquote() << "[uihook] js =" << v.toString();
		}
		return; // one action per frame
	}
}

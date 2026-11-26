// Offscreen Qt Quick render of retail Black Mesa UI pages. No window, no input.
#include <QGuiApplication>
#include <QQmlEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlError>
#include <QtQml>
#include <QQuickWindow>
#include <QQuickRenderControl>
#include <QQuickItem>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOffscreenSurface>
#include <QSurfaceFormat>
#include <QImage>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QDebug>
#include <QQuickItemGrabResult>
#include <QSharedPointer>
#include <QEventLoop>
#include <QRegularExpression>
#include <QQmlContext>
#include "engine_stub.h"
#include <cstdio>

static BlackMesaEngineStub *g_engine;

static QSurfaceFormat legacyFormat()
{
	QSurfaceFormat format;
	format.setRenderableType(QSurfaceFormat::OpenGL);
	format.setProfile(QSurfaceFormat::CompatibilityProfile);
	format.setVersion(2, 1);
	format.setDepthBufferSize(24);
	format.setStencilBufferSize(8);
	format.setAlphaBufferSize(8);
	format.setSamples(0);
	return format;
}

int main(int argc, char **argv)
{
	if (argc < 3)
	{
		fprintf(stderr, "usage: qml_offscreen <ui-dir> <png-dir>\n");
		return 2;
	}
	qputenv("QT_QPA_PLATFORM", "offscreen");
	qputenv("QT_QUICK_BACKEND", "software");

	QGuiApplication app(argc, argv);

	const QString uiDir = QFileInfo(argv[1]).absoluteFilePath();
	const QString pngDir = QFileInfo(argv[2]).absoluteFilePath();
	QDir().mkpath(pngDir);

	QQuickWindow window;
	window.setColor(Qt::black);
	window.resize(1280, 720);
	window.create();

	QQmlEngine engine;
	engine.addImportPath(uiDir);
	engine.addImportPath(uiDir + "/themes");
	engine.addImportPath(uiDir + "/themes/default");
	g_engine = new BlackMesaEngineStub;
	g_engine->setGameDirectory(QFileInfo(uiDir).absolutePath());
	g_engine->setCurrentScenePath("themes/default/main.qml");
	g_engine->setCurrentSceneName("default");
	qmlRegisterSingletonInstance("CrowbarCollective", 1, 0, "BlackMesaEngine", g_engine);
	engine.rootContext()->setContextProperty("BlackMesaEngine", g_engine);

	QFile log(pngDir + "/qml_offscreen.log");
	log.open(QIODevice::WriteOnly | QIODevice::Text);
	QTextStream out(&log);

	QStringList pages;
	pages << (uiDir + "/main.qml")
	      << (uiDir + "/themes/default/main.qml")
	      << (uiDir + "/themes/classic/main.qml");
	QDir routes(uiDir + "/themes/default");
	for (const QFileInfo &info : routes.entryInfoList(QStringList() << "routeview-*.qml", QDir::Files, QDir::Name))
		pages << info.absoluteFilePath();

	int failed = 0;
	int rendered = 0;
	int shaderHits = 0;
	QRegularExpression shaderRe("ShaderEffect|fragmentShader|vertexShader");
	for (const QString &page : pages)
	{
		QFile src(page);
		if (src.open(QIODevice::ReadOnly))
		{
			const QString text = QString::fromUtf8(src.readAll());
			if (shaderRe.match(text).hasMatch())
			{
				++shaderHits;
				out << "SHADER " << page << "\n";
			}
		}

		QQmlComponent component(&engine, QUrl::fromLocalFile(page));
		if (component.isLoading())
		{
			QEventLoop loop;
			QObject::connect(&component, &QQmlComponent::statusChanged, &loop, &QEventLoop::quit);
			loop.exec();
		}
		if (component.isError())
		{
			++failed;
			out << "ERROR " << page << "\n";
			for (const QQmlError &err : component.errors())
				out << "  " << err.toString() << "\n";
			continue;
		}
		QObject *root = component.create();
		QQuickItem *item = qobject_cast<QQuickItem *>(root);
		if (!item)
		{
			++failed;
			out << "NOTITEM " << page << "\n";
			delete root;
			continue;
		}
		item->setParentItem(window.contentItem());
		item->setSize(QSizeF(1280, 720));
		QCoreApplication::processEvents();
		QImage img = window.grabWindow();
		if (img.isNull())
		{
			QSharedPointer<QQuickItemGrabResult> grab = item->grabToImage(QSize(1280, 720));
			if (grab)
			{
				QEventLoop loop;
				QObject::connect(grab.data(), &QQuickItemGrabResult::ready, &loop, &QEventLoop::quit);
				QTimer::singleShot(2000, &loop, &QEventLoop::quit);
				loop.exec();
				img = grab->image();
			}
		}
		const QString name = QFileInfo(page).completeBaseName();
		const QString png = pngDir + "/" + name + ".png";
		if (!img.save(png))
		{
			++failed;
			out << "PNGFAIL " << page << "\n";
		}
		else
		{
			++rendered;
			out << "OK " << page << " -> " << png << " " << img.width() << "x" << img.height() << "\n";
		}
		delete root;
	}

	out << "rendered=" << rendered << " failed=" << failed << " shaderHits=" << shaderHits << "\n";
	out.flush();
	printf("rendered=%d failed=%d shaderHits=%d\n", rendered, failed, shaderHits);
	return failed ? 1 : 0;
}

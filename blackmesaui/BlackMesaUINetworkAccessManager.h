#ifndef BLACKMESAUINETWORKACCESSMANAGER_H
#define BLACKMESAUINETWORKACCESSMANAGER_H

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QQmlNetworkAccessManagerFactory>
#ifdef Q_OS_MAC
#include <QBuffer>
#endif

class BlackMesaUIInstance;

// Reply for a vfs:// request: streams a file opened through the engine's file system
class BlackMesaUINetworkReply : public QNetworkReply
{
	Q_OBJECT
public:
	BlackMesaUINetworkReply( const QNetworkRequest &request, BlackMesaUIInstance *pInstance );

	virtual void abort();
	virtual void close();
	virtual qint64 bytesAvailable() const;
	virtual bool isSequential() const;
	virtual qint64 size() const;

protected:
	virtual qint64 readData( char *data, qint64 maxSize );

private:
	void doFinished();
#ifdef Q_OS_MAC
	void serveMacSource( const QString &path );
	QBuffer m_macSource;
#endif

	void *m_hFile;
	qint64 m_nSize;
	BlackMesaUIInstance *m_pInstance;
};

// Serves vfs:// URLs (files in the game's search paths) to QML; everything else goes to Qt.
class BlackMesaUINetworkAccessManager : public QNetworkAccessManager
{
	Q_OBJECT
public:
	BlackMesaUINetworkAccessManager( BlackMesaUIInstance *pInstance );

protected:
	virtual QNetworkReply *createRequest( Operation op, const QNetworkRequest &request, QIODevice *outgoingData );

private:
	BlackMesaUIInstance *m_pInstance;
};

class BlackMesaUINetworkAccessManagerFactory : public QQmlNetworkAccessManagerFactory
{
public:
	BlackMesaUINetworkAccessManagerFactory( BlackMesaUIInstance *pInstance );

	virtual QNetworkAccessManager *create( QObject *parent );

private:
	BlackMesaUIInstance *m_pInstance;
};

#endif // BLACKMESAUINETWORKACCESSMANAGER_H

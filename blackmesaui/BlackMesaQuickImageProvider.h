#ifndef BLACKMESAQUICKIMAGEPROVIDER_H
#define BLACKMESAQUICKIMAGEPROVIDER_H

#include <QQuickImageProvider>

class BlackMesaUIInstance;

// "image://game/<path>": images read through the engine's filesystem (PNG, JPEG, GIF, WebP, SVG, VTF, TGA)
class BlackMesaQuickImageProvider : public QQuickImageProvider
{
public:
	BlackMesaQuickImageProvider( ImageType type, Flags flags = 0 );
	virtual ~BlackMesaQuickImageProvider();

	virtual QImage requestImage( const QString &id, QSize *size, const QSize &requestedSize );
	virtual QPixmap requestPixmap( const QString &id, QSize *size, const QSize &requestedSize );

	void setParentInstance( BlackMesaUIInstance *pParentInstance );

private:
	BlackMesaUIInstance *m_pParentInstance;
};

#endif // BLACKMESAQUICKIMAGEPROVIDER_H

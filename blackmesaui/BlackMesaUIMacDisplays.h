// macOS port: the displays and their resolutions, for the Display row of the Video options page
// (BlackMesaUINetworkAccessManager.cpp). Built on macOS only; QML reaches it as the MacDisplays singleton.
#ifndef BLACKMESAUIMACDISPLAYS_H
#define BLACKMESAUIMACDISPLAYS_H

#include <QObject>
#include <QVariant>

class BlackMesaUIMacDisplays : public QObject
{
	Q_OBJECT
public:
	explicit BlackMesaUIMacDisplays( QObject *pParent = nullptr ) : QObject( pParent ) {}

	// [{ label, value }] per display; value is its sdl_displayindex.
	Q_INVOKABLE QVariantList listDisplays() const;
	// A display's modes like BlackMesaEngine.listVideoModes(), smallest first (engine/sys_getmodes.cpp, RefreshMacVideoModes).
	Q_INVOKABLE QVariantList listVideoModes( int nDisplay ) const;
};

#endif // BLACKMESAUIMACDISPLAYS_H

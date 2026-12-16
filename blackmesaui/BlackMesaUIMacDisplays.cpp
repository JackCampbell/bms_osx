#include "BlackMesaUIMacDisplays.h"

#include <QVariantMap>
#include <algorithm>
#include <vector>

#include "SDL.h"

QVariantList BlackMesaUIMacDisplays::listDisplays() const
{
	QVariantList list;
	const int nCount = SDL_GetNumVideoDisplays();
	for ( int i = 0; i < nCount; ++i )
	{
		const char *pName = SDL_GetDisplayName( i );
		QVariantMap display;
		display["label"] = pName && *pName ? QString::fromUtf8( pName ) : QString( "Display %1" ).arg( i + 1 );
		display["value"] = QString::number( i );
		list.append( display );
	}
	return list;
}

QVariantList BlackMesaUIMacDisplays::listVideoModes( int nDisplay ) const
{
	QVariantList list;
	SDL_DisplayMode desktop;
	if ( SDL_GetDesktopDisplayMode( nDisplay, &desktop ) != 0 )
		return list;

	// One entry per size, at the highest refresh rate up to the desktop's, as the engine lists the window's display.
	struct Mode { int w, h, hz; };
	std::vector<Mode> modes;
	const int nCount = SDL_GetNumDisplayModes( nDisplay );
	for ( int i = 0; i < nCount; ++i )
	{
		SDL_DisplayMode mode;
		if ( SDL_GetDisplayMode( nDisplay, i, &mode ) != 0 || mode.w < 640 || mode.h < 480 )
			continue;
		auto it = std::find_if( modes.begin(), modes.end(), [&]( const Mode &m ) { return m.w == mode.w && m.h == mode.h; } );
		if ( it == modes.end() )
			modes.push_back( { mode.w, mode.h, mode.refresh_rate } );
		else if ( mode.refresh_rate <= desktop.refresh_rate && ( it->hz > desktop.refresh_rate || mode.refresh_rate > it->hz ) )
			it->hz = mode.refresh_rate;
	}
	std::sort( modes.begin(), modes.end(), []( const Mode &a, const Mode &b ) { return a.w != b.w ? a.w < b.w : a.h < b.h; } );

	for ( const Mode &m : modes )
	{
		QVariantMap mode;
		mode["width"] = m.w;
		mode["height"] = m.h;
		mode["bitsPerPixel"] = 32;
		mode["refreshRate"] = m.hz;
		list.append( mode );
	}
	return list;
}

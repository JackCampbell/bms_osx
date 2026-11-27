#ifndef MAC_GAME_UI_H
#define MAC_GAME_UI_H

#include <stddef.h>

struct SDL_Window;

void MacGameInstallDesktopUI( SDL_Window *sdlWindow, const void *iconBytes, size_t iconSize );
void MacGameRemoveDesktopUI();
void MacGameToggleFullScreen();
void MacGameZoom( int maxWidth, int maxHeight, int &restoreWidth, int &restoreHeight,
	int &zoomWidth, int &zoomHeight );

#endif

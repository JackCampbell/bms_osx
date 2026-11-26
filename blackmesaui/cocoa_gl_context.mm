#include "cocoa_gl_context.h"

#import <AppKit/NSOpenGL.h>
#import <OpenGL/OpenGL.h>

#include <QtPlatformHeaders/QCocoaNativeContext>
#include <QVariant>

QVariant BlackMesaUI_CocoaHandleFromCurrentCGL()
{
	CGLContextObj cgl = CGLGetCurrentContext();
	if ( !cgl )
		return QVariant();

	// Hand Qt the window's own NSOpenGLContext (SDL's). A second wrapper around the
	// same CGL context detaches the window drawable, leaving framebuffer 0 undefined.
	NSOpenGLContext *nsctx = [NSOpenGLContext currentContext];
	if ( !nsctx || [nsctx CGLContextObj] != cgl )
		return QVariant();

	return QVariant::fromValue( QCocoaNativeContext( nsctx ) );
}

void *BlackMesaUI_CurrentCGL()
{
	return CGLGetCurrentContext();
}

void BlackMesaUI_MakeCurrentCGL( void *pContext )
{
	if ( pContext )
		CGLSetCurrentContext( (CGLContextObj)pContext );
}

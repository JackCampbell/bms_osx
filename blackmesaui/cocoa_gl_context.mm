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

	NSOpenGLContext *nsctx = [[NSOpenGLContext alloc] initWithCGLContextObj:cgl];
	if ( !nsctx )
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

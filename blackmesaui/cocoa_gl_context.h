#ifndef BLACKMESAUI_COCOA_GL_CONTEXT_H
#define BLACKMESAUI_COCOA_GL_CONTEXT_H

#include <QVariant>

// Adopt the current CGL context as a Qt native handle, and restore it after Qt
// Quick creates its shared context. Darwin only.
QVariant BlackMesaUI_CocoaHandleFromCurrentCGL();
void *BlackMesaUI_CurrentCGL();
void BlackMesaUI_MakeCurrentCGL( void *pContext );

#endif

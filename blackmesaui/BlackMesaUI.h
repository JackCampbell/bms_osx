#ifndef BLACKMESAUI_H
#define BLACKMESAUI_H

#include <QtGlobal>

class QString;
class QMessageLogContext;

extern "C"
{
extern "C"
{
extern "C"
{
void uiMessageHandler( QtMsgType type, const QMessageLogContext &context, const QString &message );
int uiRoundUpPowerOfTwo( int value );
}
}
}

#endif // BLACKMESAUI_H

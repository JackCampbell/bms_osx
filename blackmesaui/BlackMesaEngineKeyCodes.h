#ifndef BLACKMESAENGINEKEYCODES_H
#define BLACKMESAENGINEKEYCODES_H

#include <Qt>

extern "C" Qt::KeyboardModifier translateQtKeyToKeyboardModifier( int qtKey );
extern "C" void initializeSourceEngineKeyCodesMapping();
extern "C" int translateSourceEngineKeyCode( int sourceEngineKeyCode );

#endif // BLACKMESAENGINEKEYCODES_H

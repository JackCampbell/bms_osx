#ifndef BLACKMESAENGINEKEYCODES_H
#define BLACKMESAENGINEKEYCODES_H

#include <Qt>

Qt::KeyboardModifier translateQtKeyToKeyboardModifier( int qtKey );
void initializeSourceEngineKeyCodesMapping();
int translateSourceEngineKeyCode( int sourceEngineKeyCode );

#endif // BLACKMESAENGINEKEYCODES_H

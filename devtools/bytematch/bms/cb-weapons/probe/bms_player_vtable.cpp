// Emits CBlackMesaPlayer's vtable (key function GetServerClass) for vtcheck.py.
#include "cbase.h"
#include "bms_player.h"
ServerClass *CBlackMesaPlayer::GetServerClass() { return NULL; }

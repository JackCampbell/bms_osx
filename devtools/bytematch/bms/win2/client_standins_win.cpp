#include "cbase.h"
#include "input.h"
#include "weapon_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// The BMS client uses CInput with Steam Input. The HL2 joystick and
// Antlion effect objects and their global registrations are absent.
static CInput g_StandinInput;
::IInput *input = ( ::IInput * )&g_StandinInput;

// weapon_parse.cpp (retail reads weapon scripts through bm_params_weapons)
FileWeaponInfo_t::FileWeaponInfo_t() {}
void FileWeaponInfo_t::Parse( KeyValues *pKeyValuesData, const char *szWeaponName ) {}
KeyValues *ReadEncryptedKVFile( IFileSystem *filesystem, const char *szFilenameWithoutExtension, const unsigned char *pICEKey, bool bForceReadEncryptedFile ) { return NULL; }

// Windows MSVC mirror of the active (still-unwritten) weak stand-ins in
// game/client/bms/client_link_standins.cpp so client.dll links cleanly without /FORCE:UNRESOLVED.
// Remove each entry once its owner's real TU defines it.

#include "cbase.h"
#include "input.h"
#include "weapon_parse.h"
#include "c_gib.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Crowbar's CInput subclass and its global (hl_in_main.cpp omitted from client_bms.vpc)
static CInput g_StandinInput;
::IInput *input = ( ::IInput * )&g_StandinInput;

// in_joystick.cpp (retail input is Steam Input)
ConVar joy_autosprint( "joy_autosprint", "0", 0 );
ConVar joy_response_move_vehicle( "joy_response_move_vehicle", "6" );

// hl2_clientmode.cpp defines viewmodel_fov_override as v_viewmodel_fov in retail
ConVar v_viewmodel_fov( "viewmodel_fov_override", "-1", FCVAR_DEVELOPMENTONLY | FCVAR_CHEAT );

// weapon_parse.cpp (retail reads weapon scripts through bm_params_weapons)
FileWeaponInfo_t::FileWeaponInfo_t() {}
void FileWeaponInfo_t::Parse( KeyValues *pKeyValuesData, const char *szWeaponName ) {}
KeyValues *ReadEncryptedKVFile( IFileSystem *filesystem, const char *szFilenameWithoutExtension, const unsigned char *pICEKey, bool bForceReadEncryptedFile ) { return NULL; }

// hl2/fx_antlion.cpp
CAntlionGibManager s_AntlionGibManager( "CAntlionGibManager" );
void CAntlionGibManager::Update( float frametime ) {}
void CAntlionGibManager::LevelInitPreEntity( void ) {}
void CAntlionGibManager::RemoveGib( C_BaseEntity *pEntity ) {}

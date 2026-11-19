//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Link stand-ins (bms-client byte-match scaffolding, not retail code).
//
// Weak definitions of symbols that retail client.so defines in translation units we have not
// reconstructed yet (Crowbar's input, client mode and ammo TUs, Valve's steamid.cpp) or that
// Crowbar removed while keeping callers we still compile (weapon_parse.cpp, in_joystick.cpp,
// fx_antlion.cpp). A real definition anywhere in the link replaces the weak one. Remove an
// entry once its owner's TU defines it; delete the file when it is empty.
//
//=============================================================================//

#include "cbase.h"
#include "input.h"
#include "ammodef.h"
#include "weapon_parse.h"
#include "c_gib.h"
#include "clientmode_shared.h"
#include "hl2mp/clientmode_hl2mpnormal.h"
#include "steam/steamclientpublic.h"
#include "prediction.h"
#include "igamemovement.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define STANDIN __attribute__((weak))

// Crowbar's CInput subclass and its global
static CInput g_StandinInput;
STANDIN ::IInput *input = ( ::IInput * )&g_StandinInput;

// in_joystick.cpp (retail input is Steam Input)
STANDIN ConVar joy_autosprint( "joy_autosprint", "0", 0 );
STANDIN ConVar joy_response_move_vehicle( "joy_response_move_vehicle", "6" );
STANDIN void CInput::ControllerCommands( void ) {}
STANDIN void CInput::Joystick_Advanced( void ) {}
STANDIN void CInput::Joystick_SetSampleTime( float frametime ) {}
STANDIN float CInput::Joystick_GetForward( void ) { return 0.0f; }
STANDIN float CInput::Joystick_GetSide( void ) { return 0.0f; }
STANDIN float CInput::Joystick_GetPitch( void ) { return 0.0f; }
STANDIN float CInput::Joystick_GetYaw( void ) { return 0.0f; }
STANDIN bool CInput::EnableJoystickMode() { return false; }
STANDIN void CInput::JoyStickMove( float frametime, CUserCmd *cmd ) {}

// CBlackMesaPrediction, VClientPrediction002 and CBlackMesaMoveData (link 203)
static CPrediction g_StandinPrediction;
STANDIN CPrediction *prediction = &g_StandinPrediction;
static CMoveData g_StandinMoveData;
STANDIN CMoveData *g_pMoveData = &g_StandinMoveData;

// Crowbar's client mode
STANDIN IClientMode *GetClientModeNormal() { return NULL; }
STANDIN ClientModeHL2MPNormal *GetClientModeHL2MPNormal() { return NULL; }

// game/shared/bms/bms_ammodef.cpp
STANDIN CAmmoDef *GetAmmoDef()
{
	static CAmmoDef def;
	return &def;
}

// weapon_parse.cpp (retail reads weapon scripts through bm_params_weapons)
STANDIN FileWeaponInfo_t::FileWeaponInfo_t() {}
STANDIN void FileWeaponInfo_t::Parse( KeyValues *pKeyValuesData, const char *szWeaponName ) {}
STANDIN bool ReadWeaponDataFromFileForSlot( IFileSystem* filesystem, const char *szWeaponName, WEAPON_FILE_INFO_HANDLE *phandle, const unsigned char *pICEKey ) { return false; }
STANDIN FileWeaponInfo_t *GetFileWeaponInfoFromHandle( WEAPON_FILE_INFO_HANDLE handle ) { return NULL; }
STANDIN WEAPON_FILE_INFO_HANDLE GetInvalidWeaponInfoHandle( void ) { return (WEAPON_FILE_INFO_HANDLE)-1; }
STANDIN void PrecacheFileWeaponInfoDatabase( IFileSystem *filesystem, const unsigned char *pICEKey ) {}
STANDIN KeyValues* ReadEncryptedKVFile( IFileSystem *filesystem, const char *szFilenameWithoutExtension, const unsigned char *pICEKey, bool bForceReadEncryptedFile ) { return NULL; }

// hl2/fx_antlion.cpp
STANDIN CAntlionGibManager s_AntlionGibManager( "CAntlionGibManager" );
STANDIN void CAntlionGibManager::Update( float frametime ) {}
STANDIN void CAntlionGibManager::LevelInitPreEntity( void ) {}
STANDIN void CAntlionGibManager::RemoveGib( C_BaseEntity *pEntity ) {}

// steamid.cpp
STANDIN bool CSteamID::SetFromStringStrict( const char *pchSteamID, EUniverse eDefaultUniverse ) { return false; }
STANDIN bool CSteamID::SetFromSteam2String( const char *pchSteam2ID, EUniverse eUniverse ) { return false; }

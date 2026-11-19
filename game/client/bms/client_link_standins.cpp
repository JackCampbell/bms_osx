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
#include "bms_ragdoll_manager.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define STANDIN __attribute__((weak))

// Crowbar's CInput subclass and its global
static CInput g_StandinInput;
STANDIN ::IInput *input = ( ::IInput * )&g_StandinInput;

// in_joystick.cpp (retail input is Steam Input)
STANDIN ConVar joy_autosprint( "joy_autosprint", "0", 0 );
STANDIN ConVar joy_response_move_vehicle( "joy_response_move_vehicle", "6" );

// in_steamcontroller.cpp (link 533)
STANDIN void CInput::SetPreferredGameActionSet( GameActionSet_t action_set ) {}
STANDIN GameActionSet_t CInput::GetPreferredGameActionSet() { return GAME_ACTION_SET_NONE; }
STANDIN void CInput::SetGameActionSetFlags( GameActionSetFlags_t action_set_flags ) {}
STANDIN bool CInput::IsSteamControllerActive() { return false; }
STANDIN void CInput::SteamControllerMove( float frametime, CUserCmd *cmd ) {}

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

// game/shared/bms/bms_ragdoll_manager.cpp (client half, bms-ccl-shared)
STANDIN IBlackMesaRagdollManager *s_pBlackMesaRagdollManager = NULL;

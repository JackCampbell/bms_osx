//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: the parts of C_BlackMesaPlayer (game/client/bms/c_bms_player.h, ccl-npc-weapons lane)
//			that the HUD files use; replace with that header once it exists. Member offsets are
//			the retail RecvTable offsets (DT_BlackMesaPlayer and its exclusive tables).
//
//=============================================================================//

#ifndef HUD_BMS_PLAYER_H
#define HUD_BMS_PLAYER_H
#ifdef _WIN32
#pragma once
#endif

#ifdef PLATFORM_64BITS
// The view below overlays retail i386 offsets, which only hold with 32-bit pointers.
#include "c_bms_player.h"
#else

#include "c_baseplayer.h"

class C_BlackMesaBaseWeapon;

class C_BlackMesaPlayer : public C_BasePlayer
{
public:
	static C_BlackMesaPlayer *GetLocalBlackMesaPlayer();

	bool GetTeamColor( Color &clr );
	int GetArmorValue();
	// returns C_BlackMesaBaseWeapon in Crowbar's header
	C_BlackMesaBaseWeapon *GetActiveBlackMesaWeapon() const;

	bool IsSprinting() const { return m_bIsSprinting; }
	bool IsZooming() const { return m_bZooming; }

private:
	char					m_pad16cc[0x16e8 - 0x16cc];
public:
	EHANDLE					m_hAutoAimTarget;			// 0x16e8
	Vector					m_vecAutoAimPoint;			// 0x16ec
	bool					m_bAutoAimTarget;			// 0x16f8
private:
	char					m_pad16f9[0x1700 - 0x16f9];
public:
	bool					m_bCanAirBoost;				// 0x1700 (DT_BlackMesaJumpData)
	bool					m_bCanDoubleJump;
	bool					m_bHasJumpModule;
	float					m_flNextAirJump;			// 0x1704
	float					m_flNextLongJump;
	float					m_flLongJumpMana;
	bool					m_bIsPerformingLongJump;	// 0x1710
	bool					m_bIsPerformingJumpPadBoost;
private:
	char					m_pad1712[0x1718 - 0x1712];
public:
	QAngle					m_angEyeAngles;				// 0x1718
private:
	char					m_pad1724[0x1760 - 0x1724];
public:
	int						m_iSpawnCounter;			// 0x1760
private:
	char					m_pad1764[0x1768 - 0x1764];
public:
	float					m_flLastTimeHitEnemyPlayer;	// 0x1768
	bool					m_bIsSprinting;				// 0x176c
	EHANDLE					m_hLadder;					// 0x1770
	bool					m_bSprintEnabled;			// 0x1774
private:
	char					m_pad1775[0x17a4 - 0x1775];
public:
	int						m_ArmorValueBMS;			// 0x17a4 (m_ArmorValue)
private:
	char					m_pad17a8[0x17ac - 0x17a8];
public:
	bool					m_bZooming;					// 0x17ac
private:
	char					m_pad17ad[0x17cc - 0x17ad];
public:
	bool					m_bFlashlightEnabled;		// 0x17cc
	int						m_nPlayerState;				// 0x17d0
private:
	char					m_pad17d4[0x17d8 - 0x17d4];
public:
	EHANDLE					m_hRagdoll;					// 0x17d8
	EHANDLE					m_hDeathCamera;				// 0x17dc
	float					m_flViewRoll;				// 0x17e0
	bool					m_bIronSightsClassicZoom;	// 0x17e4
	bool					m_bIronSightsSticky;
	bool					m_bAutoCrouchJump;
private:
	char					m_pad17e7[0x19a4 - 0x17e7];
public:
	bool					m_bPlayerDominated[MAX_PLAYERS + 1];		// 0x19a4
	bool					m_bPlayerDominatingMe[MAX_PLAYERS + 1];	// 0x19c6

	bool IsPlayerDominated( int iPlayerIndex ) { if ( iPlayerIndex < 1 || iPlayerIndex > MAX_PLAYERS ) return false; return m_bPlayerDominated[iPlayerIndex]; }
	bool IsPlayerDominatingMe( int iPlayerIndex ) { if ( iPlayerIndex < 1 || iPlayerIndex > MAX_PLAYERS ) return false; return m_bPlayerDominatingMe[iPlayerIndex]; }
};

#ifdef LINUX
static_assert( sizeof( C_BasePlayer ) == 0x16cc, "C_BasePlayer is 5836 bytes in retail" );
static_assert( offsetof( C_BlackMesaPlayer, m_flLastTimeHitEnemyPlayer ) == 0x1768, "retail offset" );
static_assert( offsetof( C_BlackMesaPlayer, m_ArmorValueBMS ) == 0x17a4, "retail offset" );
static_assert( offsetof( C_BlackMesaPlayer, m_bAutoCrouchJump ) == 0x17e6, "retail offset" );
#endif

inline C_BlackMesaPlayer *ToBlackMesaPlayer( C_BasePlayer *pPlayer )
{
	return static_cast< C_BlackMesaPlayer * >( pPlayer );
}

#endif // PLATFORM_64BITS

#endif // HUD_BMS_PLAYER_H

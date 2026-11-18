//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Weapon gameplay params (scripts/gameplay/*.dmx, paramDef "WeaponParamDef").
//
//=============================================================================//

#ifndef BM_PARAMS_WEAPONS_H
#define BM_PARAMS_WEAPONS_H
#ifdef _WIN32
#pragma once
#endif

#include "bm_params_manager.h"
#include "weapon_parse.h"

struct soundParams_t
{
	char			aShootSounds[NUM_SHOOT_SOUND_TYPES][64];
};

struct recoilParams_t
{
	Vector			m_vecMinSnapAngles;
	Vector			m_vecMaxSnapAngles;
	Vector			m_vecMinPunchAngles;
	Vector			m_vecMaxPunchAngles;
	Vector			m_vecMinPunchOffset;
	Vector			m_vecMaxPunchOffset;
};

struct meleeParams_t
{
	float			m_flCycleMiss;
	float			m_flCycleHit;
	float			m_flForce;
	float			m_flDamage;
	float			m_flRange;
};

struct bulletParams_t
{
	int				m_nShotCount;
	float			m_flDamage;
	float			m_flRangeMin;
	float			m_flRangeMax;
	float			m_flRangeModifier;
	float			m_flPenetrationNumLayers;
	float			m_flPenetrationPower;
	float			m_flPenetrationMaxDistance;
	float			m_flCharacterPenetrationMaxDistance;
	Vector			m_vecSpread;
	float			m_flNPCMovementInaccuracyPenaltyMultiplier;
	float			m_flSkillInaccuracyPenaltyDelta;
};

struct playerAttackParams_t
{
	float			m_flCycle;
	recoilParams_t	m_Recoil;
	meleeParams_t	m_Melee;
	bulletParams_t	m_Bullet;
};

struct npcAttackParams_t
{
	float			m_flCycle;
	int				m_nBurstCountMin;
	int				m_nBurstCountMax;
	float			m_flRestTimeMin;
	float			m_flRestTimeMax;
	bulletParams_t	m_Bullet;
};

class weaponParams_t : public IParamsInstance
{
public:
	virtual void	InitParams( const char *pszName );
	virtual bool	ValidateParams( void );

	static weaponParams_t *GetWeaponInfo( int iWeaponID );

	char			m_szViewModel[64];
	char			m_szClassName[64];
	char			m_szPlayerModel[64];
	char			m_szPlayerModelCarried[64];
	char			m_szAnimPrefix[64];
	char			m_szPrimaryAmmo[32];
	char			m_szSecondaryAmmo[32];
	char			m_szUnknown188[32];
	char			m_szMuzzleFlashFirstPerson[64];
	char			m_szMuzzleFlashThirdPerson[64];
	char			m_szBrassEjectionModel[128];
	char			m_szTracer[32];
	int				m_nBucket;
	int				m_nBucketPosition;
	int				m_nItemFlags;
	int				m_nWeight;
	int				m_nClipSize;
	int				m_nClip2Size;
	int				m_nDefaultClip;
	int				m_nDefaultClip2;
	int				m_nPrimaryAmmoType;
	int				m_nSecondaryAmmoType;
	bool			m_bEjectBrassOnMuzzleflash;
	bool			m_bAutoSwitchTo;
	bool			m_bAutoSwitchFrom;
	float			m_flFovViewmodel;
	float			m_flFovScope;
	float			m_flFovZoomIronsight;
	float			m_flFovZoomClassic;
	float			m_flFovZoomSpeed;
	soundParams_t	m_Sounds;
	playerAttackParams_t m_Attacks[2];
	npcAttackParams_t m_NPCAttack;
	int				m_nBucketController;
	int				m_nBucketPositionController;
};

#endif // BM_PARAMS_WEAPONS_H

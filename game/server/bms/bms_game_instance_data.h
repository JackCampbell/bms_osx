//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Per-game-instance data: acceptable multiplayer player models and
//			the default multiplayer weapon loadout.
//
//=============================================================================//

#ifndef BMS_GAME_INSTANCE_DATA_H
#define BMS_GAME_INSTANCE_DATA_H
#ifdef _WIN32
#pragma once
#endif

#include "string_t.h"
#include "utlvector.h"
#include "bms_shareddefs.h"

//-----------------------------------------------------------------------------
// Player models
//-----------------------------------------------------------------------------
struct S_VM_BodygroupOverride
{
	string_t	m_iszBodygroup;
	int			m_nValue;
	int			m_nSkin;								// despite its name: the view model index
};

#define MAX_PLAYER_MODEL_SKINS	32

struct SPlayerModelData
{
	string_t	m_iszName;		// manifest key, e.g. the character name
	string_t	m_iszModel;
	string_t	m_iszCriteria;	// response rules "class" criterion
	CCopyableUtlVector< CCopyableUtlVector< SBodygroupOverride > >	m_BodygroupOverrides;	// indexed by skin
	CCopyableUtlVector< S_VM_BodygroupOverride >					m_VMBodygroupOverrides;
};

abstract_class IAcceptablePlayerModels
{
public:
	virtual ~IAcceptablePlayerModels() {}

	virtual void Reset() = 0;
	virtual void Init() = 0;
	virtual void Precache() = 0;

	virtual const CUtlVector< SPlayerModelData > &GetModelDataVector() const = 0;
};

class CAcceptablePlayerModels : public IAcceptablePlayerModels
{
public:
#ifdef _MSC_VER
	virtual ~CAcceptablePlayerModels() {}
#endif

	virtual void Reset();
	virtual void Init();
	virtual void Precache();

	virtual const CUtlVector< SPlayerModelData > &GetModelDataVector() const;

private:
	void LoadMultiplayerModels();

	CUtlVector< SPlayerModelData >	m_ModelData;
};

//-----------------------------------------------------------------------------
// Weapon loadout
//-----------------------------------------------------------------------------
struct SWeaponLoadout
{
	SWeaponLoadout() {}
	SWeaponLoadout( const char *pszWeapon ) : m_iszWeapon( AllocPooledString( pszWeapon ) ) {}

	string_t	m_iszWeapon;
};

struct SAmmoLoadout
{
	SAmmoLoadout() {}
	SAmmoLoadout( const char *pszAmmo, int nCount ) : m_iszAmmo( AllocPooledString( pszAmmo ) ), m_nCount( nCount ) {}

	string_t	m_iszAmmo;
	int			m_nCount;
};

abstract_class IPlayerWeaponLoadout
{
public:
	virtual ~IPlayerWeaponLoadout() {}

	virtual void Reset() = 0;
	virtual void Init() = 0;
	virtual void Precache() = 0;

	virtual const CUtlVector< SWeaponLoadout > &GetWeaponLoadoutList() const = 0;
	virtual const CUtlVector< SAmmoLoadout > &GetAmmoLoadoutList() const = 0;
};

class CPlayerWeaponLoadout : public IPlayerWeaponLoadout
{
public:
#ifdef _MSC_VER
	virtual ~CPlayerWeaponLoadout() {}
#endif
	virtual void Reset();
	virtual void Init();
	virtual void Precache();

	virtual const CUtlVector< SWeaponLoadout > &GetWeaponLoadoutList() const;
	virtual const CUtlVector< SAmmoLoadout > &GetAmmoLoadoutList() const;

private:
	CUtlVector< SWeaponLoadout >	m_WeaponLoadout;
	CUtlVector< SAmmoLoadout >		m_AmmoLoadout;
};

//-----------------------------------------------------------------------------
// Purpose: Owns the instance data objects
//-----------------------------------------------------------------------------
class CBlackMesaGameInstanceData
{
public:
	CBlackMesaGameInstanceData();
	~CBlackMesaGameInstanceData();

	void Init();
	void Reset();
	void Precache();

	IAcceptablePlayerModels *GetAcceptablePlayerModels() const { return m_pAcceptablePlayerModels; }
	IPlayerWeaponLoadout *GetPlayerWeaponLoadout() const { return m_pPlayerWeaponLoadout; }

private:
	IAcceptablePlayerModels	*m_pAcceptablePlayerModels;
	IPlayerWeaponLoadout	*m_pPlayerWeaponLoadout;
};

CBlackMesaGameInstanceData &GetBlackMesaGameInstanceData();

#endif // BMS_GAME_INSTANCE_DATA_H

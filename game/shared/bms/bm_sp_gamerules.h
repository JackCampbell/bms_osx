//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa single player game rules.
//
//=============================================================================//

#ifndef BM_SP_GAMERULES_H
#define BM_SP_GAMERULES_H
#ifdef _WIN32
#pragma once
#endif

#include "gamerules.h"
#include "singleplay_gamerules.h"

#ifdef CLIENT_DLL
#define CBM_SP_GameRules C_BM_SP_GameRules
#define CBM_SP_GameRulesProxy C_BM_SP_GameRulesProxy
#endif

#define BM_DMG_TIMEBASED		0x7f8010
// Damage types that can gib corpses: crush, blast, energy beam, always-gib and buckshot. Add 0x2 for bullets.
// Multiplayer has its own copies in bm_mp_gamerules.h and bm_mp_gamerules.cpp.
#define BM_DMG_GIBCORPSE		0x20002441
#define BM_DMG_SHOWNHUD			0x774118
#define BM_DMG_NOPHYSICSFORCE	0x1
#define BM_DMG_NOBLEED			0x120000

class CBM_SP_GameRulesProxy : public CGameRulesProxy
{
public:
	DECLARE_CLASS( CBM_SP_GameRulesProxy, CGameRulesProxy );
	DECLARE_NETWORKCLASS();

#ifndef CLIENT_DLL
	virtual void	Activate( void );
#endif
};

class CBM_SP_GameRules : public CSingleplayRules
{
public:
	DECLARE_CLASS( CBM_SP_GameRules, CSingleplayRules );

#ifdef CLIENT_DLL
	DECLARE_CLIENTCLASS_NOBASE();
#else
	DECLARE_SERVERCLASS_NOBASE();
#endif

	CBM_SP_GameRules();
	virtual ~CBM_SP_GameRules();

	virtual bool	Damage_IsTimeBased( int iDmgType )		{ return ( iDmgType & BM_DMG_TIMEBASED ) != 0; }
	virtual bool	Damage_ShouldGibCorpse( int iDmgType )	{ return ( iDmgType & BM_DMG_GIBCORPSE ) != 0; }
	virtual bool	Damage_ShowOnHUD( int iDmgType )		{ return ( iDmgType & BM_DMG_SHOWNHUD ) != 0; }
	virtual bool	Damage_NoPhysicsForce( int iDmgType )	{ return ( iDmgType & BM_DMG_NOPHYSICSFORCE ) != 0; }
	virtual bool	Damage_ShouldNotBleed( int iDmgType )	{ return ( iDmgType & BM_DMG_NOBLEED ) != 0; }
	virtual int		Damage_GetTimeBased( void )				{ return BM_DMG_TIMEBASED; }
	virtual int		Damage_GetShouldGibCorpse( void )		{ return BM_DMG_GIBCORPSE; }
	virtual int		Damage_GetShowOnHud( void )				{ return BM_DMG_SHOWNHUD; }
	virtual int		Damage_GetNoPhysicsForce( void )		{ return BM_DMG_NOPHYSICSFORCE; }
	virtual int		Damage_GetShouldNotBleed( void )		{ return BM_DMG_NOBLEED; }

	virtual bool	ShouldCollide( int collisionGroup0, int collisionGroup1 );

#ifdef CLIENT_DLL
	virtual bool	IsSavingAllowed( void ) { return true; }
	virtual void	RefreshSkillData( bool forceUpdate ) {}
#else
	virtual void	Precache( void );
	virtual void	RefreshSkillData( bool forceUpdate );
	virtual const char *GetGameDescription( void );
	virtual bool	IsSavingAllowed( void )					{ return true; }
	virtual bool	ShouldAutoAim( CBasePlayer *pPlayer, edict_t *target );
	virtual bool	ShouldUseRobustRadiusDamage( CBaseEntity *pEntity );
	virtual void	PlayerSpawn( CBasePlayer *pPlayer );
	virtual void	PlayerThink( CBasePlayer *pPlayer );
	virtual bool	ClientCommand( CBaseEntity *pEdict, const CCommand &args );
	virtual void	ClientSettingsChanged( CBasePlayer *pPlayer );
	virtual float	AdjustPlayerDamageInflicted( float damage );
	virtual void	AdjustPlayerDamageTaken( CTakeDamageInfo *pInfo );
	virtual void	InitDefaultAIRelationships( void );
	virtual const char *AIClassText( int classType );
	virtual void	CreateStandardEntities( void );

	virtual void	Activate( void );
#endif
};

inline CBM_SP_GameRules *BlackMesaSPGameRules()
{
	if ( !g_pGameRules || g_pGameRules->IsMultiplayer() )
		return NULL;

	return static_cast< CBM_SP_GameRules * >( g_pGameRules );
}

#endif // BM_SP_GAMERULES_H

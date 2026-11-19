//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa auto-aim game system interface.
//
//=============================================================================//

#ifndef AUTOAIMSYSTEM_H
#define AUTOAIMSYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "utlvector.h"

class CBaseEntity;
class CBasePlayer;
class CBaseCombatWeapon;

abstract_class IAutoAimSystem
{
public:
	virtual ~IAutoAimSystem() {}

	virtual bool		IsAutoAimEnabled( void ) const = 0;
	virtual bool		IsAutoAimAllowed( void ) const = 0;
	virtual int			GetAutoAimMode( void ) const = 0;
	virtual float		GetAutoAimScale( void ) const = 0;
	virtual void		Repopulate( void ) = 0;
	virtual CBaseEntity	*GetBestAutoAimCandidate( CBasePlayer *pPlayer, Vector &vecAim, float flMaxDist, float flMaxDot ) const = 0;
	virtual void		GetAutoAimCandidates( CUtlVector< EHANDLE > &candidates ) const = 0;
	virtual float		GetAutoAimScore( const Vector &vecSrc, const Vector &vecDir, const Vector &vecTarget, CBaseEntity *pTarget, float flMaxDist, CBaseCombatWeapon *pWeapon ) const = 0;
};

IAutoAimSystem *AutoAimSystem();

#endif // AUTOAIMSYSTEM_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Weapon bullet temp entity and shared bullet firing
//
//=============================================================================//

#ifndef TE_BULLET_H
#define TE_BULLET_H
#ifdef _WIN32
#pragma once
#endif

class CBaseCombatCharacter;

void TE_FireWeaponBullets( CBaseCombatCharacter *pShooter, const Vector &vOrigin, const QAngle &vAngles, int iWeaponID, int iMode, int iSeed );
void FireWeaponBullets( CBaseCombatCharacter *pShooter, const Vector &vOrigin, const QAngle &vAngles, int iWeaponID, int iMode, int iSeed );

#endif // TE_BULLET_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Weapon bullet temp entity and shared bullet firing
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "basetempentity.h"
#include "te_bullet.h"
#include "bm_params_weapons.h"
#include "bms_player.h"
#include "ilagcompensationmanager.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
ConVar sv_showimpacts( "sv_showimpacts", "0", FCVAR_REPLICATED, "Shows client (red) and server (blue) bullet impact point (1=both, 2=client-only, 3=server-only)" );
ConVar sv_showplayerhitboxes( "sv_showplayerhitboxes", "0", FCVAR_REPLICATED, "Show lag compensated hitboxes for the specified player index whenever a player fires." );
ConVar sv_showdamage( "sv_showdamage", "0", FCVAR_REPLICATED, "Shows base damage below what sv_showimpacts would show, and if a player was hit he'll show the damage he took above it (as healthdamage (armorabsorbed)).  1 = show hits.  2 = show hits and misses" );
ConVar sv_showdebugtracers( "sv_showdebugtracers", "0", FCVAR_REPLICATED, "1: Shows a line following bullet path. Blue on client, red on server. (They should always match.) 2:Show autoaim candidates." );
ConVar BulletFFThroughWalls( "bullet_ff_through_walls", "0", FCVAR_REPLICATED );

//-----------------------------------------------------------------------------
// Purpose: Tells clients to replay a weapon's bullets
//-----------------------------------------------------------------------------
class CTEWeaponBullets : public CBaseTempEntity
{
public:
	DECLARE_CLASS( CTEWeaponBullets, CBaseTempEntity );
	DECLARE_SERVERCLASS();

	CTEWeaponBullets( const char *name ) : CBaseTempEntity( name )
	{
	}

public:
	CNetworkHandle( CBaseCombatCharacter, shooter );
	CNetworkVector( origin );
	CNetworkQAngleXYZ( angles );
	CNetworkVar( int, weaponId );
	CNetworkVar( int, seed );
	CNetworkVar( int, attackMode );
};

IMPLEMENT_SERVERCLASS_ST_NOBASE( CTEWeaponBullets, DT_TEWeaponBullets )
	SendPropEHandle( SENDINFO( shooter ) ),
	SendPropVector( SENDINFO( origin ), -1, SPROP_COORD_MP_LOWPRECISION ),
	SendPropAngle( SENDINFO_VECTORELEM( angles, 0 ), 10 ),
	SendPropAngle( SENDINFO_VECTORELEM( angles, 1 ), 10 ),
	SendPropInt( SENDINFO( weaponId ), 5, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( seed ), 0, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( attackMode ), 2, SPROP_UNSIGNED ),
END_SEND_TABLE()

// Singleton
static CTEWeaponBullets g_TEWeaponBullets( "WeaponBullets" );

void TE_FireWeaponBullets( CBaseCombatCharacter *pShooter, const Vector &vOrigin, const QAngle &vAngles, int iWeaponID, int iMode, int iSeed )
{
	if ( !pShooter )
		return;

	CPASFilter filter( vOrigin );
	filter.UsePredictionRules();

	g_TEWeaponBullets.shooter = CHandle< CBaseCombatCharacter >( pShooter );
	g_TEWeaponBullets.origin = vOrigin;
	g_TEWeaponBullets.angles.Init( vAngles.x, vAngles.y, vAngles.z );
	g_TEWeaponBullets.weaponId = iWeaponID;
	g_TEWeaponBullets.seed = iSeed;
	g_TEWeaponBullets.attackMode = iMode;

	g_TEWeaponBullets.Create( filter, 0 );
}

void FireWeaponBullets( CBaseCombatCharacter *pShooter, const Vector &vOrigin, const QAngle &vAngles, int iWeaponID, int iMode, int iSeed )
{
	if ( !pShooter )
		return;

	if ( !weaponParams_t::GetWeaponInfo( iWeaponID ) )
		return;

	TE_FireWeaponBullets( pShooter, vOrigin, vAngles, iWeaponID, iMode, iSeed );

	if ( pShooter->IsPlayer() )
	{
		CBlackMesaPlayer *pPlayer = static_cast< CBlackMesaPlayer * >( pShooter );
		pPlayer->NoteWeaponFired();

		lagcompensation->StartLagCompensation( pPlayer, LAG_COMPENSATE_HITBOXES_ALONG_RAY );
		pShooter->FireWeaponBullets( vOrigin, vAngles, iWeaponID, iMode, iSeed );
		lagcompensation->FinishLagCompensation( pPlayer );
	}
	else
	{
		pShooter->FireWeaponBullets( vOrigin, vAngles, iWeaponID, iMode, iSeed );
	}
}

void CBaseCombatCharacter::FireWeaponBullets( const Vector &vecOrigin, const QAngle &vecAngles, int iWeaponID, int iMode, int iSeed )
{
}
#endif // !CLIENT_DLL

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Finds the best auto-aim target for a player. Singleplayer only, and off unless sk_autoaim_enabled is 1.
//			Every entity with FL_AIMTARGET is a possible target. The view pull is in C_BlackMesaPlayer::UpdateAutoAimView.
//
//=============================================================================//

// Black Mesa's gamerules.h has no extern for gamerules.cpp's sk_autoaim_mode; this TU has its own.
#define sk_autoaim_mode sk_autoaim_mode_gamerules
#include "cbase.h"
#undef sk_autoaim_mode
#include "autoaimsystem.h"
#include "igamesystem.h"
#include "gamerules.h"
#include "basecombatweapon.h"
#include "debugoverlay_shared.h"
#include "engine/ivdebugoverlay.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar skill;
extern bool IsPlayerHoldingItem( CBaseEntity *pEntity );

static ConVar sk_autoaim_enabled( "sk_autoaim_enabled", "0", FCVAR_ARCHIVE|FCVAR_REPLICATED );
static ConVar sk_autoaim_mode( "sk_autoaim_mode", "1", FCVAR_ARCHIVE|FCVAR_REPLICATED );
// 1 = list all targets with their scores, 2 = also draw each target's radius
static ConVar sk_autoaim_debug( "sk_autoaim_debug", "0", FCVAR_CHEAT );

// 1, 2, 3 = easy, normal, hard. The size of each target is multiplied by this: 7.5, 5.625, 4.21875 (skill.cfg)
static ConVar sk_autoaim_scale1( "sk_autoaim_scale1", "5.0", FCVAR_ARCHIVE|FCVAR_REPLICATED );
static ConVar sk_autoaim_scale2( "sk_autoaim_scale2", "3.0", FCVAR_ARCHIVE|FCVAR_REPLICATED );
static ConVar sk_autoaim_scale3( "sk_autoaim_scale3", "0.0", FCVAR_ARCHIVE|FCVAR_REPLICATED );

// How fast the view turns to the target: 5, 3.75, 2.8125 (skill.cfg)
static ConVar sk_autoaim_magnetism1( "sk_autoaim_magnetism1", "5.0", FCVAR_ARCHIVE|FCVAR_REPLICATED );
static ConVar sk_autoaim_magnetism2( "sk_autoaim_magnetism2", "3.0", FCVAR_ARCHIVE|FCVAR_REPLICATED );
static ConVar sk_autoaim_magnetism3( "sk_autoaim_magnetism3", "0.0", FCVAR_ARCHIVE|FCVAR_REPLICATED );

// Cosine of the largest angle from the crosshair: 0.75, 0.85, 0.962, so 41, 32 and 16 degrees (skill.cfg)
static ConVar sk_autoaim_consideration_cone1( "sk_autoaim_consideration_cone1", "0.25", FCVAR_ARCHIVE|FCVAR_REPLICATED );
static ConVar sk_autoaim_consideration_cone2( "sk_autoaim_consideration_cone2", "0.5", FCVAR_ARCHIVE|FCVAR_REPLICATED );
static ConVar sk_autoaim_consideration_cone3( "sk_autoaim_consideration_cone3", "0.75", FCVAR_ARCHIVE|FCVAR_REPLICATED );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CAutoAimGameSystem : public CAutoGameSystemPerFrame, public IEntityListener, public IAutoAimSystem
{
public:
	CAutoAimGameSystem();

	// CAutoGameSystemPerFrame
	virtual void LevelInitPreEntity();
	virtual void LevelShutdownPostEntity();
	virtual void FrameUpdatePreEntityThink();

	// IEntityListener
	virtual void OnEntityCreated( CBaseEntity *pEntity );
	virtual void OnEntitySpawned( CBaseEntity *pEntity );
	virtual void OnEntityDeleted( CBaseEntity *pEntity );
	virtual void OnEntityFlagsChanged( CBaseEntity *pEntity, int flagsAdded, int flagsRemoved );

	// IAutoAimSystem
	virtual bool		IsAutoAimEnabled( void ) const;
	virtual bool		IsAutoAimAllowed( void ) const;
	virtual int			GetAutoAimMode( void ) const;
	virtual float		GetAutoAimScale( void ) const;
	virtual void		Repopulate( void );
	virtual CBaseEntity	*GetBestAutoAimCandidate( CBasePlayer *pPlayer, Vector &vecAim, float flMaxDist, float flScale ) const;
	virtual bool		GetAutoAimCandidates( CUtlVector< EHANDLE > &candidates ) const;
	virtual float		GetAutoAimScore( const Vector &vecSrc, const Vector &vecDir, const Vector &vecTarget, CBaseEntity *pTarget, float flScale, CBaseCombatWeapon *pWeapon ) const;

private:
	bool ShouldAddEntity( CBaseEntity *pEntity ) const;
	void AddEntity( CBaseEntity *pEntity );
	void RemoveEntity( CBaseEntity *pEntity );

	CUtlVector< EHANDLE >	m_Entities;
	bool					m_bBackgroundMap;
};

//-----------------------------------------------------------------------------
bool CAutoAimGameSystem::IsAutoAimEnabled( void ) const
{
	return sk_autoaim_enabled.GetBool();
}

//-----------------------------------------------------------------------------
int CAutoAimGameSystem::GetAutoAimMode( void ) const
{
	return sk_autoaim_mode.GetInt();
}

//-----------------------------------------------------------------------------
float CAutoAimGameSystem::GetAutoAimScale( void ) const
{
	switch ( skill.GetInt() )
	{
	case 1:
		return sk_autoaim_scale1.GetFloat();
	case 2:
		return sk_autoaim_scale2.GetFloat();
	case 3:
		return sk_autoaim_scale3.GetFloat();
	}

	return 0.0f;
}

//-----------------------------------------------------------------------------
// 1 = the crosshair is on the middle of the target, 0 = the line of fire misses its auto-aim radius
float CAutoAimGameSystem::GetAutoAimScore( const Vector &vecSrc, const Vector &vecDir, const Vector &vecTarget, CBaseEntity *pTarget, float flScale, CBaseCombatWeapon *pWeapon ) const
{
	Vector vecNearestPoint = UTIL_PointOnLineNearestPoint( vecSrc, vecSrc + vecDir * MAX_TRACE_LENGTH, vecTarget );
	Vector vecDiff = vecTarget - vecNearestPoint;

#ifdef _MSC_VER
	float flTotalScale = flScale;
	if ( flScale != 1.0f && pWeapon )
	{
		flTotalScale = pWeapon->WeaponAutoAimScale() * flScale;
	}

	float flDistSqr = vecDiff.LengthSqr();
	float flRadius = pTarget->GetAutoAimRadius() * flTotalScale;
#else
	if ( flScale != 1.0f )
	{
		if ( pWeapon )
			flScale *= pWeapon->WeaponAutoAimScale();
	}

	float flRadius = pTarget->GetAutoAimRadius() * flScale;
	float flDistSqr = vecDiff.LengthSqr();
#endif
	float flRadiusSqr = flRadius * flRadius;

	float flScore = ( flDistSqr <= flRadiusSqr ) ? ( 1.0f - ( flDistSqr / flRadiusSqr ) ) : 0.0f;

	if ( sk_autoaim_debug.GetInt() == 2 )
	{
#ifdef _MSC_VER
		byte r, g, b;
		if ( flScore > 0.0f )
		{
			r = 255;
			g = 255;
			b = 0;
		}
		else
		{
			r = 50;
			g = 50;
			b = 50;
		}
#else
		int r = ( flScore > 0.0f ) ? 255 : 50;
		int g = ( flScore > 0.0f ) ? 255 : 50;
		int b = ( flScore > 0.0f ) ? 0 : 50;
#endif
		NDebugOverlay::Circle( vecTarget, flRadius, r, g, b, 255, true, 0.0f );
	}

	return flScore;
}

//-----------------------------------------------------------------------------
bool CAutoAimGameSystem::IsAutoAimAllowed( void ) const
{
	if ( !IsAutoAimEnabled() || m_bBackgroundMap || !g_pGameRules )
		return false;

	return !g_pGameRules->IsMultiplayer();
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::FrameUpdatePreEntityThink()
{
	if ( !sk_autoaim_debug.GetBool() )
		return;

	CBasePlayer *pPlayer = UTIL_GetLocalPlayer();

	int nLine = 0;
	engine->Con_NPrintf( nLine++, "Auto Aim Game System:" );
	engine->Con_NPrintf( nLine++, "----------------------------------------------" );
	engine->Con_NPrintf( nLine++, "Tracked entities: %d", m_Entities.Count() );
	engine->Con_NPrintf( nLine++, "" );

	for ( int i = 0; i < m_Entities.Count(); i++ )
	{
		const char *pszName = m_Entities[i]->GetClassname();
		engine->Con_NPrintf( nLine++, "%d: %s", i, pszName );

		CBaseEntity *pEntity = m_Entities[i];

		Vector vecSrc = pPlayer->Weapon_ShootPosition();
		QAngle angEyes = pPlayer->EyeAngles();
		Vector vecForward;
		AngleVectors( angEyes, &vecForward );

		float flScore = GetAutoAimScore( vecSrc, vecForward, pEntity->GetAutoAimCenter(), pEntity, GetAutoAimScale(), pPlayer->GetActiveWeapon() );

		debugoverlay->AddTextOverlay( pEntity->GetAbsOrigin(), 0, 0.0f, "Auto-aim candidate: %d", i );
		debugoverlay->AddTextOverlay( pEntity->GetAbsOrigin(), 1, 0.0f, "Auto-aim score: %f", flScore );
	}
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::LevelShutdownPostEntity()
{
	gEntList.RemoveListenerEntity( this );
	m_Entities.Purge();
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::LevelInitPreEntity()
{
	gEntList.AddListenerEntity( this );
	m_Entities.Purge();
	m_bBackgroundMap = ( gpGlobals->eLoadType == MapLoad_Background );
}

//-----------------------------------------------------------------------------
CBaseEntity *CAutoAimGameSystem::GetBestAutoAimCandidate( CBasePlayer *pPlayer, Vector &vecAim, float flMaxDist, float flScale ) const
{
	if ( !pPlayer )
		return NULL;

	CBaseCombatWeapon *pWeapon = pPlayer->GetActiveWeapon();
	int nWaterLevel = pPlayer->GetWaterLevel();

	Vector vecSrc = pPlayer->Weapon_ShootPosition();
	QAngle eyeAngles = pPlayer->EyeAngles();
	Vector vecForward, vecRight, vecUp;
	AngleVectors( eyeAngles, &vecForward, &vecRight, &vecUp );

	float flBestScore = 0.0f;
	CBaseEntity *pBestEntity = NULL;

	CBaseEntity *pIgnore = NULL;
	if ( pPlayer->IsInAVehicle() )
	{
		pIgnore = pPlayer->GetVehicleEntity();
	}

	CTraceFilterSkipTwoEntities traceFilter( pPlayer, pIgnore, COLLISION_GROUP_NONE );

	for ( int i = 0; i < m_Entities.Count(); i++ )
	{
		CBaseEntity *pEntity = m_Entities[i];

		// Don't aim at yourself
		if ( pEntity == pPlayer )
			continue;

		if ( !pEntity->IsAlive() || pEntity->IsMarkedForDeletion() )
			continue;

		if ( IsPlayerHoldingItem( pEntity ) )
			continue;

		// Don't autoaim at anything that doesn't want to be.
		if ( !pEntity->ShouldAttractAutoAim( pPlayer ) )
			continue;

		if ( !g_pGameRules->ShouldAutoAim( pPlayer, pEntity->edict() ) )
			continue;

		// If this entity is an NPC, only aim if it is an enemy.
		if ( pEntity->MyNPCPointer() )
			if ( pPlayer->IRelationType( pEntity ) != D_HT )
				continue;
		// don't look through water
		if ( ( nWaterLevel != 3 && pEntity->GetWaterLevel() == 3 ) || ( nWaterLevel == 3 && pEntity->GetWaterLevel() == 0 ) )
			continue;

		Vector vecCenter = pEntity->GetAutoAimCenter();
		Vector vecDir = vecCenter - vecSrc;

		// Skip if out of range.
		if ( vecDir.Length() > flMaxDist )
			continue;

		vecDir.NormalizeInPlace();

		float flDot = DotProduct( vecDir, vecForward );

		float flCone = 0.75f;
		switch ( skill.GetInt() )
		{
		case 1:
			flCone = sk_autoaim_consideration_cone1.GetFloat();
			break;
		case 2:
			flCone = sk_autoaim_consideration_cone2.GetFloat();
			break;
		case 3:
			flCone = sk_autoaim_consideration_cone3.GetFloat();
			break;
		}

		if ( flDot < flCone )
			continue;

		// Walking targets have a second, much smaller limit: 7 degrees
		if ( !( pEntity->GetFlags() & FL_FLY ) )
		{
			// Refuse to take wild shots at targets far from reticle.
			float flMaxDeflection = pWeapon ? pWeapon->GetMaxAutoAimDeflection() : 0.9921875f;

			if ( flDot < flMaxDeflection )
			{
				// Be lenient if the player is looking down, though. 30 degrees through 90 degrees of pitch.
				if ( eyeAngles.x < 30.0f || eyeAngles.x > 90.0f || g_pGameRules->GetAutoAimMode() != AUTOAIM_ON_CONSOLE )
					continue;
			}
		}

		float flScore = GetAutoAimScore( vecSrc, vecForward, vecCenter, pEntity, flScale, pWeapon );
		if ( flScore <= flBestScore )
			continue;

		trace_t tr;
		UTIL_TraceLine( vecSrc, vecCenter, MASK_SHOT, &traceFilter, &tr );

		if ( tr.fraction != 1.0f && tr.m_pEnt != pEntity )
			continue;

		// This is the best candidate so far.
		flBestScore = flScore;
		pBestEntity = pEntity;
		vecAim = vecDir;
	}

	return pBestEntity;
}

static CAutoAimGameSystem s_AutoAimGameSystem;

IAutoAimSystem *AutoAimSystem()
{
	return &s_AutoAimGameSystem;
}

//-----------------------------------------------------------------------------
CAutoAimGameSystem::CAutoAimGameSystem() : CAutoGameSystemPerFrame( "AutoAimSystem" )
{
	m_bBackgroundMap = false;
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::RemoveEntity( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return;

	m_Entities.FindAndRemove( pEntity );
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::OnEntityDeleted( CBaseEntity *pEntity )
{
	RemoveEntity( pEntity );
}

//-----------------------------------------------------------------------------
bool CAutoAimGameSystem::ShouldAddEntity( CBaseEntity *pEntity ) const
{
	if ( !pEntity )
		return false;

	if ( !( pEntity->GetFlags() & FL_AIMTARGET ) )
		return false;

	if ( ( pEntity->IsNPC() && !pEntity->IsAlive() ) || !pEntity->edict() )
		return false;

	if ( pEntity->IsMarkedForDeletion() )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
bool CAutoAimGameSystem::GetAutoAimCandidates( CUtlVector< EHANDLE > &candidates ) const
{
	candidates = m_Entities;
	return true;
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::AddEntity( CBaseEntity *pEntity )
{
	if ( m_Entities.Find( pEntity ) != m_Entities.InvalidIndex() )
		return;

	m_Entities.AddToTail( pEntity );
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::OnEntityCreated( CBaseEntity *pEntity )
{
	if ( ShouldAddEntity( pEntity ) )
	{
		AddEntity( pEntity );
	}
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::OnEntitySpawned( CBaseEntity *pEntity )
{
	if ( ShouldAddEntity( pEntity ) )
	{
		AddEntity( pEntity );
	}
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::OnEntityFlagsChanged( CBaseEntity *pEntity, int flagsAdded, int flagsRemoved )
{
	if ( !pEntity )
		return;

	if ( flagsAdded & FL_AIMTARGET )
	{
		if ( ShouldAddEntity( pEntity ) )
		{
			AddEntity( pEntity );
		}
	}
	else if ( flagsRemoved & FL_AIMTARGET )
	{
		RemoveEntity( pEntity );
	}
}

//-----------------------------------------------------------------------------
void CAutoAimGameSystem::Repopulate( void )
{
	m_Entities.Purge();

	for ( CBaseEntity *pEntity = gEntList.FirstEnt(); pEntity; pEntity = gEntList.NextEnt( pEntity ) )
	{
		if ( ShouldAddEntity( pEntity ) )
		{
			AddEntity( pEntity );
		}
	}
}

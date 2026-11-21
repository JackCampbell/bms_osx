//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Laser tripmine
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "bms_player.h"
#include "bm_mp_teamplay_gamerules.h"
#include "env_beam_team.h"
#include "env_sprite_team.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_detenator_tripmine_health( "sk_detenator_tripmine_health", "1", FCVAR_NOTIFY );
ConVar sk_detenator_tripmine_plr_dmg( "sk_detenator_tripmine_plr_dmg", "100", FCVAR_NOTIFY );
ConVar sk_detenator_tripmine_plr_dmg_radius( "sk_detenator_tripmine_plr_dmg_radius", "250", FCVAR_NOTIFY );
ConVar sk_detenator_tripmine_npc_dmg( "sk_detenator_tripmine_npc_dmg", "30", FCVAR_NOTIFY );
ConVar sk_detenator_tripmine_npc_dmg_radius( "sk_detenator_tripmine_npc_dmg_radius", "75", FCVAR_NOTIFY );
ConVar sk_detenator_tripmine_draw_bounds( "sk_detenator_tripmine_draw_bounds", "0", FCVAR_CHEAT );

#define TRIPMINE_MODEL		"models/weapons/w_tripmine.mdl"
#define TRIPMINE_BEAM		"sprites/laserbeam.vmt"
#define TRIPMINE_GLOW		"sprites/glow1.vmt"

//-----------------------------------------------------------------------------
// Ignores teammates of the thrower in team games.
//-----------------------------------------------------------------------------
class CTraceFilterTripMineTick : public CTraceFilter
{
public:
	CTraceFilterTripMineTick( const IHandleEntity *passentity, int collisionGroup, CBaseEntity *pThrower )
		: m_pPassEnt( passentity ), m_collisionGroup( collisionGroup ), m_pThrower( pThrower )
	{
	}

	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask );

private:
	const IHandleEntity *m_pPassEnt;
	int m_collisionGroup;
	CBaseEntity *m_pThrower;
};

class CGrenade_Tripmine : public CBlackMesaBaseDetonator
{
public:
	DECLARE_CLASS( CGrenade_Tripmine, CBlackMesaBaseDetonator );
	DECLARE_DATADESC();

	CGrenade_Tripmine()
	{
		m_vAttachedOrigin.Init();
		m_qAttachedAngles.Init();
		m_hAttachedTo = NULL;
		m_flOriginalBeamLengthSqr = 0.0f;
		m_hBeam = NULL;
		m_hLight = NULL;
		m_bPlacedByLevelDesigner = false;
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	Activate( void );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual void	UpdateOnRemove( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	Detonate( void );

	void			TripmineDormantThink( void );
	void			TripmineActiveThink( void );

	void			InputTripmineActivate( inputdata_t &inputdata );
	void			InputDetonate( inputdata_t &inputdata );

private:
	inline void CreateBeam( const Vector &vecEnd )
	{
		int iTeam = 0;
		int iOwner = 0;
		if ( g_pGameRules->IsMultiplayer() )
		{
			CBaseEntity *pThrower = GetThrower();
			if ( pThrower )
			{
				iTeam = pThrower->GetTeamNumber();
				iOwner = pThrower->entindex();
			}
		}

		m_hBeam = CEnvBeamTeam::BeamCreate( iTeam, iOwner, TRIPMINE_BEAM, 0.75f );
		if ( m_hBeam )
		{
			m_hBeam->PointEntInit( vecEnd, this );
			m_hBeam->SetEndAttachment( LookupAttachment( "beam" ) );
			m_hBeam->SetColor( 0, 216, 200 );
			m_hBeam->SetScrollRate( 25 );
			m_hBeam->SetBrightness( 64 );
		}
	}

	inline void CreateLight( void )
	{
		int iTeam = 0;
		int iOwner = 0;
		if ( g_pGameRules->IsMultiplayer() )
		{
			CBaseEntity *pThrower = GetThrower();
			if ( pThrower )
			{
				iTeam = pThrower->GetTeamNumber();
				iOwner = pThrower->entindex();
			}
		}

		m_hLight = CSpriteTeam::SpriteCreate( iTeam, iOwner, TRIPMINE_GLOW, vec3_origin, false );
		if ( m_hLight )
		{
			m_hLight->SetAttachment( this, LookupAttachment( "beam" ) );
			m_hLight->SetScale( 0.25f );
			m_hLight->SetTransparency( kRenderWorldGlow, 0, 216, 200, 255, kRenderFxNoDissipation );
		}
	}
	bool HasDetached( void )
	{
		if ( !m_hAttachedTo )
			return true;

		if ( ( m_hAttachedTo->GetAbsOrigin() - m_vAttachedOrigin ).LengthSqr() >= 4.0f )
			return true;

		return ( m_hAttachedTo->GetAbsAngles() - m_qAttachedAngles ).LengthSqr() >= 4.0f;
	}

	Vector					m_vAttachedOrigin;
	QAngle					m_qAttachedAngles;
	EHANDLE					m_hAttachedTo;
	float					m_flOriginalBeamLengthSqr;
	CHandle<CEnvBeamTeam>	m_hBeam;
	CHandle<CSpriteTeam>	m_hLight;
	bool					m_bPlacedByLevelDesigner;
	COutputEvent			m_OnDetonate;
};

LINK_ENTITY_TO_CLASS( grenade_tripmine, CGrenade_Tripmine );

BEGIN_DATADESC( CGrenade_Tripmine )
	DEFINE_FIELD( m_vAttachedOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( m_qAttachedAngles, FIELD_VECTOR ),
	DEFINE_FIELD( m_hAttachedTo, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flOriginalBeamLengthSqr, FIELD_FLOAT ),
	DEFINE_FIELD( m_bPlacedByLevelDesigner, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hBeam, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hLight, FIELD_EHANDLE ),
	DEFINE_FUNCTION( TripmineDormantThink ),
	DEFINE_FUNCTION( TripmineActiveThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TripmineActivate", InputTripmineActivate ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Detonate", InputDetonate ),
	DEFINE_OUTPUT( m_OnDetonate, "OnDetonate" ),
END_DATADESC()

void CGrenade_Tripmine::SelectModel( void )
{
	SetModel( TRIPMINE_MODEL );
}

void CGrenade_Tripmine::InputDetonate( inputdata_t &inputdata )
{
	Detonate();
}

bool CTraceFilterTripMineTick::ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
{
	if ( !StandardFilterRules( pHandleEntity, contentsMask ) )
		return false;

	CBaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );
	if ( !pEntity )
		return false;

	if ( pHandleEntity == m_pPassEnt )
		return false;

	if ( pEntity->ShouldCollide( m_collisionGroup, contentsMask ) )
	{
		if ( !g_pGameRules->ShouldCollide( m_collisionGroup, pEntity->GetCollisionGroup() ) )
			return false;

		if ( g_pGameRules->IsTeamplay() && BlackMesaMPTeamplayGameRules() )
		{
			if ( pEntity->IsPlayer() )
			{
				if ( m_pThrower && m_pThrower->GetTeamNumber() == pEntity->GetTeamNumber() )
				{
					if ( m_pThrower->entindex() != pEntity->entindex() )
						return false;
				}
				return true;
			}
		}

		return true;
	}

	return false;
#line 148
}

void CGrenade_Tripmine::TripmineDormantThink( void )
{
	if ( m_hBeam.IsValid() )
	{
		SetThink( &CGrenade_Tripmine::TripmineActiveThink );
		SetNextThink( gpGlobals->curtime );
		return;
	}

	if ( IsSolidFlagSet( FSOLID_NOT_SOLID ) )
	{
		if ( HasDetached() )
		{
			StopSound( "grenade_tripmine.WarmUp" );
		}
		else
		{
			SetNextThink( gpGlobals->curtime + 0.1f );
			return;
		}
	}

	Detonate();
	SetNextThink( gpGlobals->curtime + 0.1f );
}

void CGrenade_Tripmine::TripmineActiveThink( void )
{
	SetNextThink( gpGlobals->curtime + 0.1f );

	CTraceFilterTripMineTick filter( this, COLLISION_GROUP_NONE, GetThrower() );

	Vector vecOrigin, vecForward, vecRight, vecUp;
	matrix3x4_t matAttachment;
	int iAttachment = LookupAttachment( "beam" );
	if ( iAttachment >= 0 && GetAttachment( iAttachment, matAttachment ) )
	{
		MatrixGetColumn( matAttachment, 3, vecOrigin );
		MatrixVectors( matAttachment, &vecForward, &vecRight, &vecUp );
	}
	else
	{
		Msg( "Warning: Missing beam attachment on grenade_tripmine. Removing!!!!\n" );
		vecOrigin = GetAbsOrigin();
		AngleVectors( GetAbsAngles(), &vecForward, &vecRight, &vecUp );
	}

	trace_t tr;
	UTIL_TraceLine( vecOrigin, vecOrigin + vecForward * MAX_TRACE_LENGTH, MASK_SOLID, &filter, &tr );

	if ( tr.DidHitNonWorldEntity() )
	{
		if ( tr.m_pEnt->IsNPC() || tr.m_pEnt->IsPlayer() )
		{
			Detonate();
			return;
		}
	}

	if ( HasDetached() )
	{
		Detonate();
		return;
	}

	if ( fabs( m_flOriginalBeamLengthSqr - ( tr.endpos - tr.startpos ).LengthSqr() ) > 4.0f )
	{
		Detonate();
	}
}

void CGrenade_Tripmine::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	if ( !pThrower || !pThrower->IsPlayer() )
	{
		ChangeTeam( 0 );
		return;
	}

	m_bPlacedByLevelDesigner = false;

	CTraceFilterSkipTwoEntities filter( this, GetThrower(), COLLISION_GROUP_NONE );

	Vector vecOrigin, vecForward, vecRight, vecUp;
	matrix3x4_t matAttachment;
	int iAttachment = LookupAttachment( "beam" );
	if ( iAttachment >= 0 && GetAttachment( iAttachment, matAttachment ) )
	{
		MatrixGetColumn( matAttachment, 3, vecOrigin );
		MatrixVectors( matAttachment, &vecForward, &vecRight, &vecUp );
	}
	else
	{
		Msg( "Warning: Missing beam attachment on grenade_tripmine. Removing!!!!\n" );
		vecOrigin = GetAbsOrigin();
		AngleVectors( GetAbsAngles(), &vecForward, &vecRight, &vecUp );
	}

	trace_t tr;
	UTIL_TraceLine( vecOrigin, vecOrigin + vecForward * -8, MASK_SOLID, &filter, &tr );

	if ( !tr.DidHit() )
	{
		Detonate();
		return;
	}

	CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pThrower );
	if ( pPlayer )
	{
		pPlayer->AddTripmine( this );
	}

	SetDamage( sk_detenator_tripmine_plr_dmg.GetFloat() );
	m_flDamageRadius = sk_detenator_tripmine_plr_dmg_radius.GetFloat();

	SetOwnerEntity( NULL );
	SetThrower( pThrower );
	ChangeTeam( pThrower->GetTeamNumber() );

	if ( tr.DidHitNonWorldEntity() && tr.m_pEnt )
	{
		m_hAttachedTo = tr.m_pEnt;
		m_vAttachedOrigin = m_hAttachedTo->GetAbsOrigin();
		m_qAttachedAngles = m_hAttachedTo->GetAbsAngles();
	}

	EmitSound( "grenade_tripmine.WarmUp" );

	g_EventQueue.AddEvent( this, "TripmineActivate", 3.3995464f, this, this );

	SetThink( &CGrenade_Tripmine::TripmineDormantThink );
	SetNextThink( gpGlobals->curtime );
}

void CGrenade_Tripmine::InputTripmineActivate( inputdata_t &inputdata )
{
	if ( m_hBeam.IsValid() )
		return;

	CTraceFilterSimple filter( this, COLLISION_GROUP_NONE );

	Vector vecOrigin, vecForward, vecRight, vecUp;
	matrix3x4_t matAttachment;
	int iAttachment = LookupAttachment( "beam" );
	if ( iAttachment >= 0 && GetAttachment( iAttachment, matAttachment ) )
	{
		MatrixGetColumn( matAttachment, 3, vecOrigin );
		MatrixVectors( matAttachment, &vecForward, &vecRight, &vecUp );
	}
	else
	{
		Msg( "Warning: Missing beam attachment on grenade_tripmine. Removing!!!!\n" );
		vecOrigin = GetAbsOrigin();
		AngleVectors( GetAbsAngles(), &vecForward, &vecRight, &vecUp );
	}

	trace_t tr;
	UTIL_TraceLine( vecOrigin, vecOrigin + vecForward * MAX_TRACE_LENGTH, MASK_SOLID, &filter, &tr );

	m_flOriginalBeamLengthSqr = ( tr.endpos - tr.startpos ).LengthSqr();
	if ( m_flOriginalBeamLengthSqr < 1.0f )
	{
		Warning( "[WARNING]: Incorrectly placed tripmine at location %f, %f, %f\n", GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z );
		UTIL_Remove( this );
		return;
	}

	SetSolid( SOLID_BBOX );
	RemoveSolidFlags( FSOLID_NOT_SOLID );
	SetCollisionGroup( COLLISION_GROUP_NONE );

	CreateBeam( tr.endpos );
	CreateLight();

	int iHealth = clamp( sk_detenator_tripmine_health.GetInt(), 0, 100 );
	if ( iHealth > 0 )
	{
		m_takedamage = DAMAGE_YES;
		m_iHealth = iHealth;
	}

	SetThink( &CGrenade_Tripmine::TripmineActiveThink );
	SetNextThink( gpGlobals->curtime );

	if ( !m_bPlacedByLevelDesigner )
	{
		EmitSound( "grenade_tripmine.Activate" );
	}
}

void CGrenade_Tripmine::Precache( void )
{
	PrecacheModel( TRIPMINE_BEAM );
	PrecacheModel( TRIPMINE_GLOW );
	PrecacheScriptSound( "grenade_tripmine.Activate" );
	PrecacheScriptSound( "grenade_tripmine.WarmUp" );
	PrecacheModel( TRIPMINE_MODEL );

	BaseClass::Precache();
}

void CGrenade_Tripmine::Spawn( void )
{
	Precache();
	SelectModel();

	BaseClass::Spawn();

	SetMoveType( MOVETYPE_NONE );
	AddEffects( EF_NOSHADOW );
	SetSolidFlags( FSOLID_NOT_SOLID | FSOLID_NOT_STANDABLE );

	m_bPlacedByLevelDesigner = true;
	m_hAttachedTo = this;
	m_vAttachedOrigin = GetAbsOrigin();
	m_qAttachedAngles = GetAbsAngles();
}

void CGrenade_Tripmine::Activate( void )
{
	if ( m_bPlacedByLevelDesigner )
	{
		SetDamage( sk_detenator_tripmine_npc_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_tripmine_npc_dmg_radius.GetFloat();
		m_nDamageType = DMG_BLAST;

		variant_t emptyVariant;
		g_EventQueue.AddEvent( this, "TripmineActivate", emptyVariant, 1.0f, this, this );
	}

	BaseClass::Activate();
}

int CGrenade_Tripmine::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( g_pGameRules->IsTeamplay() && BlackMesaMPTeamplayGameRules() )
	{
		CBaseEntity *pAttacker = info.GetAttacker();
		CBaseEntity *pThrower = GetThrower();

		if ( pAttacker->IsDetonator() )
		{
			CGrenade_Tripmine *pTripmine = dynamic_cast< CGrenade_Tripmine * >( pAttacker );
			if ( pTripmine )
			{
				pAttacker = pTripmine->GetThrower();
			}
		}

		if ( pAttacker && pThrower )
		{
			if ( pAttacker->GetTeamNumber() == pThrower->GetTeamNumber() && pAttacker->entindex() != pThrower->entindex() )
				return 0;
		}
	}

	return BaseClass::OnTakeDamage( info );
}

void CGrenade_Tripmine::UpdateOnRemove( void )
{
	UTIL_Remove( m_hBeam );
	UTIL_Remove( m_hLight );

	BaseClass::UpdateOnRemove();
}

void CGrenade_Tripmine::Detonate( void )
{
	CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( GetThrower() );
	if ( pPlayer )
	{
		pPlayer->RemoveTripmine( this );
	}

	BaseClass::Detonate();

	m_OnDetonate.FireOutput( this, this );
}

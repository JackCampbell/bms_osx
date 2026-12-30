//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen jump pad (env_xen_pushpad). Throws players, physics objects and frag grenades.
//			With "target" it throws them at that entity and ignores "height". Without, they go up "height" units
//			and keep their sideways speed. In multiplayer an info_target needs "Transmit to client" ticked.
//
//=============================================================================//

#include "cbase.h"

#ifndef CLIENT_DLL
#include "props.h"
#include "particle_parse.h"
#include "bms_player.h"
#include "vphysics_interface.h"
#include "movevars_shared.h"
#else
#include "c_bms_player.h"
#include "vphysics_interface.h"
#include "movevars_shared.h"
#endif
#line 16

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

class CPropXenPushPad : public CBaseAnimating
{
public:
	DECLARE_CLASS( CPropXenPushPad, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CPropXenPushPad();

	virtual void	Precache( void );
	virtual void	Spawn( void );
	virtual int		UpdateTransmitState( void );
	virtual void	StartTouch( CBaseEntity *pOther );

	void			AnimateThink( void );

private:
	CNetworkHandle( CBaseEntity, m_hTarget );
	CNetworkVar( float, m_flHeight );
	CNetworkVar( float, m_flNextJump );
	CNetworkVar( bool, m_bMuteME );
	CNetworkVar( float, m_flNextJumpDelta );
	string_t		m_sTarget;
	EHANDLE			m_pPhysExplosion;
	COutputEvent	m_OnTrigger;
};

IMPLEMENT_SERVERCLASS_ST( CPropXenPushPad, DT_PropXenPushPad )
	SendPropEHandle( SENDINFO( m_hTarget ) ),
	SendPropFloat( SENDINFO( m_flNextJump ) ),
	SendPropFloat( SENDINFO( m_flHeight ) ),
	SendPropBool( SENDINFO( m_bMuteME ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CPropXenPushPad )
	DEFINE_OUTPUT( m_OnTrigger, "OnTrigger" ),
	DEFINE_KEYFIELD( m_sTarget, FIELD_STRING, "target" ),
	DEFINE_KEYFIELD( m_flHeight, FIELD_FLOAT, "height" ),
	DEFINE_FIELD( m_hTarget, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flNextJump, FIELD_FLOAT ),
	DEFINE_FIELD( m_pPhysExplosion, FIELD_EHANDLE ),
	DEFINE_KEYFIELD( m_bMuteME, FIELD_BOOLEAN, "m_bMuteME" ),
	// Seconds before the pad works again, for anybody. 0.5 if not set.
	DEFINE_KEYFIELD( m_flNextJumpDelta, FIELD_FLOAT, "nextjumpdelta" ),
	DEFINE_FUNCTION( AnimateThink ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_xen_pushpad, CPropXenPushPad );

void CPropXenPushPad::Precache( void )
{
	if ( GetModelName() == NULL_STRING )
	{
		SetModelName( MAKE_STRING( "models/xenians/jump_pad.mdl" ) );
	}

	PrecacheScriptSound( "xen_jumpPad.Launch" );
	PrecacheModel( STRING( GetModelName() ) );
	PrecacheParticleSystem( "xen_pushpad_push" );
}

int CPropXenPushPad::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_PVSCHECK );
}

void CPropXenPushPad::AnimateThink( void )
{
	SetPlaybackRate( 1.0f );

	if ( !g_pGameRules->IsMultiplayer() )
	{
		StudioFrameAdvance();
		DispatchAnimEvents( this );
		SetNextThink( gpGlobals->curtime + 0.1f );
	}

	if ( IsSequenceFinished() )
	{
		int iSequence = SelectWeightedSequence( ACT_IDLE );
		SetSequence( iSequence );
		SetCycle( 0 );
		ResetSequenceInfo();
	}
}

void CPropXenPushPad::Spawn( void )
{
	Precache();
	SetModel( STRING( GetModelName() ) );
	SetMoveType( MOVETYPE_NONE );
	SetSolid( SOLID_VPHYSICS );
	AddSolidFlags( FSOLID_NOT_SOLID | FSOLID_TRIGGER | FSOLID_NOT_STANDABLE );
	SetCollisionGroup( COLLISION_GROUP_PROJECTILE );

	static Vector vecMin( -60, -60, 0 );
	static Vector vecMax( 60, 60, 60 );
	SetCollisionBounds( vecMin, vecMax );

	m_hTarget = gEntList.FindEntityByName( NULL, STRING( m_sTarget ), NULL, this );

	CBaseEntity *pTarget = m_hTarget;
	if ( pTarget )
	{
		if ( g_pGameRules->IsMultiplayer() )
		{
			if ( FClassnameIs( pTarget, "info_target" ) && !( pTarget->GetEFlags() & EFL_FORCE_CHECK_TRANSMIT ) )
			{
				pTarget->SetEFlags( EFL_FORCE_CHECK_TRANSMIT );

				const char *pszName = STRING( GetEntityName() );
				const char *pszTargetName = pTarget->GetEntityName().ToCStr();
				Warning( "\"%s\" has info_target \"%s\" without 'Transmit to client' checked....CHECK IT!!!\n", ( pszName && pszName[0] ) ? pszName : GetClassname(), ( pszTargetName && pszTargetName[0] ) ? pszTargetName : "unknown" );
			}
		}
	}
#line 139

	m_pPhysExplosion = CBaseEntity::CreateNoSpawn( "env_physexplosion", GetAbsOrigin() + Vector( 0, 0, 24 ), GetAbsAngles(), this );
	if ( m_pPhysExplosion )
	{
		// Each launch also shoves loose physics objects within 600 units. No damage.
		m_pPhysExplosion->KeyValue( "magnitude", "60" );
		m_pPhysExplosion->KeyValue( "radius", "600" );
		m_pPhysExplosion->AddSpawnFlags( 5 );
		DispatchSpawn( m_pPhysExplosion );
	}

	if ( !g_pGameRules->IsMultiplayer() )
	{
		SetThink( &CPropXenPushPad::AnimateThink );
		SetNextThink( gpGlobals->curtime + gpGlobals->interval_per_tick );
	}
}

CPropXenPushPad::CPropXenPushPad() :
	m_sTarget( NULL_STRING )
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		SetPredictionEligible( true );
		UseClientSideAnimation();
	}

	m_hTarget = NULL;
	m_flHeight = 0.0f;
	m_flNextJump = 0.0f;
	m_bMuteME = false;
	m_flNextJumpDelta = 0.5f;
}

void CPropXenPushPad::StartTouch( CBaseEntity *pOther )
{
	if ( !pOther )
		return;

	bool bGrenade = false;
	CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pOther );

	IPhysicsObject *pPhysics = ( !pOther->IsPlayer() && pOther->GetMoveType() == MOVETYPE_VPHYSICS ) ? pOther->VPhysicsGetObject() : NULL;

	if ( !pPlayer && !pPhysics )
	{
		bGrenade = ( strcmp( pOther->GetClassname(), "grenade_frag" ) == 0 );
		if ( !bGrenade )
			return;
	}

	if ( m_flNextJump > gpGlobals->curtime )
		return;

	m_flNextJump = gpGlobals->curtime + m_flNextJumpDelta;

	CBaseEntity *pTarget = m_hTarget;
	float flGravity = pPhysics ? 600.0f : GetCurrentGravity();

	Vector vecVelocity;
	if ( pTarget )
	{
		vecVelocity = pTarget->GetAbsOrigin() - pOther->GetAbsOrigin();
		float flDist = vecVelocity.NormalizeInPlace();
		// Aims straight at the target, but gravity pulls them down on the way: they pass under it by a quarter of the
		// distance. Place the target higher than where they should arrive.
		vecVelocity *= FastSqrt( flGravity * 2.0f * flDist );
	}
	else
	{
		if ( pPhysics )
		{
			pPhysics->GetVelocity( &vecVelocity, NULL );
		}
		else if ( pPlayer || bGrenade )
		{
			vecVelocity = pOther->GetAbsVelocity();
		}

		vecVelocity.z = FastSqrt( flGravity * 2.0f * m_flHeight );
	}

	if ( vecVelocity.IsZero() )
		return;

	if ( pOther->GetFlags() & FL_ONGROUND )
	{
		pOther->SetGroundEntity( NULL );
	}

	if ( pPlayer )
	{
		pPlayer->SetBaseVelocity( vec3_origin );
		pPlayer->GetJumpData()->m_bIsPerformingJumpPadBoost = true;
		pPlayer->SetAbsVelocity( vecVelocity );
	}
	else if ( pPhysics )
	{
		float flDrag = 0.0f;
		pPhysics->SetDragCoefficient( &flDrag, &flDrag );
		pPhysics->SetDamping( &flDrag, &flDrag );

		AngularImpulse angVelocity = RandomAngularImpulse( -200.0f, 200.0f );
		pPhysics->SetVelocityInstantaneous( &vecVelocity, &angVelocity );

		CPhysicsProp *pProp = dynamic_cast< CPhysicsProp * >( pOther );
		if ( pProp )
		{
			pProp->OnPhysGunDrop( UTIL_GetLocalPlayer(), LAUNCHED_BY_CANNON );
		}
	}
	else if ( bGrenade )
	{
		pOther->SetBaseVelocity( vec3_origin );
		pOther->SetAbsVelocity( vecVelocity );
	}

	m_OnTrigger.FireOutput( pOther, this );

	if ( m_pPhysExplosion )
	{
		m_pPhysExplosion->KeyValue( "ignoredEntity", pOther->entindex() );
		m_pPhysExplosion->AcceptInput( "Explode", this, this, variant_t(), 0 );
	}

	int iSequence = SelectWeightedSequence( ACT_RANGE_ATTACK1 );
	if ( iSequence != ACT_INVALID )
	{
		SetSequence( iSequence );
		SetCycle( 0 );
		ResetSequenceInfo();
	}

	if ( g_pGameRules->IsMultiplayer() )
	{
		CRecipientFilter filter;
		filter.AddRecipientsByPAS( GetAbsOrigin() );
		if ( !m_bMuteME )
		{
			EmitSound( filter, entindex(), "xen_jumpPad.Launch" );
		}

		DispatchParticleEffect( "xen_pushpad_push", GetAbsOrigin() + Vector( 0, 0, 4 ), GetAbsAngles() );
	}
	else
	{
		if ( !m_bMuteME )
		{
			EmitSound( "xen_jumpPad.Launch" );
		}

		DispatchParticleEffect( "xen_pushpad_push", GetAbsOrigin() + Vector( 0, 0, 4 ), GetAbsAngles() );
	}
}

#endif // !CLIENT_DLL

#ifdef CLIENT_DLL

extern ConVar cl_predictjumppad;

class C_PropXenPushPad : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_PropXenPushPad, C_BaseAnimating );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	C_PropXenPushPad();

	virtual void	Spawn( void );
	virtual void	ClientThink( void );
	virtual void	UpdatePartitionListEntry( void );
	virtual C_BasePlayer *GetPredictionOwner( void );
	virtual bool	PredictionErrorShouldResetLatchedForAllPredictables( void ) { return false; }
	virtual bool	ShouldPredict( void );
	virtual void	StartTouch( C_BaseEntity *pOther );

	void			AnimateThink( void );

private:
	CNetworkHandle( C_BaseEntity, m_hTarget );
	CNetworkVar( float, m_flHeight );
	CNetworkVar( float, m_flNextJump );
	CNetworkVar( bool, m_bMuteME );
	CNetworkVar( float, m_flNextJumpDelta );
};

IMPLEMENT_CLIENTCLASS( C_PropXenPushPad, DT_PropXenPushPad, CPropXenPushPad )

BEGIN_RECV_TABLE( C_PropXenPushPad, DT_PropXenPushPad )
	RecvPropEHandle( RECVINFO( m_hTarget ) ),
	RecvPropFloat( RECVINFO( m_flNextJump ) ),
	RecvPropFloat( RECVINFO( m_flHeight ) ),
	RecvPropBool( RECVINFO( m_bMuteME ) ),
END_RECV_TABLE()

#define CPropXenPushPad C_PropXenPushPad

BEGIN_PREDICTION_DATA( CPropXenPushPad )
	DEFINE_PRED_FIELD( m_flNextJump, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flPlaybackRate, FIELD_FLOAT, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_flCycle, FIELD_FLOAT, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_nSequence, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_nNewSequenceParity, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_nResetEventsParity, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
END_PREDICTION_DATA()

BEGIN_DATADESC( CPropXenPushPad )
END_DATADESC()
#undef CPropXenPushPad

LINK_ENTITY_TO_CLASS( env_xen_pushpad, C_PropXenPushPad );

void C_PropXenPushPad::ClientThink( void )
{
	if ( !g_pGameRules->IsMultiplayer() )
	{
		SetNextClientThink( CLIENT_THINK_NEVER );
		return;
	}

	AnimateThink();
}

void C_PropXenPushPad::Spawn( void )
{
	Precache();
	SetModel( STRING( GetModelName() ) );
	SetMoveType( MOVETYPE_NONE );
	SetSolid( SOLID_VPHYSICS );
	AddSolidFlags( FSOLID_NOT_SOLID | FSOLID_TRIGGER | FSOLID_NOT_STANDABLE );
	SetCollisionGroup( COLLISION_GROUP_PROJECTILE );

	static Vector vecMin( -60, -60, 0 );
	static Vector vecMax( 60, 60, 60 );
	SetCollisionBounds( vecMin, vecMax );

	if ( g_pGameRules->IsMultiplayer() )
	{
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}

	int iSequence = SelectWeightedSequence( ACT_IDLE );
	SetSequence( iSequence );
}

C_PropXenPushPad::C_PropXenPushPad()
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		SetPredictionEligible( true );
		UseClientSideAnimation();
	}

	m_hTarget = NULL;
	m_flHeight = 0.0f;
	m_flNextJump = 0.0f;
	m_bMuteME = false;
	m_flNextJumpDelta = 0.5f;
}

void C_PropXenPushPad::AnimateThink( void )
{
	SetPlaybackRate( 1.0f );

	if ( !g_pGameRules->IsMultiplayer() )
	{
	}

	if ( IsSequenceFinished() )
	{
		int iSequence = SelectWeightedSequence( ACT_IDLE );
		SetSequence( iSequence );
		SetCycle( 0 );
		ResetSequenceInfo();
	}
}

void C_PropXenPushPad::UpdatePartitionListEntry( void )
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		partition->RemoveAndInsert( PARTITION_CLIENT_SOLID_EDICTS | PARTITION_CLIENT_RESPONSIVE_EDICTS | PARTITION_CLIENT_NON_STATIC_EDICTS, PARTITION_CLIENT_TRIGGER_ENTITIES, CollisionProp()->GetPartitionHandle() );
		return;
	}

	BaseClass::UpdatePartitionListEntry();
}

void C_PropXenPushPad::StartTouch( C_BaseEntity *pOther )
{
	if ( pOther && GetPredictable() && pOther->GetPredictable() && cl_predictjumppad.GetBool() )
	{
		bool bGrenade = false;
#ifdef _MSC_VER
		C_BlackMesaPlayer *pPlayer = ToBlackMesaPlayer( ToBasePlayer( pOther ) );
#else
		C_BlackMesaPlayer *pPlayer = pOther->IsPlayer() ? ToBlackMesaPlayer( pOther ) : NULL;
#endif
		IPhysicsObject *pPhysics = ( !pOther->IsPlayer() && pOther->GetMoveType() == MOVETYPE_VPHYSICS ) ? pOther->VPhysicsGetObject() : NULL;

		if ( !pPlayer && !pPhysics )
		{
#ifdef _MSC_VER
			bGrenade = V_strcmp( pOther->GetClassname(), "grenade_frag" ) == 0;
			if ( !bGrenade )
				return;
#else
			if ( strcmp( pOther->GetClassname(), "grenade_frag" ) )
				return;

			bGrenade = true;
#endif
		}

		if ( pPhysics && ( pPhysics->GetGameFlags() & FVPHYSICS_PLAYER_HELD ) )
			return;

		if ( m_flNextJump > gpGlobals->curtime )
			return;

		m_flNextJump = gpGlobals->curtime + m_flNextJumpDelta;

		C_BaseEntity *pTarget = m_hTarget;
		float flGravity = pPhysics ? 600.0f : GetCurrentGravity();

		Vector vecVelocity;
		if ( pTarget )
		{
#ifdef _MSC_VER
			vecVelocity = pTarget->GetAbsOrigin() - pOther->GetAbsOrigin();
			float flDist = vecVelocity.NormalizeInPlace();
			vecVelocity *= sqrt( flGravity * 2.0f * flDist );
#else
			Vector vecDelta = pTarget->GetAbsOrigin() - pOther->GetAbsOrigin();
			float flDist = VectorNormalize( vecDelta );
			vecVelocity = vecDelta * sqrt( 2.0f * flDist * flGravity );
#endif
		}
		else
		{
			if ( pPhysics )
			{
				pPhysics->GetVelocity( &vecVelocity, NULL );
			}
			else if ( pPlayer || bGrenade )
			{
				vecVelocity = pOther->GetAbsVelocity();
			}

#ifdef _MSC_VER
			vecVelocity.z = sqrt( flGravity * 2.0f * m_flHeight );
#else
			vecVelocity.z = sqrt( 2.0f * m_flHeight * flGravity );
#endif
		}

		if ( vecVelocity.IsZero() )
			return;

		if ( pOther->GetFlags() & FL_ONGROUND )
		{
			pOther->SetGroundEntity( NULL );
		}

		if ( pPlayer )
		{
			pPlayer->SetBaseVelocity( vec3_origin );
			pPlayer->GetJumpData()->m_bIsPerformingJumpPadBoost = true;
			pPlayer->SetAbsVelocity( vecVelocity );
			pPlayer->m_ubInterpolationFrame = ( pPlayer->m_ubInterpolationFrame + 1 ) % NOINTERP_PARITY_MAX;
		}
		else if ( pPhysics )
		{
			float flDrag = 0.0f;
			pPhysics->SetDragCoefficient( &flDrag, &flDrag );
			pPhysics->SetDamping( &flDrag, &flDrag );

#ifdef _MSC_VER
			AngularImpulse angVelocity = RandomAngularImpulse( -200.0f, 200.0f );
#else
			AngularImpulse angVelocity;
			angVelocity.x = rand() * ( 400.0f / VALVE_RAND_MAX ) - 200.0f;
			angVelocity.y = rand() * ( 400.0f / VALVE_RAND_MAX ) - 200.0f;
			angVelocity.z = rand() * ( 400.0f / VALVE_RAND_MAX ) - 200.0f;
#endif
			pPhysics->SetVelocityInstantaneous( &vecVelocity, &angVelocity );
		}
		else if ( bGrenade )
		{
			pOther->SetBaseVelocity( vec3_origin );
			pOther->SetAbsVelocity( vecVelocity );
			pOther->m_ubInterpolationFrame = ( pOther->m_ubInterpolationFrame + 1 ) % NOINTERP_PARITY_MAX;
		}

		int iSequence = SelectWeightedSequence( ACT_RANGE_ATTACK1 );
		if ( iSequence != ACT_INVALID )
		{
			SetSequence( iSequence );
			SetCycle( 0 );
			ResetSequenceInfo();
		}

		if ( !g_pGameRules->IsMultiplayer() )
		{
		}
	}
}

C_BasePlayer *C_PropXenPushPad::GetPredictionOwner( void )
{
	if ( g_pGameRules->IsMultiplayer() )
		return C_BasePlayer::GetLocalPlayer();

	return NULL;
}

bool C_PropXenPushPad::ShouldPredict( void )
{
	if ( !g_pGameRules->IsMultiplayer() )
		return false;

	C_BasePlayer *pOwner = GetPredictionOwner();
	if ( !pOwner || !pOwner->IsLocalPlayer() )
		return false;

	return true;
}

#endif // CLIENT_DLL

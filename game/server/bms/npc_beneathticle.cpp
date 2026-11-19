//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_basenpc.h"
#include "npcevent.h"
#include "gib.h"
#include "hl2_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_beneathicle_pull_speed( "sk_beneathicle_pull_speed", "96", 0 );
ConVar sk_beneathicle_strike_distance( "sk_beneathicle_strike_distance", "32", 0 );
ConVar sk_beneathicle_health( "sk_beneathicle_health", "50", 0 );
ConVar sk_beneathicle_bite_dmg_to_player( "sk_beneathicle_bite_dmg_to_player", "15", 0 );

int g_interactionBeneathicleVictimDangle;
int g_interactionBeneathicleVictimReleased;
int g_interactionBeneathicleVictimGrab;
int g_interactionBeneathicleVictimBite;
static int AE_BENEATHICLE_PUKEGIB;
static int AE_BENEATHICLE_BITE;
static int AE_BENEATHICLE_SPIT;
static int ACT_BENEATHICLE_SLURP;
static int ACT_BENEATHICLE_BITE_HUMAN;
static int ACT_BENEATHICLE_BITE_PLAYER;
static int ACT_BENEATHICLE_CHEW_HUMAN;
static int ACT_BENEATHICLE_BARF_HUMAN;
static int ACT_BENEATHICLE_TONGUE_WRAP;
static int ACT_BENEATHICLE_TASTE_SPIT;
static int ACT_BENEATHICLE_BITE_SMALL_THINGS;
static int ACT_BENEATHICLE_CHEW_SMALL_THINGS;

class CNPC_Beneathticle : public CAI_BaseNPC
{
public:
	CNPC_Beneathticle();
	DECLARE_CLASS( CNPC_Beneathticle, CAI_BaseNPC );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void Activate();
	virtual Class_T Classify();
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual Vector BodyTarget( Vector const& a0, bool a1 );
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual void PopulatePoseParameters();
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	void BeneathicleThink();
	void InputGoToNextHeight( inputdata_t &inputdata );
	bool CanPickup( CBaseCombatCharacter *pBCC );
	void ExtendTongue( float flLength );
	void SpawnDeathGibs();
	void LostPrey();
	void BitePrey();

	bool IsEnemyAPhysicsObject()
	{
		return GetEnemy() && !GetEnemy()->IsPlayer() && !GetEnemy()->MyNPCPointer() && ( GetEnemy()->GetMoveType() == MOVETYPE_VPHYSICS );
	}

	static const char *m_szGibNames[4];

	DEFINE_CUSTOM_AI;

private:
	int		m_nStrikeAttachment;	// 0xe38
	int		m_poseTongueHeight;	// 0xe3c
	float	m_flTongueHeightMin;	// 0xe40
	float	m_flTongueHeightMax;	// 0xe44
	CNetworkVar( bool, m_bIsGlowing );	// 0xe48
	char	m_pad_e49[3];
	CNetworkVar( float, m_flTongueLength );	// 0xe4c
	CNetworkVar( float, m_flBeneathiclePullSpeed );	// 0xe50
	CNetworkVar( Vector, m_vWaterSurface );	// 0xe54
	float	m_flTongueLengthOverride;	// 0xe60
	Vector	m_vLastEnemyPos;	// 0xe64
	bool	m_bPlayerWasStanding;	// 0xe70
	CNetworkVar( bool, m_bPullingPrey );	// 0xe71
	char	m_pad_e72[2];
	float	m_flVictimHeight;	// 0xe74
	CNetworkVar( EHANDLE, m_hPrey );	// 0xe78
	float	m_flNextBloodTime;	// 0xe7c
	int		m_nBloodColor;	// 0xe80
	Vector	m_vecBloodPos;	// 0xe84
	float	m_flLocalTimer;	// 0xe90
	bool	m_bInterpTongueLen;	// 0xe94
	char	m_pad_e95[15];
	// sizeof 3748 (0xea4)
};

const char *CNPC_Beneathticle::m_szGibNames[4] =
{
	"models/gibs/hgibs.mdl",
	"models/gibs/hgibs_scapula.mdl",
	"models/gibs/hgibs_rib.mdl",
	"models/gibs/hgibs_spine.mdl",
};

void CNPC_Beneathticle::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_Beneathticle::Precache()
{
	BaseClass::Precache();

	PrecacheModel( "models/xenians/barnacle_underwater.mdl" );
	PrecacheModel( "models/props_junk/rock001a.mdl" );

	PrecacheParticleSystem( "barnacle_slime" );
	PrecacheParticleSystem( "barnacle_bite_red" );
	PrecacheParticleSystem( "barnacle_bite_yellow" );

	PrecacheScriptSound( "NPC_Barnacle.Digest" );
	PrecacheScriptSound( "NPC_Barnacle.Scream" );
	PrecacheScriptSound( "NPC_Barnacle.PullPant" );
	PrecacheScriptSound( "NPC_Barnacle.TongueStretch" );
	PrecacheScriptSound( "NPC_Barnacle.FinalBite" );
	PrecacheScriptSound( "NPC_Barnacle.Die" );
	PrecacheScriptSound( "NPC_Barnacle.BreakNeck" );
}

void CNPC_Beneathticle::Activate()
{
	BaseClass::Activate();
}

Class_T CNPC_Beneathticle::Classify()
{
	return CLASS_BARNACLE;
}

void CNPC_Beneathticle::Event_Killed( CTakeDamageInfo const& a0 )
{
	BaseClass::Event_Killed( a0 );
}

Vector CNPC_Beneathticle::BodyTarget( Vector const& posSrc, bool bNoisy )
{
	Vector vecDir = GetAbsOrigin() - posSrc;
	VectorNormalize( vecDir );
	return GetAbsOrigin() + vecDir * 16;
}

void CNPC_Beneathticle::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();
	if ( nEvent == AE_BENEATHICLE_PUKEGIB )
	{
		CGib::SpawnSpecificGibs( this, 1, 50, 1, "models/gibs/hgibs_rib.mdl", 25 );
	}
	else if ( nEvent == AE_BENEATHICLE_BITE )
	{
		BitePrey();
	}
	else if ( nEvent == AE_BENEATHICLE_SPIT )
	{
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

void CNPC_Beneathticle::PopulatePoseParameters()
{
	m_nStrikeAttachment = LookupAttachment( "StrikePoint" );
	m_poseTongueHeight = LookupPoseParameter( "tongue_height" );
	GetPoseParameterRange( m_poseTongueHeight, m_flTongueHeightMin, m_flTongueHeightMax );

	BaseClass::PopulatePoseParameters();
}

int CNPC_Beneathticle::OnTakeDamage_Alive( CTakeDamageInfo const& inputInfo )
{
	CTakeDamageInfo info = inputInfo;

	if ( GetActivity() == ACT_IDLE )
	{
		SetActivity( ACT_SMALL_FLINCH );
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

bool CNPC_Beneathticle::CanPickup( CBaseCombatCharacter *pBCC )
{
	if ( !pBCC )
		return true;

	if ( !pBCC->IsAlive() )
		return false;

	if ( pBCC->IsPlayer() )
	{
		CBasePlayer *pPlayer = dynamic_cast<CBasePlayer *>( pBCC );
		if ( pPlayer->HasPhysicsFlag( PFLAG_ONBARNACLE ) )
			return false;
	}

	return true;
}

void CNPC_Beneathticle::ExtendTongue( float flLength )
{
	m_flTongueLength = flLength;
}

void CNPC_Beneathticle::SpawnDeathGibs()
{
	bool bDroppedAny = false;

	for ( int i = 0; i < ARRAYSIZE( m_szGibNames ); i++ )
	{
		if ( random->RandomInt( 0, 1 ) )
		{
			CGib::SpawnSpecificGibs( this, 2, 32, 1, m_szGibNames[i], 25 );
			bDroppedAny = true;
		}
	}

	if ( !bDroppedAny )
	{
		CGib::SpawnSpecificGibs( this, 1, 32, 1, m_szGibNames[0], 25 );
	}
}

void CNPC_Beneathticle::LostPrey()
{
	CBaseEntity * const pEnemy = GetEnemy();

	if ( pEnemy )
	{
		PhysEnableEntityCollisions( this, pEnemy );
		pEnemy->SetParent( NULL );

		CBaseCombatCharacter *pVictim = GetEnemyCombatCharacterPointer();
		if ( pVictim )
		{
			pVictim->DispatchInteraction( g_interactionBeneathicleVictimReleased, NULL, this );
			pVictim->RemoveEFlags( EFL_IS_BEING_LIFTED_BY_BARNACLE );
			pVictim->SetGroundEntity( NULL );
		}
		else if ( IsEnemyAPhysicsObject() )
		{
			pEnemy->RemoveEFlags( EFL_IS_BEING_LIFTED_BY_BARNACLE );
		}
	}

	m_bPullingPrey = false;
	SetEnemy( NULL );
	m_hPrey.Set( NULL );
}

void CNPC_Beneathticle::BitePrey()
{
	CBaseCombatCharacter *pVictim = GetEnemyCombatCharacterPointer();
	if ( !pVictim )
		return;

	EmitSound( "NPC_Barnacle.FinalBite" );

	m_flVictimHeight = GetEnemy()->WorldAlignSize().z;

	int iDamageType = DMG_SLASH | DMG_REMOVENORAGDOLL;
	int nDamage;
	if ( !pVictim->IsPlayer() )
	{
		iDamageType |= DMG_ALWAYSGIB;
		nDamage = pVictim->m_iHealth;
	}
	else
	{
		nDamage = sk_beneathicle_bite_dmg_to_player.GetFloat();
	}

	pVictim->m_bForceServerRagdoll = false;
	pVictim->TakeDamage( CTakeDamageInfo( this, this, nDamage, iDamageType | DMG_CRUSH ) );

	if ( pVictim->IsPlayer() && pVictim->m_iHealth <= 0 )
	{
		LostPrey();
		return;
	}

	m_flNextBloodTime = 0.0f;
	m_nBloodColor = pVictim->BloodColor();
	CollisionProp()->NormalizedToWorldSpace( Vector( 0.5f, 0.5f, 0.0f ), &m_vecBloodPos );

	if ( m_nBloodColor == BLOOD_COLOR_RED )
	{
		DispatchParticleEffect( "barnacle_bite_red", PATTACH_POINT_FOLLOW, this, "innards" );
	}
	else if ( m_nBloodColor == BLOOD_COLOR_YELLOW || m_nBloodColor == BLOOD_COLOR_GREEN )
	{
		DispatchParticleEffect( "barnacle_bite_yellow", PATTACH_POINT_FOLLOW, this, "innards" );
	}
}

void CNPC_Beneathticle::BeneathicleThink()
{
}

void CNPC_Beneathticle::InputGoToNextHeight( inputdata_t &inputdata )
{
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

IMPLEMENT_SERVERCLASS_ST( CNPC_Beneathticle, DT_Beneathticle )
	SendPropBool( SENDINFO( m_bIsGlowing ) ),	// +0xe48
	SendPropFloat( SENDINFO( m_flTongueLength ), 0, SPROP_NOSCALE ),	// +0xe4c
	SendPropBool( SENDINFO( m_bPullingPrey ) ),	// +0xe71
	SendPropVector( SENDINFO( m_vWaterSurface ) ),	// +0xe54 netvar_flags=1
	SendPropFloat( SENDINFO( m_flBeneathiclePullSpeed ), 0, SPROP_NOSCALE ),	// +0xe50
	SendPropEHandle( SENDINFO( m_hPrey ) ),	// +0xe78
END_SEND_TABLE()

BEGIN_DATADESC( CNPC_Beneathticle )	// base CAI_BaseNPC
	DEFINE_FIELD( m_flTongueLength, FIELD_FLOAT ),	// +0xe4c
	DEFINE_FIELD( m_vWaterSurface, FIELD_POSITION_VECTOR ),	// +0xe54
	DEFINE_FIELD( m_vLastEnemyPos, FIELD_POSITION_VECTOR ),	// +0xe64
	DEFINE_FIELD( m_bPlayerWasStanding, FIELD_BOOLEAN ),	// +0xe70
	DEFINE_FIELD( m_bPullingPrey, FIELD_BOOLEAN ),	// +0xe71
	DEFINE_FIELD( m_flVictimHeight, FIELD_FLOAT ),	// +0xe74
	DEFINE_FIELD( m_vecBloodPos, FIELD_POSITION_VECTOR ),	// +0xe84
	DEFINE_FIELD( m_flLocalTimer, FIELD_FLOAT ),	// +0xe90
	DEFINE_FIELD( m_bInterpTongueLen, FIELD_BOOLEAN ),	// +0xe94
	DEFINE_FIELD( m_hPrey, FIELD_EHANDLE ),	// +0xe78
	DEFINE_FIELD( m_bIsGlowing, FIELD_BOOLEAN ),	// +0xe48
	DEFINE_FUNCTION( BeneathicleThink ),
	DEFINE_KEYFIELD( m_flBeneathiclePullSpeed, FIELD_FLOAT, "TonguePullSpeed" ),	// +0xe50
	DEFINE_KEYFIELD( m_flTongueLengthOverride, FIELD_FLOAT, "TongueLength" ),	// +0xe60
	DEFINE_INPUTFUNC( FIELD_STRING, "GoToNextHeight", InputGoToNextHeight ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_beneathticle, CNPC_Beneathticle );	// sizeof 3748

AI_BEGIN_CUSTOM_NPC( npc_cnpc_beneathticle, CNPC_Beneathticle )

	DECLARE_INTERACTION( g_interactionBeneathicleVictimDangle )
	DECLARE_INTERACTION( g_interactionBeneathicleVictimReleased )
	DECLARE_INTERACTION( g_interactionBeneathicleVictimGrab )
	DECLARE_INTERACTION( g_interactionBeneathicleVictimBite )

	DECLARE_ANIMEVENT( AE_BENEATHICLE_PUKEGIB )
	DECLARE_ANIMEVENT( AE_BENEATHICLE_BITE )
	DECLARE_ANIMEVENT( AE_BENEATHICLE_SPIT )

	DECLARE_ACTIVITY( ACT_BENEATHICLE_SLURP )
	DECLARE_ACTIVITY( ACT_BENEATHICLE_BITE_HUMAN )
	DECLARE_ACTIVITY( ACT_BENEATHICLE_BITE_PLAYER )
	DECLARE_ACTIVITY( ACT_BENEATHICLE_CHEW_HUMAN )
	DECLARE_ACTIVITY( ACT_BENEATHICLE_BARF_HUMAN )
	DECLARE_ACTIVITY( ACT_BENEATHICLE_TONGUE_WRAP )
	DECLARE_ACTIVITY( ACT_BENEATHICLE_TASTE_SPIT )
	DECLARE_ACTIVITY( ACT_BENEATHICLE_BITE_SMALL_THINGS )
	DECLARE_ACTIVITY( ACT_BENEATHICLE_CHEW_SMALL_THINGS )

AI_END_CUSTOM_NPC()

CNPC_Beneathticle::CNPC_Beneathticle()
{
	COMPILE_TIME_ASSERT( offsetof( CNPC_Beneathticle, m_nStrikeAttachment ) == 0xe38 );
	COMPILE_TIME_ASSERT( offsetof( CNPC_Beneathticle, m_bIsGlowing ) == 0xe48 );
}

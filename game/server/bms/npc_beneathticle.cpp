//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#ifdef _MSC_VER
#include <algorithm>
#endif
#include "particle_parse.h"
#include "props.h"
#include "ai_basenpc.h"
#include "npcevent.h"
#include "gib.h"
#include "hl2_player.h"
#include "npc_barnacle.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Underwater barnacle that grows upwards: its tongue reaches from the floor to the water surface. Key TongueLength
// sets a fixed length instead, key TonguePullSpeed overrides the pull speed.
// Works properly on players and physics objects only: NPCs get stuck to the tongue but are never pulled or bitten.
// The cvars are spelled "beneathicle" and are not in skill.cfg, so these defaults are what the game uses.

ConVar sk_beneathicle_pull_speed( "sk_beneathicle_pull_speed", "96", 0 );
ConVar sk_beneathicle_strike_distance( "sk_beneathicle_strike_distance", "32", 0 );	// Bites when the prey is this close to the mouth
ConVar sk_beneathicle_health( "sk_beneathicle_health", "50", 0 );
ConVar sk_beneathicle_bite_dmg_to_player( "sk_beneathicle_bite_dmg_to_player", "15", 0 );

// Nothing sends Dangle or Bite. Only the player answers Grab (CBlackMesaPlayer::HandleInteraction).
int g_interactionBeneathicleVictimDangle;
int g_interactionBeneathicleVictimReleased;
int g_interactionBeneathicleVictimGrab;
int g_interactionBeneathicleVictimBite;
static int AE_BENEATHICLE_PUKEGIB;
static int AE_BENEATHICLE_BITE;
static int AE_BENEATHICLE_SPIT;							// Does nothing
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
	~CNPC_Beneathticle();
	DECLARE_CLASS( CNPC_Beneathticle, CAI_BaseNPC );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn()
	{
		Precache();
		SetModel( "models/xenians/barnacle_underwater.mdl" );

		BaseClass::Spawn();

		SetAnimatedEveryTick( true );
		SetSimulatedEveryTick( true );

		SetSolid( SOLID_BBOX );
		SetSolidFlags( FSOLID_NOT_STANDABLE | FSOLID_NOT_MOVEABLE );
		SetMoveType( MOVETYPE_NONE );
		CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );
		SetBloodColor( BLOOD_COLOR_GREEN );
		SetMaxHealth( sk_beneathicle_health.GetFloat() );
		SetHealth( GetMaxHealth() );
		SetEFlags( EFL_NO_DAMAGE_FORCES );
		m_takedamage = DAMAGE_YES;
		m_flFieldOfView = 0.7f;
		SetState( NPC_STATE_NONE );
		SetDefaultEyeOffset();
		AddEffects( EF_NOSHADOW );
		AddFlag( FL_AIMTARGET );

		SetActivity( ACT_IDLE );
		SetPlaybackRate( random->RandomFloat( 0.8f, 1.2f ) );

		m_bPullingPrey = false;

		IPhysicsObject *pPhys = VPhysicsInitShadow( false, false );
		if ( pPhys )
		{
			pPhys->SetMass( 500 );
		}

		DeployTongue();

		SetThink( &CNPC_Beneathticle::BeneathicleThink );
		SetNextThink( gpGlobals->curtime + 0.125f );

#ifdef _MSC_VER
		m_bIsGlowing = true;
#else
		if ( !m_bIsGlowing )
			m_bIsGlowing.GetForModify() = true;
#endif
	}

	virtual void Precache()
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

	virtual void Activate()
	{
		BaseClass::Activate();
	}

	virtual Class_T Classify();
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual Vector BodyTarget( Vector const& a0, bool a1 );

	virtual void HandleAnimEvent( animevent_t *pEvent )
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

	virtual void PopulatePoseParameters()
	{
		m_nStrikeAttachment = LookupAttachment( "StrikePoint" );
		m_poseTongueHeight = LookupPoseParameter( "tongue_height" );
		GetPoseParameterRange( m_poseTongueHeight, m_flTongueHeightMin, m_flTongueHeightMax );

		BaseClass::PopulatePoseParameters();
	}

	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& inputInfo )
	{
		CTakeDamageInfo info = inputInfo;

		if ( GetActivity() == ACT_IDLE )
		{
			SetActivity( ACT_SMALL_FLINCH );
		}

		return BaseClass::OnTakeDamage_Alive( info );
	}

	void BeneathicleThink();
	void WaitTillDead();
	void InputGoToNextHeight( inputdata_t &inputdata );
	bool CanPickup( CBaseCombatCharacter *pBCC );
	CBaseEntity *TongueTouchEnt( float &flLength );
	void UpdateTongue();
	void ExtendTongue( float flLength );
	void DeployTongue();
	void SpawnDeathGibs();
	void PullPrey();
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
	CNetworkVector( m_vWaterSurface );	// 0xe54
	float	m_flTongueLengthOverride;	// 0xe60
	Vector	m_vLastEnemyPos;	// 0xe64
	bool	m_bPlayerWasStanding;	// 0xe70
	CNetworkVar( bool, m_bPullingPrey );	// 0xe71
	char	m_pad_e72[2];
	float	m_flVictimHeight;	// 0xe74
	CNetworkHandle( CBaseEntity, m_hPrey );	// 0xe78
	float	m_flNextBloodTime;	// 0xe7c
	int		m_nBloodColor;	// 0xe80
	Vector	m_vecBloodPos;	// 0xe84
	float	m_flLocalTimer;	// 0xe90
	bool	m_bInterpTongueLen;	// 0xe94
	char	m_pad_e95[3];
	float	m_flInterpStartLength;	// 0xe98
	float	m_flInterpStartTime;	// 0xe9c
	float	m_flInterpDuration;	// 0xea0
	// sizeof 3748 (0xea4)
};

const char *CNPC_Beneathticle::m_szGibNames[4] =
{
	"models/gibs/hgibs.mdl",
	"models/gibs/hgibs_scapula.mdl",
	"models/gibs/hgibs_rib.mdl",
	"models/gibs/hgibs_spine.mdl",
};

Class_T CNPC_Beneathticle::Classify()
{
	return CLASS_BARNACLE;
}

CNPC_Beneathticle::~CNPC_Beneathticle()
{
}

Vector CNPC_Beneathticle::BodyTarget( Vector const& posSrc, bool bNoisy )
{
	Vector vecDir = ( GetAbsOrigin() - posSrc ).Normalized();
	return GetAbsOrigin() + vecDir * 16;
}

void CNPC_Beneathticle::InputGoToNextHeight( inputdata_t &inputdata )
{
	const char *pszParams = inputdata.value.String();
	if ( !pszParams )
	{
		Warning( "Null input passed to InputMoveTongue!\n" );
		Warning( "npc_beneathicle at %f,%f,%f %s\n", GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z, STRING( GetEntityName() ) );
		return;
	}

	char szParams[1000];
	V_strncpy( szParams, pszParams, sizeof( szParams ) );
	// "height seconds". Both are needed: with only one number atof( NULL ) crashes.
	char *pszHeight = strtok( szParams, " " );
	char *pszTime = strtok( NULL, " " );

	m_flInterpStartLength = m_flTongueLength;
	m_flTongueLength = atof( pszHeight );
	m_flInterpDuration = atof( pszTime );
	m_flInterpStartTime = gpGlobals->curtime;
	m_bInterpTongueLen = true;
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

void CNPC_Beneathticle::Event_Killed( const CTakeDamageInfo &info )
{
	SendOnKilledGameEvent( info );

	AddSolidFlags( FSOLID_NOT_SOLID );
	m_takedamage = DAMAGE_NO;
	m_lifeState	= LIFE_DYING;

	LostPrey();

	SpawnDeathGibs();

	// Puke blood
	UTIL_BloodSpray( GetAbsOrigin(), Vector(0,0,-1), BLOOD_COLOR_RED, 8, FX_BLOODSPRAY_ALL );

	// Put blood on the ground if near enough
	trace_t bloodTrace;
	AI_TraceLine( GetAbsOrigin(), GetAbsOrigin() - Vector( 0, 0, 256 ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &bloodTrace);
	
	if ( bloodTrace.fraction < 1.0f )
	{
		UTIL_BloodDecalTrace( &bloodTrace, BLOOD_COLOR_RED );
	}

	EmitSound( "NPC_Barnacle.Die" );

	SetActivity( ACT_DIESIMPLE );

	StudioFrameAdvance();

	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
	SetThink ( &CNPC_Beneathticle::WaitTillDead );

	m_bIsGlowing = false;
}

void CNPC_Beneathticle::BitePrey()
{
	CBaseCombatCharacter *pVictim = GetEnemyCombatCharacterPointer();
	if ( !pVictim )
		return;

	EmitSound( "NPC_Barnacle.FinalBite" );

	m_flVictimHeight = GetEnemy()->WorldAlignSize().z;

	int iDamageType = DMG_SLASH;
	int nDamage;
	if ( !pVictim->IsPlayer() )
	{
		iDamageType |= DMG_ALWAYSGIB;
		// Exactly enough to kill, and always gibs
		nDamage = pVictim->m_iHealth;
	}
	else
	{
		nDamage = sk_beneathicle_bite_dmg_to_player.GetFloat();
	}

	pVictim->m_bForceServerRagdoll = false;
	pVictim->TakeDamage( CTakeDamageInfo( this, this, nDamage, iDamageType | DMG_CRUSH | DMG_REMOVENORAGDOLL ) );

	if ( !pVictim->IsPlayer() || pVictim->m_iHealth > 0 )
	{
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
	else
	{
		LostPrey();
	}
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

#define BENEATHICLE_CHECK_SPACING	12					// Half width of the column that grabs, in units
CBaseEntity *CNPC_Beneathticle::TongueTouchEnt( float &flLength )
{
	Vector delta = Vector( BENEATHICLE_CHECK_SPACING, BENEATHICLE_CHECK_SPACING, 0 );
	Vector mins = GetAbsOrigin() - delta;
	Vector maxs = GetAbsOrigin() + delta;
	mins.z = GetAbsOrigin().z;
	maxs.z = m_vWaterSurface.Get().z;

	CBaseEntity *pList[10];
	CTongueEntitiesEnum tongueEnum( pList, 10 );
	partition->EnumerateElementsInBox( PARTITION_ENGINE_SOLID_EDICTS, mins, maxs, false, &tongueEnum );
	int nCount = tongueEnum.GetCount();
	if ( !nCount )
		return NULL;

	for ( int i = 0; i < nCount; i++ )
	{
		CBaseEntity *pTest = pList[i];

		// Can't lift something that's in the process of being lifted...
		if ( pTest->IsEFlagSet( EFL_IS_BEING_LIFTED_BY_BARNACLE ) )
			continue;

		// Deal with physics objects
		if ( pTest->GetMoveType() == MOVETYPE_VPHYSICS )
		{
			// If this is an item, make sure it's near the tongue before lifting it.
			if ( pTest->GetSolidFlags() & FSOLID_TRIGGER )
			{
				if ( UTIL_DistApprox2D( WorldSpaceCenter(), pTest->WorldSpaceCenter() ) > 16 )
				{
					continue;
				}
			}

			flLength = fabs( GetAbsOrigin().z - pTest->WorldSpaceCenter().z );
			return pTest;
		}

		// NPCs + players
		CBaseCombatCharacter *pVictim = ToBaseCombatCharacter( pTest );
		if ( !pVictim )
			continue;

		if ( pVictim->IsNPC() && pVictim->SelectWeightedSequence( ACT_DIERAGDOLL ) == ACTIVITY_NOT_AVAILABLE )
			continue;

		// only clients and monsters
		if ( pTest != this && 
			 IRelationType( pTest ) == D_HT && 
			 pVictim->m_lifeState != LIFE_DEAD &&
			 pVictim->m_lifeState != LIFE_DYING &&
			 !( pVictim->GetFlags() & FL_NOTARGET )	)	
		{
			flLength = fabs( GetAbsOrigin().z - pTest->WorldSpaceCenter().z );
			return pTest;
		}
	}

	return NULL;
}

void CNPC_Beneathticle::UpdateTongue()
{
	if ( m_bInterpTongueLen )
	{
		float flLength = Lerp( ( gpGlobals->curtime - m_flInterpStartTime ) / m_flInterpDuration, m_flInterpStartLength, (float)m_flTongueLength );
		SetPoseParameter( m_poseTongueHeight, flLength );
		m_vWaterSurface.GetForModify().z = GetAbsOrigin().z + flLength;

		if ( gpGlobals->curtime >= m_flInterpStartTime + m_flInterpDuration )
		{
			m_bInterpTongueLen = false;
		}
	}
	else
	{
		SetPoseParameter( m_poseTongueHeight, m_flTongueLength );
	}
}

void CNPC_Beneathticle::WaitTillDead()
{
	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );

	StudioFrameAdvance();
	DispatchAnimEvents( this );

	if ( IsActivityFinished() )
	{
		// death anim finished. 
		StopAnimation();
	}

	float goalAltitude = 72;

	Vector vecOrigin = GetAbsOrigin();
	Vector vecTip;
	vecTip.x = GetAbsOrigin().x;
	vecTip.y = GetAbsOrigin().y;
	vecTip.z = GetAbsOrigin().z + m_flTongueLength;

	trace_t tr;
	AI_TraceLine( vecOrigin, vecOrigin + Vector( 0, 0, 256 ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction < 1.0 )
	{
		float distToSurface = VectorLength( vecOrigin - m_vWaterSurface );
		float clearance = distToSurface - goalAltitude;

		if ( clearance < 80 )
		{
			if ( distToSurface - 80 > distToSurface * .5 )
			{
				goalAltitude = distToSurface - 80;
			}
			else
			{
				goalAltitude = distToSurface * .5;
			}
		}
	}

	float flDist = ( GetAbsOrigin() - vecTip ).Length();
	float flDelta = fabs( flDist - goalAltitude );
	if ( flDelta > 20.0f )
	{
		float flNewLength;
		float dt = gpGlobals->curtime - GetLastThink();
		if ( m_flTongueLength >= goalAltitude )
		{
#ifdef _MSC_VER
			flNewLength = std::max( goalAltitude, m_flTongueLength - m_flBeneathiclePullSpeed * dt );
#else
			flNewLength = MAX( goalAltitude, m_flTongueLength - m_flBeneathiclePullSpeed * dt );
#endif
		}
		else
		{
#ifdef _MSC_VER
			flNewLength = std::min( goalAltitude, m_flTongueLength + m_flBeneathiclePullSpeed * dt );
#else
			flNewLength = MIN( goalAltitude, m_flTongueLength + m_flBeneathiclePullSpeed * dt );
#endif
		}
		m_flTongueLength = flNewLength;
	}

	bool bTongueInPosition = ( flDelta <= 1.0f );
	if ( IsActivityFinished() && bTongueInPosition )
	{
		SetThink( NULL );
		m_lifeState = LIFE_DEAD;
	}
	else
	{
		UpdateTongue();
	}
}

void CNPC_Beneathticle::ExtendTongue( float flLength )
{
	m_flTongueLength = flLength;
}

void CNPC_Beneathticle::DeployTongue()
{
	Vector vecOrigin = GetAbsOrigin();

	float flSurface;
	if ( m_flTongueLengthOverride > 0 )
	{
		flSurface = vecOrigin.z + m_flTongueLengthOverride;
	}
	else
	{
		flSurface = UTIL_FindWaterSurface( vecOrigin, vecOrigin.z, vecOrigin.z + MAX_TRACE_LENGTH );
	}

	m_vWaterSurface = Vector( vecOrigin.x, vecOrigin.y, flSurface );
	m_flTongueLength = vecOrigin.DistTo( m_vWaterSurface );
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

void CNPC_Beneathticle::PullPrey()
{
	float dt = gpGlobals->curtime - GetLastThink();
	m_flLocalTimer += dt;
	// Pulls in jerks, about 1.6 per second, so on average at 64% of the pull speed
	float flPull = fabsf( sinf( m_flLocalTimer * 5.0f ) );
	flPull *= m_flBeneathiclePullSpeed * dt;
	m_flTongueLength -= flPull;

	CBaseEntity *pEnemy = GetEnemy();
	Vector vecTip = GetAbsOrigin();
	float flTipZ = vecTip.z + m_flTongueLength;
	UTIL_SetOrigin( pEnemy, Vector( 0, 0, 0 ) );

	Vector vecStrike;
	GetAttachment( m_nStrikeAttachment, vecStrike );

	if ( fabs( vecStrike.z - flTipZ - 8.0f ) < sk_beneathicle_strike_distance.GetFloat() )
	{
		m_bPullingPrey = false;
		SetActivity( (Activity)ACT_BENEATHICLE_BITE_PLAYER );
	}
}

void CNPC_Beneathticle::BeneathicleThink()
{
	float flLength;
	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );

	StudioFrameAdvance();
	CollisionProp()->MarkSurroundingBoundsDirty();
	UpdateWaterState();
	UpdateTongue();

	if ( GetEnemy() )
	{
		if ( !GetEnemy()->IsAlive() )
		{
			m_bPullingPrey = false;
			SetEnemy( NULL );
			m_hPrey.Set( NULL );
			return;
		}

		if ( m_bPullingPrey )
		{
			PullPrey();
		}
	}
	else
	{
		// If idle and no nearby client, don't think so often
		Vector vecSurroundMins, vecSurroundMaxs;
		CollisionProp()->WorldSpaceSurroundingBounds( &vecSurroundMins, &vecSurroundMaxs );
		// No player could see it: thinks every 1 to 1.5 s, so it is slow to grab
		if ( !UTIL_FindClientInPVS( vecSurroundMins, vecSurroundMaxs ) )
		{
			SetNextThink( gpGlobals->curtime + random->RandomFloat(1,1.5) );
		}

		if ( IsActivityFinished() && GetActivity() != ACT_IDLE )
		{
			SetActivity( ACT_IDLE );
			SetPlaybackRate( random->RandomFloat( 0.8f, 1.2f ) );
		}

		CBaseEntity *pTouchEnt = TongueTouchEnt( flLength );
		if ( !pTouchEnt )
			return;

		// Happens before the Grab answer below, so an NPC stays attached although the grab then fails
		pTouchEnt->SetParent( this, LookupAttachment( "TongueEnd" ) );

		if ( flLength > m_flTongueLength )
		{
			float dt = gpGlobals->curtime - GetLastThink();
			ExtendTongue( m_flTongueLength - dt * m_flBeneathiclePullSpeed );
		}

		Vector vecGrabPos = pTouchEnt->EyePosition();
		CBaseCombatCharacter *pBCC = dynamic_cast<CBaseCombatCharacter *>( pTouchEnt );
		if ( !pBCC || pBCC->DispatchInteraction( g_interactionBeneathicleVictimGrab, NULL, this ) )
		{
			EmitSound( "NPC_Barnacle.Scream" );
			SetEnemy( pTouchEnt );
			m_hPrey.Set( pTouchEnt );

			// Set our touch flag so no one else tries to grab us this frame
			pTouchEnt->AddEFlags( EFL_IS_BEING_LIFTED_BY_BARNACLE );
			pTouchEnt->SetBaseVelocity( Vector( 0, 0, 0 ) );
			pTouchEnt->SetAbsVelocity( Vector( 0, 0, 0 ) );

			Vector vecToPrey = pTouchEnt->GetAbsOrigin() - GetAbsOrigin();
			m_flTongueLength = pTouchEnt->GetAbsOrigin().z - GetAbsOrigin().z;

			m_flLocalTimer = 60.0f;
			m_bPullingPrey = true;
			SetActivity( (Activity)ACT_BENEATHICLE_SLURP );
		}
	}

	StudioFrameAdvance();
	DispatchAnimEvents( this );
}

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

IMPLEMENT_SERVERCLASS_ST( CNPC_Beneathticle, DT_Beneathticle )
	SendPropBool( SENDINFO( m_bIsGlowing ) ),	// +0xe48
	SendPropFloat( SENDINFO( m_flTongueLength ), 0, SPROP_NOSCALE ),	// +0xe4c
	SendPropBool( SENDINFO( m_bPullingPrey ) ),	// +0xe71
	SendPropVector( SENDINFO( m_vWaterSurface ) ),	// +0xe54 netvar_flags=1
	SendPropFloat( SENDINFO( m_flBeneathiclePullSpeed ), 0, SPROP_NOSCALE ),	// +0xe50
	SendPropEHandle( SENDINFO( m_hPrey ) ),	// +0xe78
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( npc_beneathticle, CNPC_Beneathticle );	// sizeof 3748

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
	DEFINE_THINKFUNC( BeneathicleThink ),
	DEFINE_KEYFIELD( m_flBeneathiclePullSpeed, FIELD_FLOAT, "TonguePullSpeed" ),	// +0xe50
	DEFINE_KEYFIELD( m_flTongueLengthOverride, FIELD_FLOAT, "TongueLength" ),	// +0xe60
	DEFINE_INPUTFUNC( FIELD_STRING, "GoToNextHeight", InputGoToNextHeight ),
END_DATADESC()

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
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	COMPILE_TIME_ASSERT( offsetof( CNPC_Beneathticle, m_nStrikeAttachment ) == 0xe38 );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	COMPILE_TIME_ASSERT( offsetof( CNPC_Beneathticle, m_bIsGlowing ) == 0xe48 );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	COMPILE_TIME_ASSERT( offsetof( CNPC_Beneathticle, m_flInterpDuration ) == 0xea0 );
#endif

	m_nStrikeAttachment = -1;
	m_poseTongueHeight = -1;
	m_flTongueHeightMin = 0;
	m_flTongueHeightMax = 0;
	m_flTongueLength = 0;
	m_bPullingPrey = false;
	m_bPlayerWasStanding = false;
	m_flVictimHeight = 0;
	m_flNextBloodTime = -1;
	m_nBloodColor = BLOOD_COLOR_YELLOW;
	m_flLocalTimer = 0;
	m_flTongueLengthOverride = 0;
	m_bInterpTongueLen = false;
	m_flInterpStartTime = 0;
	m_flInterpDuration = 0;
	m_flBeneathiclePullSpeed = sk_beneathicle_pull_speed.GetFloat();

	SetPredictionEligible( true );
}

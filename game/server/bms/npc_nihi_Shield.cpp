//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The Nihilanth's shield sphere and its frontal vortex shield.
//
//=============================================================================//

#include "cbase.h"
#include "npc_nihi_Shield.h"
#include "npc_nihilanth.h"
#include "npc_nihi_Ballz.h"
#include "saverestore_utlvector.h"
#include "mathlib/vmatrix.h"
#include "eventlist.h"
#include "hl2_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Defined in dt_send.cpp; not declared in dt_send.h.
void SendProxy_Color32ToInt32( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );

#define NIHI_SHIELD_MODEL			"models/props_xen/c4a4/nihilanth_sphere_shield.mdl"
#define NIHI_VORTEX_SHIELD_MODEL	"models/props_xen/c4a4/nihilanth_vortex_shield_simple.mdl"

#define NIHI_SHIELD_MAX_IMPACTS		32

//-----------------------------------------------------------------------------
// CEntityWithNihiShield
//-----------------------------------------------------------------------------
bool CEntityWithNihiShield::RegisterShield( CPropNihilanthShield *pShield )
{
	m_pShield = pShield;
	return true;
}

bool CEntityWithNihiShield::OnShieldDead( void )
{
	m_pShield = NULL;
	return true;
}

void CEntityWithNihiShield::RepairShield( float flAmount )
{
	if ( m_pShield )
	{
		m_pShield->TakeHealth( flAmount, -1 );
	}
}

int CEntityWithNihiShield::OnShieldDamage( const CTakeDamageInfo &info )
{
	return info.GetDamage();
}

//-----------------------------------------------------------------------------
// CPropNihilanthShield
//-----------------------------------------------------------------------------
BEGIN_DATADESC( CPropNihilanthShield )
	DEFINE_KEYFIELD( m_fStartHP, FIELD_FLOAT, "m_fStartHP" ),
	DEFINE_KEYFIELD( m_szGaurdedEntityName, FIELD_STRING, "m_szGaurdedEntityName" ),
	DEFINE_ARRAY( m_arrImpactPoints, FIELD_VECTOR, NIHI_SHIELD_MAX_IMPACTS ),
	DEFINE_ARRAY( m_arrImpactFactor, FIELD_FLOAT, NIHI_SHIELD_MAX_IMPACTS ),
	DEFINE_FIELD( m_nImpactCount, FIELD_INTEGER ),
	DEFINE_FIELD( m_fHPFactorShield, FIELD_FLOAT ),
	DEFINE_FIELD( m_fHealingBoost, FIELD_FLOAT ),
	DEFINE_FUNCTION( MahThink ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CPropNihilanthShield, DT_PropNihilanthShield )
	SendPropInt( SENDINFO( m_nImpactCount ) ),
	SendPropFloat( SENDINFO( m_fHPFactorShield ), 0, SPROP_NOSCALE ),
	SendPropArray3( SENDINFO_ARRAY3( m_arrImpactPoints ), SendPropVector( SENDINFO_ARRAY( m_arrImpactPoints ), 0, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_arrImpactFactor ), SendPropFloat( SENDINFO_ARRAY( m_arrImpactFactor ), 0, SPROP_NOSCALE ) ),
END_SEND_TABLE()

//-----------------------------------------------------------------------------
// CNihilanth_Shield_Front
//-----------------------------------------------------------------------------
BEGIN_DATADESC( CNihilanth_Shield_Front )
	DEFINE_FIELD( m_tMyState, FIELD_INTEGER ),
	DEFINE_FIELD( m_fMyRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_fGatheredDamage_fire, FIELD_FLOAT ),
	DEFINE_FIELD( m_fGatheredDamage_shock, FIELD_FLOAT ),
	DEFINE_ARRAY( m_fTimeToDie, FIELD_FLOAT, 4 ),
	DEFINE_FIELD( m_pEnemy, FIELD_CLASSPTR ),
	DEFINE_FIELD( m_pGaurdedEntity, FIELD_CLASSPTR ),
	DEFINE_UTLVECTOR( m_listBallz, FIELD_CLASSPTR ),
	DEFINE_UTLVECTOR( m_listBallz_Offsets, FIELD_VECTOR ),
	DEFINE_FIELD( m_fColImpactDelta, FIELD_FLOAT ),
	DEFINE_FIELD( m_fTimeToPrepToFire, FIELD_FLOAT ),
	DEFINE_FIELD( m_fTimeToFire, FIELD_FLOAT ),
	DEFINE_FIELD( m_nBallzPerSec, FIELD_INTEGER ),
	DEFINE_FIELD( m_tShieldColor, FIELD_COLOR32 ),
	DEFINE_FIELD( m_tShieldColorFire, FIELD_COLOR32 ),
	DEFINE_FIELD( m_bPrepToFire, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fPrepToFireRadius, FIELD_INTEGER ),
	DEFINE_ARRAY( m_arrImpactPoints, FIELD_VECTOR, NIHI_SHIELD_MAX_IMPACTS ),
	DEFINE_ARRAY( m_arrImpactFactor, FIELD_FLOAT, NIHI_SHIELD_MAX_IMPACTS ),
	DEFINE_ARRAY( m_arrImpactDmgType, FIELD_INTEGER, NIHI_SHIELD_MAX_IMPACTS ),
	DEFINE_ARRAY( m_arrImpactDmg, FIELD_FLOAT, NIHI_SHIELD_MAX_IMPACTS ),
	DEFINE_FIELD( m_nImpactCount, FIELD_INTEGER ),
	DEFINE_FUNCTION( MahThink ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_nihi_shield, CPropNihilanthShield );

IMPLEMENT_SERVERCLASS_ST( CNihilanth_Shield_Front, DT_PropNihilanthShield_Front )
	SendPropInt( SENDINFO( m_tShieldColor ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt32 ),
	SendPropInt( SENDINFO( m_tShieldColorFire ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt32 ),
	SendPropBool( SENDINFO( m_bPrepToFire ) ),
	SendPropFloat( SENDINFO( m_fPrepToFireRadius ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_arrImpactPoints ), SendPropVector( SENDINFO_ARRAY( m_arrImpactPoints ), 0, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_arrImpactFactor ), SendPropFloat( SENDINFO_ARRAY( m_arrImpactFactor ), 0, SPROP_NOSCALE ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_arrImpactDmgType ), SendPropInt( SENDINFO_ARRAY( m_arrImpactDmgType ), 0, SPROP_NOSCALE ) ),
	SendPropInt( SENDINFO( m_nImpactCount ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( prop_nihi_shield_front, CNihilanth_Shield_Front );

//-----------------------------------------------------------------------------
void CNihilanth_Shield_Front::OnRestore( void )
{
	BaseClass::OnRestore();
}

//-----------------------------------------------------------------------------
void CPropNihilanthShield::PopulatePoseParameters( void )
{
	BaseClass::PopulatePoseParameters();
}

//-----------------------------------------------------------------------------
void CPropNihilanthShield::Event_Killed( const CTakeDamageInfo &info )
{
	if ( m_pGuardedEntity )
	{
		m_pGuardedEntity->OnShieldDead();
	}

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
void CNihilanth_Shield_Front::Event_Killed( const CTakeDamageInfo &info )
{
	if ( m_pGaurdedEntity )
	{
		m_pGaurdedEntity->m_bVortexSpawned = false;
	}

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
void CNihilanth_Shield_Front::PopulatePoseParameters( void )
{
	BaseClass::PopulatePoseParameters();

	m_nSpawnSequence = LookupSequence( "spawn" );
	m_nImpactSequence = LookupSequence( "impact" );
	m_nSpinStartSequence = LookupSequence( "spin_start" );
	m_nSpinLoopSequence = LookupSequence( "spin_loop" );
	m_nCatchAttachment = LookupAttachment( "catch" );
	m_nSpinLoopStartEvent = EventList_RegisterPrivateEvent( "AE_VORTEXSHIELD_SPIN_LOOP_START" );
}

//-----------------------------------------------------------------------------
void CPropNihilanthShield::OnRestore( void )
{
	BaseClass::OnRestore();

	BindToProtectedEntity();
}

//-----------------------------------------------------------------------------
int CPropNihilanthShield::TakeHealth( float flHealth, int bitsDamageType )
{
	int nResult = BaseClass::TakeHealth( flHealth, bitsDamageType );
	UpdateMyHPFactor();
	return nResult;
}

//-----------------------------------------------------------------------------
void CPropNihilanthShield::Spawn( void )
{
	static ConVarRef sk_nihi_hp_shield( "sk_nihi_hp_shield" );

	const char *szModel = STRING( GetModelName() );
	if ( !*szModel )
	{
		szModel = NIHI_SHIELD_MODEL;
	}

	PrecacheModel( szModel );
	SetModelName( MAKE_STRING( szModel ) );

	SetMoveType( MOVETYPE_NONE );
	SetSolid( SOLID_VPHYSICS );
	SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );

	BaseClass::Spawn();

	m_takedamage = DAMAGE_YES;
	m_iHealth = m_fStartHP = sk_nihi_hp_shield.GetFloat();
	m_iMaxHealth = m_fStartHP;

	SetBlocksLOS( false );

	BindToProtectedEntity();

	SetThink( &CPropNihilanthShield::MahThink );
	SetNextThink( gpGlobals->curtime );
}

//-----------------------------------------------------------------------------
int CNihilanth_Shield_Front::OnTakeDamage( const CTakeDamageInfo &info )
{
	static ConVarRef sk_nihi_vs_col_shift_impact_per_dmg( "sk_nihi_vs_col_shift_impact_per_dmg" );
	static ConVarRef sk_nihi_vs_col_shift_delta_max( "sk_nihi_vs_col_shift_delta_max" );
	static ConVarRef sk_nihi_vs_impact_max_rad( "sk_nihi_vs_impact_max_rad" );
	static ConVarRef sk_nihi_vs_impact_factor_per_dmg( "sk_nihi_vs_impact_factor_per_dmg" );
	static ConVarRef sk_nihi_vs_impact_factor_max_single( "sk_nihi_vs_impact_factor_max_single" );
	static ConVarRef sk_nihi_vs_impact_factor_gluon_mul( "sk_nihi_vs_impact_factor_gluon_mul" );

	EmitSound( "npc.nihilanth.shield_hit" );

	if ( m_tMyState != 0 )
		return 0;

	int bitsDamageType = info.GetDamageType();
	Vector vecPos = info.GetDamagePosition();
	Vector vecOrigin = GetAbsOrigin();
	Vector vecLocal = vecPos - vecOrigin;

	VMatrix matWorld( EntityToWorldTransform() ), matInv;
	if ( !MatrixInverseGeneral( matWorld, matInv ) )
	{
		Warning( "CNihilanth_Shield_Front::OnTakeDamage - INVERSE MATRIX FAILED!!! \n" );
	}
	VectorTransform( vecPos.Base(), matInv.As3x4(), vecLocal.Base() );

	float flClosest = FLT_MAX;
	int iClosest = -1;
	for ( int i = 0; i < m_nImpactCount; i++ )
	{
		Vector vecDelta = m_arrImpactPoints[i] - vecLocal;
		float flDist = sqrtf( DotProduct( vecDelta, vecDelta ) );
		if ( flDist < flClosest )
		{
			iClosest = i;
			flClosest = flDist;
		}
	}

	if ( iClosest != -1 && flClosest < sk_nihi_vs_impact_max_rad.GetFloat() )
	{
		DevMsg( "Attacked impact point %d with dmg: %f \n", iClosest, info.GetDamage() );

		float flFactor = info.GetDamage() * sk_nihi_vs_impact_factor_per_dmg.GetFloat();
		flFactor = Clamp( flFactor, 0.0f, sk_nihi_vs_impact_factor_max_single.GetFloat() );
		if ( info.GetDamageType() & DMG_ENERGYBEAM )
		{
			flFactor *= sk_nihi_vs_impact_factor_gluon_mul.GetFloat();
		}

		flFactor = clamp( m_arrImpactFactor[iClosest] + flFactor, 0.0f, 1.0f );
		m_arrImpactFactor.Set( iClosest, flFactor );
		m_arrImpactDmg.Set( iClosest, m_arrImpactDmg[iClosest] + info.GetDamage() );
	}
	else
	{
		DevMsg( "Creating new Impact point with dmg: %f \n", info.GetDamage() );

		if ( m_nImpactCount < NIHI_SHIELD_MAX_IMPACTS )
		{
			int iNew = m_nImpactCount;
			m_nImpactCount = m_nImpactCount + 1;
			m_arrImpactPoints.Set( iNew, vecLocal );
			m_arrImpactFactor.Set( iNew, 1.0f );
			m_arrImpactDmgType.Set( iNew, ( bitsDamageType & ( DMG_SHOCK | DMG_SONIC | DMG_ENERGYBEAM | DMG_PLASMA ) ) != 0 );
			m_arrImpactDmg.Set( iNew, info.GetDamage() );
		}
		else
		{
			DevMsg( "Impact Points Limit reached \n" );
		}
	}

	m_fColImpactDelta += info.GetDamage() / sk_nihi_vs_col_shift_impact_per_dmg.GetFloat();
	m_fColImpactDelta = Clamp( m_fColImpactDelta, 0.0f, sk_nihi_vs_col_shift_delta_max.GetFloat() );

	return 0;
}

//-----------------------------------------------------------------------------
void CNihilanth_Shield_Front::Spawn( void )
{
	static ConVarRef sk_nihi_vs_col_normal( "sk_nihi_vs_col_normal" );
	static ConVarRef sk_nihi_vs_col_prep_to_fire( "sk_nihi_vs_col_prep_to_fire" );

	PrecacheModel( NIHI_VORTEX_SHIELD_MODEL );
	Precache();
	UTIL_SetModel( this, NIHI_VORTEX_SHIELD_MODEL );

	SetMoveType( MOVETYPE_NONE );
	SetSolid( SOLID_VPHYSICS );
	SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );

	BaseClass::Spawn();

	PrecacheScriptSound( "npc.nihilanth.shield_hit" );

	m_takedamage = DAMAGE_YES;
	m_iHealth = INT_MAX;

	SetBlocksLOS( false );

	SetThink( &CNihilanth_Shield_Front::MahThink );
	SetNextThink( gpGlobals->curtime + 0.1f );

	const Vector &vecSize = CollisionProp()->OBBSize();
	m_fMyRadius = sqrt( vecSize.y * vecSize.y + vecSize.z * vecSize.z );

	color32 color;
	UTIL_StringToColor32( &color, sk_nihi_vs_col_normal.GetString() );
	m_tShieldColor.Set( color );
	UTIL_StringToColor32( &color, sk_nihi_vs_col_prep_to_fire.GetString() );
	m_tShieldColorFire.Set( color );

	UpdatePosAngles( false );
}

//-----------------------------------------------------------------------------
CPropNihilanthShield::CPropNihilanthShield()
{
	V_memset( &m_arrImpactPoints, 0, sizeof( m_arrImpactPoints ) );
	V_memset( &m_arrImpactFactor, 0, sizeof( m_arrImpactFactor ) );
	m_nImpactCount = 0;
	m_fHPFactorShield = 1.0f;
	m_fHealingBoost = 1.0f;
}

//-----------------------------------------------------------------------------
bool CPropNihilanthShield::BindToProtectedEntity( void )
{
	if ( m_szGaurdedEntityName != NULL_STRING )
	{
		CNPC_Nihilanth *pNihi = dynamic_cast<CNPC_Nihilanth *>( gEntList.FindEntityByName( NULL, m_szGaurdedEntityName ) );
		if ( pNihi )
		{
			m_pGuardedEntity = pNihi;
			m_pGuardedEntity->RegisterShield( this );
		}
		else
		{
			m_pGuardedEntity = NULL;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
void CPropNihilanthShield::UpdateMyHPFactor( void )
{
	m_fHPFactorShield = (float)m_iHealth / (float)GetMaxHealth();
}

//-----------------------------------------------------------------------------
int CPropNihilanthShield::OnTakeDamage( const CTakeDamageInfo &info )
{
	static ConVarRef sk_nihi_shield_impact_solid_angle_threshold( "sk_nihi_shield_impact_solid_angle_threshold" );
	static ConVarRef sk_nihi_shield_impact_factor_per_dmg( "sk_nihi_shield_impact_factor_per_dmg" );
	static ConVarRef sk_nihi_shield_impact_weakspot_dmg_scale( "sk_nihi_shield_impact_weakspot_dmg_scale" );

	CTakeDamageInfo newInfo = info;
	if ( m_pGuardedEntity )
	{
		newInfo.SetDamage( m_pGuardedEntity->OnShieldDamage( info ) );
	}

	Vector vecPos = newInfo.GetDamagePosition();
	Vector vecOrigin = GetAbsOrigin();
	Vector vecLocal = vecPos - vecOrigin;

	{
		matrix3x4_t matEntity = EntityToWorldTransform();
		VMatrix matInv;
		VMatrix matWorld( matEntity );
		if ( !MatrixInverseGeneral( matWorld, matInv ) )
		{
			Warning( "CPropNihilanthShield::OnTakeDamage - INVERSE MATRIX FAILED!!! \n" );
		}
		VectorTransform( vecPos.Base(), matInv.As3x4(), vecLocal.Base() );
	}
	Vector vecDir = vecLocal;
	VectorNormalize( vecDir );

	float flCosThreshold = cos( DEG2RAD( sk_nihi_shield_impact_solid_angle_threshold.GetFloat() ) );
	float flFactor;

	if ( m_nImpactCount > 0 )
	{
		int iBest = -1;
		float flBest = FLT_MAX;
		for ( int i = 0; i < m_nImpactCount; i++ )
		{
			float flDot = DotProduct( m_arrImpactPoints[i], vecDir );
			if ( flDot > flCosThreshold && ( flDot < flBest || iBest == -1 ) )
			{
				flBest = flDot;
				iBest = i;
			}
		}

		flFactor = Max( Min( newInfo.GetDamage() * sk_nihi_shield_impact_factor_per_dmg.GetFloat(), 1.32f ), 0.0f );

		if ( iBest != -1 )
		{
			float flDot = DotProduct( vecDir, m_arrImpactPoints[iBest] );
			float flWeakSpot;
			if ( flCosThreshold == 1.0f )
			{
				flWeakSpot = ( flDot >= 1.0f ) ? 0.0f : 1.0f;
			}
			else
			{
				flWeakSpot = 1.0f - clamp( ( flDot - 1.0f ) / ( flCosThreshold - 1.0f ), 0.0f, 1.0f );
			}

			flWeakSpot *= m_arrImpactFactor[iBest];
			newInfo.ScaleDamage( ( sk_nihi_shield_impact_weakspot_dmg_scale.GetFloat() - 0.1f ) * clamp( flWeakSpot, 0.0f, 1.0f ) + 1.1f );

			float flNewFactor = m_arrImpactFactor[iBest];
			if ( info.GetDamageType() & DMG_ENERGYBEAM )
			{
				flFactor *= 0.8f;
				flNewFactor = Max( Min( flNewFactor + flFactor, 1.32f ), 0.0f );
			}
			else
			{
				flNewFactor = Max( Min( flFactor + flNewFactor, 1.32f ), 0.0f );
			}
			m_arrImpactFactor.Set( iBest, flNewFactor );

			int nResult = BaseClass::OnTakeDamage( newInfo );
			UpdateMyHPFactor();
			return nResult;
		}
	}
	else
	{
		flFactor = Max( Min( newInfo.GetDamage() * sk_nihi_shield_impact_factor_per_dmg.GetFloat(), 1.32f ), 0.0f );
	}

	if ( m_nImpactCount < NIHI_SHIELD_MAX_IMPACTS )
	{
		m_arrImpactPoints.Set( m_nImpactCount, vecDir );
		m_arrImpactFactor.Set( m_nImpactCount, flFactor );
		m_nImpactCount = m_nImpactCount + 1;
	}

	int nResult = BaseClass::OnTakeDamage( newInfo );
	UpdateMyHPFactor();
	return nResult;
}

//-----------------------------------------------------------------------------
void CPropNihilanthShield::MahThink( void )
{
	static ConVarRef sk_nihi_shield_impact_recovery_rate( "sk_nihi_shield_impact_recovery_rate" );

	SetNextThink( gpGlobals->curtime + 0.1f );

	if ( m_nImpactCount == 0 )
		return;

	Vector arrPoints[NIHI_SHIELD_MAX_IMPACTS];
	float arrFactors[NIHI_SHIELD_MAX_IMPACTS];
	V_memset( arrPoints, 0, sizeof( arrPoints ) );
	V_memset( arrFactors, 0, sizeof( arrFactors ) );

	int nCount = m_nImpactCount;
	int nNewCount = 0;
	for ( int i = 0; i < nCount; i++ )
	{
		float flFactor = Max( Min( m_arrImpactFactor[i] - sk_nihi_shield_impact_recovery_rate.GetFloat() * ( 0.1f * m_fHealingBoost ), 1.32f ), 0.0f );
		if ( flFactor > 0.0f )
		{
			arrPoints[nNewCount] = m_arrImpactPoints[i];
			arrFactors[nNewCount] = flFactor;
			nNewCount++;
		}
	}

	if ( m_nImpactCount != nNewCount )
	{
		DevMsg( "ImpactPoints count changed from %d to %d \n", m_nImpactCount.Get(), nNewCount );
	}

	for ( int i = 0; i < nNewCount; i++ )
	{
		m_arrImpactPoints.Set( i, arrPoints[i] );
		m_arrImpactFactor.Set( i, arrFactors[i] );
	}

	m_nImpactCount = nNewCount;

	UpdateMyHPFactor();
}

//-----------------------------------------------------------------------------
CNihilanth_Shield_Front::CNihilanth_Shield_Front()
{
	m_pEnemy = NULL;
	m_fMyRadius = 1.0f;
	m_fGatheredDamage_fire = 0.0f;
	m_fGatheredDamage_shock = 0.0f;
	m_nImpactSequence = -1;
	m_nSpawnSequence = -1;
	m_nSpinStartSequence = -1;
	m_nSpinLoopSequence = -1;
	m_nCatchAttachment = -1;
	m_fColImpactDelta = 0.0f;
	m_fTimeToPrepToFire = 0.0f;
	m_tShieldColor.SetR( 255 );
	m_tShieldColor.SetG( 255 );
	m_tShieldColor.SetB( 255 );
	m_tShieldColor.SetA( 255 );
	m_tShieldColorFire.SetR( 255 );
	m_tShieldColorFire.SetG( 255 );
	m_tShieldColorFire.SetB( 255 );
	m_tShieldColorFire.SetA( 255 );
	m_bPrepToFire = false;
	m_fPrepToFireRadius = 0.0f;
	m_fTimeToDie[0] = 0.0f;
	m_fTimeToDie[1] = 0.0f;
	m_fTimeToDie[2] = 0.0f;
	m_fTimeToDie[3] = 0.0f;
	V_memset( &m_arrImpactPoints, 0, sizeof( m_arrImpactPoints ) );
	V_memset( &m_arrImpactFactor, 0, sizeof( m_arrImpactFactor ) );
	V_memset( &m_arrImpactDmgType, 0, sizeof( m_arrImpactDmgType ) );
	V_memset( &m_arrImpactDmg, 0, sizeof( m_arrImpactDmg ) );
	m_nImpactCount = 0;
}

//-----------------------------------------------------------------------------
void CNihilanth_Shield_Front::SetGauradedEntity( CNPC_Nihilanth *pEntity )
{
	m_pGaurdedEntity = pEntity;
}

//-----------------------------------------------------------------------------
bool CNihilanth_Shield_Front::CreateABall( bool bShock, float flDamage, Vector vecLocalPos )
{
	static ConVarRef sk_nihi_vs_dmgball_fire_dmg_scale( "sk_nihi_vs_dmgball_fire_dmg_scale" );
	static ConVarRef sk_nihi_vs_dmgball_shock_dmg_scale( "sk_nihi_vs_dmgball_shock_dmg_scale" );
	static ConVarRef sk_nihi_vs_dmgball_dmg_Scale_min( "sk_nihi_vs_dmgball_dmg_Scale_min" );
	static ConVarRef sk_nihi_vs_dmgball_dmg_Scale_max( "sk_nihi_vs_dmgball_dmg_Scale_max" );
	static ConVarRef sk_nihi_vs_dmgball_velocity_time( "sk_nihi_vs_dmgball_velocity_time" );
	static ConVarRef sk_nihi_vs_dmgball_prediction_time( "sk_nihi_vs_dmgball_prediction_time" );
	static ConVarRef sk_nihi_vs_ballz_pushforward_dist( "sk_nihi_vs_ballz_pushforward_dist" );
	static NihiBallzParams_t tempParams;

	Vector vecUp, vecForward, vecRight;
	GetVectors( &vecForward, &vecRight, &vecUp );

	float flDmgScale;
	if ( bShock )
	{
		tempParams.ballType = 4;
		flDmgScale = sk_nihi_vs_dmgball_shock_dmg_scale.GetFloat();
	}
	else
	{
		tempParams.ballType = 3;
		flDmgScale = sk_nihi_vs_dmgball_fire_dmg_scale.GetFloat();
	}
	tempParams.m_fScale = flDamage / flDmgScale;

	tempParams.m_fScale = Clamp( tempParams.m_fScale, sk_nihi_vs_dmgball_dmg_Scale_min.GetFloat(), sk_nihi_vs_dmgball_dmg_Scale_max.GetFloat() );
	tempParams.m_fActivationDelay = 2.0f;
	tempParams.m_pTarget = m_pEnemy;
	tempParams.m_fExplosionDmg = flDamage;
	tempParams.m_nActualExplosionType = 0;
	tempParams.m_fExplosionDelay = 1.5f;
	tempParams.m_fExplosionRadius = 0.0f;
	tempParams.m_bDamageOverTime = false;
	tempParams.m_fDOTDamage = 0.0f;
	tempParams.m_fDOTDamageRadius = 0.0f;
	tempParams.m_fPredictionTime = sk_nihi_vs_dmgball_prediction_time.GetFloat();
	tempParams.m_fVelocityTime = sk_nihi_vs_dmgball_velocity_time.GetFloat();
	tempParams.m_vecVelocity = -vecUp * 10.0f;

	Vector vecPos = vecLocalPos;
	Vector vecAttach;
	QAngle angAttach;
	if ( !GetAttachment( m_nCatchAttachment, vecAttach, angAttach ) )
	{
		Warning( "CNihilanth_Shield_Front::CreateABall Cant Fetch pos from Attachment - catch ID - %d", m_nCatchAttachment );
	}
	vecPos.x += sk_nihi_vs_ballz_pushforward_dist.GetFloat();

	CNihiBallz *pBall = CNihiBallz::Shoot( this, vecPos, tempParams );
	pBall->SetParent( this, m_nCatchAttachment );
	pBall->SetLocalOrigin( vecPos );
	m_listBallz.AddToTail( pBall );

	DevMsg( "Vortex Created a Ballz with Dmg - %f and Scale - %f \n", flDamage, tempParams.m_fScale );
	return true;
}

//-----------------------------------------------------------------------------
void CNihilanth_Shield_Front::UpdatePosAngles( bool bMove )
{
	static ConVarRef sk_nihi_vs_attach_offset_x( "sk_nihi_vs_attach_offset_x" );
	static ConVarRef sk_nihi_vs_attach_offset_z( "sk_nihi_vs_attach_offset_z" );
	static ConVarRef sk_nihi_vs_move_speed_x( "sk_nihi_vs_move_speed_x" );
	static ConVarRef sk_nihi_vs_move_speed_y( "sk_nihi_vs_move_speed_y" );

	if ( m_pEnemy )
	{
		QAngle angCurrent = GetAbsAngles();
		CBaseEntity *pCenter = m_pGaurdedEntity ? (CBaseEntity *)m_pGaurdedEntity : this;

		Vector vecToEnemy;
		VectorSubtract( m_pEnemy->GetAbsOrigin(), pCenter->GetAbsOrigin(), vecToEnemy );
		VectorNormalize( vecToEnemy );

		QAngle angFacing;
		Vector vecFacing = vec3_origin;
		if ( bMove )
		{
			Vector vecCurrent = vecFacing;
			AngleVectors( angCurrent, &vecCurrent );
			VectorNormalize( vecCurrent );

			vecFacing = vecToEnemy - vecCurrent;
			float flDist = vecFacing.Length();
			VectorNormalize( vecFacing );

			float flStep = sk_nihi_vs_move_speed_x.GetFloat();
			if ( flDist <= flStep )
			{
				flStep = flDist;
			}

			vecFacing = vecFacing * flStep + vecCurrent;
			vecFacing = vecFacing.Normalized();
			VectorAngles( vecFacing, angFacing );
		}
		else
		{
			VectorAngles( vecToEnemy, angFacing );
		}

		Vector vecOffset = vecFacing * sk_nihi_vs_attach_offset_x.GetFloat();
		Vector vecNewPos = pCenter->GetAbsOrigin() + Vector( 0, 0, sk_nihi_vs_attach_offset_z.GetFloat() ) + vecOffset;

		SetAbsOrigin( vecNewPos );
		SetAbsAngles( angFacing );
	}
}

//-----------------------------------------------------------------------------
bool CNihilanth_Shield_Front::ReleaseBallz( int nCount )
{
	static ConVarRef sk_nihi_vs_dmgball_release_delay( "sk_nihi_vs_dmgball_release_delay" );

	if ( nCount > m_listBallz.Count() )
	{
		nCount = m_listBallz.Count();
	}

	bool bReleased = false;
	int i;
	for ( i = 0; i < nCount; i++ )
	{
		m_listBallz[i]->SetParent( NULL );
		m_listBallz[i]->SetMoveType( MOVETYPE_FLY );
		m_listBallz[i]->ManualAwake( i * sk_nihi_vs_dmgball_release_delay.GetFloat() );
		bReleased = true;
	}

	m_listBallz.RemoveMultipleFromHead( i );
	return bReleased;
}

//-----------------------------------------------------------------------------
void CNihilanth_Shield_Front::MahThink( void )
{
	static ConVarRef sk_nihi_vs_col_normal( "sk_nihi_vs_col_normal" );
	static ConVarRef sk_nihi_vs_col_impact( "sk_nihi_vs_col_impact" );
	static ConVarRef sk_nihi_vs_col_prep_to_fire( "sk_nihi_vs_col_prep_to_fire" );
	static ConVarRef sk_nihi_vs_col_shift_speed( "sk_nihi_vs_col_shift_speed" );
	static ConVarRef sk_nihi_vs_col_shift_delta_max( "sk_nihi_vs_col_shift_delta_max" );
	static ConVarRef sk_nihi_vs_dmgball_spawn_spread_rad( "sk_nihi_vs_dmgball_spawn_spread_rad" );
	static ConVarRef sk_nihi_vs_attach_offset_x( "sk_nihi_vs_attach_offset_x" );
	static ConVarRef sk_nihi_vs_attach_offset_z( "sk_nihi_vs_attach_offset_z" );
	static ConVarRef sk_nihi_vs_move_speed_x( "sk_nihi_vs_move_speed_x" );
	static ConVarRef sk_nihi_vs_move_speed_y( "sk_nihi_vs_move_speed_y" );
	static ConVarRef sk_nihi_vs_impact_recovery_rate( "sk_nihi_vs_impact_recovery_rate" );

	SetNextThink( gpGlobals->curtime + 0.1f );

	if ( GetModel() )
	{
		m_flPlaybackRate = 1.0f;
		if ( !g_pGameRules->IsMultiplayer() )
		{
			StudioFrameAdvance();
			DispatchAnimEvents( this );
		}
	}

	switch ( m_tMyState )
	{
	case 0:
		if ( gpGlobals->curtime > m_fTimeToDie[0] )
		{
			int nCount = m_nImpactCount;
			for ( int i = 0; i < nCount; i++ )
			{
				CreateABall( m_arrImpactDmgType[i] == 1, m_arrImpactDmg[i], m_arrImpactPoints[i] );
			}

			m_tMyState = 1;
			m_fTimeToPrepToFire = m_fTimeToDie[1];
			m_fTimeToDie[1] += gpGlobals->curtime;

			color32 colNormal;
			UTIL_StringToColor32( &colNormal, sk_nihi_vs_col_normal.GetString() );
			m_tShieldColor.Set( colNormal );
			color32 colPrepToFire;
			UTIL_StringToColor32( &colPrepToFire, sk_nihi_vs_col_prep_to_fire.GetString() );
			m_tShieldColorFire.Set( colPrepToFire );

			m_fColImpactDelta = 0.0f;
			if ( !m_bPrepToFire )
				m_bPrepToFire.GetForModify() = true;
			m_fPrepToFireRadius = 0.0f;

			for ( int i = 0; i < m_listBallz.Count(); i++ )
			{
				m_listBallz[i]->m_fSuckSpeed = m_listBallz[i]->m_fMYLocalPosDist / m_fTimeToPrepToFire * 0.25f;
			}

			ResetSequence( m_nSpinLoopSequence );
			m_flPlaybackRate = 1.0f;
		}
		else
		{
			color32 colNormal, colImpact;
			UTIL_StringToColor32( &colNormal, sk_nihi_vs_col_normal.GetString() );
			UTIL_StringToColor32( &colImpact, sk_nihi_vs_col_impact.GetString() );

			m_fColImpactDelta -= sk_nihi_vs_col_shift_speed.GetFloat() * 0.1f;
			float flDelta = Max( Min( (float)m_fColImpactDelta, 1.0f ), 0.0f );

			m_tShieldColor.SetR( ( colImpact.r - colNormal.r ) * flDelta + colNormal.r );
			m_tShieldColor.SetG( ( colImpact.g - colNormal.g ) * flDelta + colNormal.g );
			m_tShieldColor.SetB( ( colImpact.b - colNormal.b ) * flDelta + colNormal.b );
			m_tShieldColor.SetA( ( colImpact.a - colNormal.a ) * flDelta + colNormal.a );

			int nCount = m_nImpactCount;
			if ( nCount > 0 )
			{
				Vector arrPoints[NIHI_SHIELD_MAX_IMPACTS];
				float arrFactors[NIHI_SHIELD_MAX_IMPACTS];
				float arrDmgs[NIHI_SHIELD_MAX_IMPACTS];
				int arrDmgTypes[NIHI_SHIELD_MAX_IMPACTS];
				memset( arrPoints, 0, sizeof( arrPoints ) );
				memset( arrFactors, 0, sizeof( arrFactors ) );
				memset( arrDmgTypes, 0, sizeof( arrDmgTypes ) );
				memset( arrDmgs, 0, sizeof( arrDmgs ) );

				int nNewCount = 0;
				for ( int i = 0; i < nCount; i++ )
				{
					float flFactor = Max( Min( m_arrImpactFactor[i] - sk_nihi_vs_impact_recovery_rate.GetFloat() * 0.1f, 1.32f ), 0.0f );
					if ( flFactor > 0.0f )
					{
						arrPoints[nNewCount] = m_arrImpactPoints[i];
						arrFactors[nNewCount] = flFactor;
						arrDmgTypes[nNewCount] = m_arrImpactDmgType[i];
						arrDmgs[nNewCount] = m_arrImpactDmg[i];
						nNewCount++;
					}
					else
					{
						CreateABall( m_arrImpactDmgType[i] == 1, m_arrImpactDmg[i], m_arrImpactPoints[i] );
					}
				}

				if ( m_nImpactCount != nNewCount )
				{
					DevMsg( "Vortex ImpactPoints count changed from %d to %d \n", m_nImpactCount.Get(), nNewCount );
				}

				for ( int i = 0; i < nNewCount; i++ )
				{
					m_arrImpactPoints.Set( i, arrPoints[i] );
					m_arrImpactFactor.Set( i, arrFactors[i] );
					m_arrImpactDmgType.Set( i, arrDmgTypes[i] );
					m_arrImpactDmg.Set( i, arrDmgs[i] );
				}

				m_nImpactCount = nNewCount;
			}
		}
		break;

	case 1:
		if ( gpGlobals->curtime > m_fTimeToDie[1] )
		{
			m_tMyState = 2;
			m_fTimeToFire = m_fTimeToDie[2];
			m_nBallzPerSec = (int)ceilf( ceil( m_listBallz.Count() / m_fTimeToFire ) * 0.1f );
			m_fTimeToDie[2] = m_fTimeToFire + gpGlobals->curtime;

			color32 color;
			UTIL_StringToColor32( &color, sk_nihi_vs_col_prep_to_fire.GetString() );
			m_tShieldColor.Set( color );

			m_fColImpactDelta = 0.0f;
			if ( !m_bPrepToFire )
				m_bPrepToFire.GetForModify() = true;
			m_fPrepToFireRadius = 0.0f;
		}
		else
		{
			float flTimeLeft = m_fTimeToDie[1] - gpGlobals->curtime;
			float flDelta = Max( Min( 1.0f - flTimeLeft / m_fTimeToPrepToFire, 1.0f ), 0.0f );
			m_fPrepToFireRadius = m_fMyRadius * flDelta * 0.25f;
			DevMsg( "VS Prep To Fire Delta - %f Rad - %f \n", flDelta, m_fPrepToFireRadius.Get() );
		}
		break;

	case 2:
		if ( gpGlobals->curtime > m_fTimeToDie[2] )
		{
			m_tMyState = 3;
			m_fTimeToDie[3] += gpGlobals->curtime;
			ReleaseBallz( 9000 );
		}
		else
		{
			ReleaseBallz( m_nBallzPerSec );
		}
		break;

	case 3:
		if ( gpGlobals->curtime > m_fTimeToDie[2] )
		{
			m_pGaurdedEntity->myParams.NotifyAttackInternal( NIHI_WT_VORTEXSHIELD, false );
			m_pGaurdedEntity->m_bVortexSpawned = false;
			UTIL_Remove( this );
			return;
		}
		break;
	}

	UpdatePosAngles( true );
}

//-----------------------------------------------------------------------------
bool CNihilanth_Shield_Front::UpdateBallz( void )
{
	return true;
}

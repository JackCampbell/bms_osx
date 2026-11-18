//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "bm_mp_coop_gamerules.h"
#include "bm_mp_teamplay_gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Stand-in for coop/director.h (bms-cb-ai); retail sizeof( CBlackMesaDirector ) is 0x11c.
class CBlackMesaDirector final
{
public:
	CBlackMesaDirector();
	virtual ~CBlackMesaDirector();

	virtual void	Init( void );
	virtual void	Shutdown( void );
	virtual void	OnRoundBegin( void );
	virtual void	OnRoundEnd( void );
	virtual void	Update( float flFrameTime );

	void			DebugDraw( void );

private:
	byte			m_Data[0x118];
};

extern ConVar friendlyfire;

REGISTER_GAMERULES_CLASS( CBM_MP_Coop_GameRules );

BEGIN_NETWORK_TABLE_NOBASE( CBM_MP_Coop_GameRules, DT_BM_MP_Coop_GameRules )
	SendPropDataTable( "baseclass", 0, &REFERENCE_SEND_TABLE( DT_BM_MP_GameRules ), SendProxy_DataTableToDataTable ),
END_NETWORK_TABLE()

IMPLEMENT_NETWORKCLASS_ALIASED( BM_MP_Coop_GameRulesProxy, DT_BM_MP_Coop_GameRulesProxy )

LINK_ENTITY_TO_CLASS( blackmesa_mp_coop_gamerules, CBM_MP_Coop_GameRulesProxy );

void *SendProxy_BM_MP_Coop_GameRules( const SendProp *pProp, const void *pStructBase, const void *pData, CSendProxyRecipients *pRecipients, int objectID )
{
	CBM_MP_Coop_GameRules *pRules = (CBM_MP_Coop_GameRules *)BlackMesaMPTeamplayGameRules();
	Assert( pRules );
	if ( pRecipients )
	{
		pRecipients->SetAllRecipients();
	}
	return pRules;
}

BEGIN_SEND_TABLE( CBM_MP_Coop_GameRulesProxy, DT_BM_MP_Coop_GameRulesProxy )
	SendPropDataTable( "blackmesa_mp_coop_gamerules_data", 0, &REFERENCE_SEND_TABLE( DT_BM_MP_Coop_GameRules ), SendProxy_BM_MP_Coop_GameRules ),
END_SEND_TABLE()

int CBM_MP_Coop_GameRules::PlayerRelationship( CBaseEntity *pPlayer, CBaseEntity *pTarget )
{
	if ( pPlayer && pTarget )
	{
		if ( pPlayer->IsPlayer() && pTarget->IsPlayer() )
			return GR_TEAMMATE;

		return GR_ENEMY;
	}

	return BaseClass::PlayerRelationship( pPlayer, pTarget );
}

bool CBM_MP_Coop_GameRules::FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker, const CTakeDamageInfo &info )
{
	if ( pAttacker && CBM_MP_Coop_GameRules::PlayerRelationship( pPlayer, pAttacker ) == GR_TEAMMATE && !info.IsForceFriendlyFire() )
	{
		// my teammate hit me.
		if ( ( friendlyfire.GetInt() == 0 ) && ( pAttacker != pPlayer ) )
		{
			// friendly fire is off, and this hit came from someone other than myself, then don't get hurt
			return false;
		}
	}

	return BaseClass::FPlayerCanTakeDamage( pPlayer, pAttacker, info );
}

CBM_MP_Coop_GameRules::CBM_MP_Coop_GameRules()
{
	m_pDirector = new CBlackMesaDirector;
	m_pDirector->Init();
}

CBM_MP_Coop_GameRules::~CBM_MP_Coop_GameRules()
{
	m_pDirector->Shutdown();
	delete m_pDirector;
	m_pDirector = NULL;
}

void CBM_MP_Coop_GameRules::CreateStandardEntities( void )
{
	BaseClass::CreateStandardEntities();

	CBaseEntity::Create( "director_resource", vec3_origin, vec3_angle );
}

void CBM_MP_Coop_GameRules::Think( void )
{
	BaseClass::Think();

	if ( GetCurrentState() == BM_MP_STATE_ROUND )
	{
		m_pDirector->Update( gpGlobals->frametime );
	}

	m_pDirector->DebugDraw();
}

void CBM_MP_Coop_GameRules::OnStateEnter( EBM_MP_GameRulesStates state )
{
	if ( state == BM_MP_STATE_ROUND )
	{
		m_pDirector->OnRoundBegin();
	}
}

void CBM_MP_Coop_GameRules::OnStateLeave( EBM_MP_GameRulesStates state )
{
	if ( state == BM_MP_STATE_ROUND )
	{
		m_pDirector->OnRoundEnd();
	}
}

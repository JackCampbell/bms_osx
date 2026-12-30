//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: A dead HEV-suited scientist ragdoll whose suit still pings and
//			hands its battery to the player who touches it.
//
//=============================================================================//

#include "cbase.h"
#include "prop_breakable_ragdoll.h"
#include "bms_player.h"
#include "Sprite.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_dead_hev_battery_value( "sk_dead_hev_battery_value", "25", 0 );	// armor given once; not in skill.cfg

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CMiscDeadHEV : public CPropBreakableRagdoll
{
public:
	DECLARE_CLASS( CMiscDeadHEV, CPropBreakableRagdoll );
	DECLARE_DATADESC();

	CMiscDeadHEV();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	InitRagdoll( const Vector &forceVector, int forceBone, const Vector &forcePos, matrix3x4_t *pPrevBones, matrix3x4_t *pBoneToWorld, float dt, int collisionGroup, bool activateRagdoll, bool bWakeRagdoll = true );
	virtual void	StopLoopingSounds( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );

	void			DeferredInitializationThink( void );
	void			TouchHEV( CBaseEntity *pOther );

	void			ShutdownHEV( void );

private:
	CHandle< CSprite >	m_hLightSprite;
	color32				m_spriteColor;
	color32				m_lightColor;
	int					m_iLightRadius;
	string_t			m_iszAttachmentName;
};

BEGIN_DATADESC( CMiscDeadHEV )
	DEFINE_ENTITYFUNC( TouchHEV ),
	DEFINE_THINKFUNC( DeferredInitializationThink ),
	DEFINE_FIELD( m_hLightSprite, FIELD_EHANDLE ),
	DEFINE_KEYFIELD( m_spriteColor, FIELD_COLOR32, "spritecolor" ),
	// "lightcolor" does nothing, only the sprite is drawn. "lightradius" is the sprite's glow proxy size.
	DEFINE_KEYFIELD( m_lightColor, FIELD_COLOR32, "lightcolor" ),
	DEFINE_KEYFIELD( m_iLightRadius, FIELD_INTEGER, "lightradius" ),
	DEFINE_KEYFIELD( m_iszAttachmentName, FIELD_STRING, "attachmentname" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( misc_dead_hev, CMiscDeadHEV );

//-----------------------------------------------------------------------------
void CMiscDeadHEV::Spawn( void )
{
	BaseClass::Spawn();

	SetTouch( &CMiscDeadHEV::TouchHEV );
	SetThink( &CMiscDeadHEV::DeferredInitializationThink );
	SetNextThink( gpGlobals->curtime + 0.125f );
}

//-----------------------------------------------------------------------------
void CMiscDeadHEV::Precache( void )
{
	PrecacheScriptSound( "DeadHEV.PingLoop" );
	PrecacheScriptSound( "DeadHEV.Shutdown" );
	PrecacheScriptSound( "item.PickupBattery" );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CMiscDeadHEV::InitRagdoll( const Vector &forceVector, int forceBone, const Vector &forcePos, matrix3x4_t *pPrevBones, matrix3x4_t *pBoneToWorld, float dt, int collisionGroup, bool activateRagdoll, bool bWakeRagdoll )
{
	BaseClass::InitRagdoll( forceVector, forceBone, forcePos, pPrevBones, pBoneToWorld, dt, COLLISION_GROUP_PLAYER_MOVEMENT, activateRagdoll, bWakeRagdoll );
}

//-----------------------------------------------------------------------------
void CMiscDeadHEV::StopLoopingSounds( void )
{
	StopSound( "DeadHEV.PingLoop" );
}

//-----------------------------------------------------------------------------
void CMiscDeadHEV::Event_Killed( const CTakeDamageInfo &info )
{
	ShutdownHEV();

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
void CMiscDeadHEV::DeferredInitializationThink( void )
{
	m_hLightSprite = CSprite::SpriteCreate( "sprites/glow.vmt", GetLocalOrigin(), false );
	if ( m_hLightSprite )
	{
		int nAttachment = LookupAttachment( STRING( m_iszAttachmentName ) );
		if ( !nAttachment )
		{
			nAttachment = LookupAttachment( "light" );
		}

		m_hLightSprite->SetParent( this, nAttachment );
		m_hLightSprite->SetLocalOrigin( vec3_origin );
		m_hLightSprite->SetTransparency( kRenderGlow, m_spriteColor.r, m_spriteColor.g, m_spriteColor.b, m_spriteColor.a, kRenderFxFlickerFast );
		m_hLightSprite->SetGlowProxySize( m_iLightRadius );
		m_hLightSprite->SetScale( 0.25f );
		m_hLightSprite->SetThink( NULL );
		m_hLightSprite->SetNextThink( TICK_NEVER_THINK );
		m_hLightSprite->TurnOn();
	}

	EmitSound( "DeadHEV.PingLoop" );

	SetThink( NULL );
}

//-----------------------------------------------------------------------------
void CMiscDeadHEV::TouchHEV( CBaseEntity *pOther )
{
	CBlackMesaPlayer *pPlayer = dynamic_cast< CBlackMesaPlayer * >( pOther );
	if ( !pPlayer )
		return;

	if ( !pPlayer->ApplyBattery( MAX( sk_dead_hev_battery_value.GetFloat(), 0.0f ), false ) )
		return;

	IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
	if ( event )
	{
		CBasePlayer *pBasePlayer = ToBasePlayer( pOther );
		event->SetInt( "userid", pBasePlayer ? pBasePlayer->GetUserID() : 0 );
		event->SetInt( "itemid", 23 );
		event->SetInt( "weaponid", -1 );
		gameeventmanager->FireEvent( event );
	}

	ShutdownHEV();

	pPlayer->EmitSound( "item.PickupBattery" );

	SetCollisionGroup( COLLISION_GROUP_DEBRIS );
	SetTouch( NULL );
}

//-----------------------------------------------------------------------------
CMiscDeadHEV::CMiscDeadHEV()
{
}

//-----------------------------------------------------------------------------
void CMiscDeadHEV::ShutdownHEV( void )
{
	if ( m_hLightSprite )
	{
		m_hLightSprite->Remove();
	}

	StopLoopingSounds();
	EmitSound( "DeadHEV.Shutdown" );
}

// Retail layout (server_srv.so 26713286: constructor, DeferredInitializationThink)
class CMiscDeadHEVLayoutCheck
{
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	static_assert( sizeof( CMiscDeadHEV ) == 0xc70, "" );
#endif
};

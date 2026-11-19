//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: A fast visible bullet (crossbow tracer), adapted from HL2's
//			sniper bullet.
//
//=============================================================================//

#ifndef BMS_TRACERBULLET_H
#define BMS_TRACERBULLET_H
#ifdef _WIN32
#pragma once
#endif

class CTracerBullet : public CBaseEntity
{
public:
	DECLARE_CLASS( CTracerBullet, CBaseEntity );
	DECLARE_DATADESC();

	CTracerBullet() : m_flLastThink( 0 ), m_SoundTime( 1e9 ), m_AmmoType( -1 ), m_PenetratedAmmoType( 0 ),
		m_Speed( 0 ), m_flDamage( 0 ), m_fActive( false ), m_iImpacts( 0 ), m_pBolt( NULL )
	{
	}

	virtual void Spawn( void );
	virtual void Precache( void );

	bool IsActive( void ) { return m_fActive; }

	bool Start( const Vector &vecOrigin, const Vector &vecTarget, CBaseEntity *pOwner, float flSpeed, float flDamage );
	void Stop( void );

	void BulletThink( void );

	Vector		m_vecDir;

	Vector		m_vecStart;
	Vector		m_vecEnd;

	float		m_flLastThink;
	float		m_SoundTime;
	int			m_AmmoType;
	int			m_PenetratedAmmoType;
	float		m_Speed;
	float		m_flDamage;

private:
	bool		m_fActive;
	int			m_iImpacts;

	CBaseEntity	*m_pBolt;
};

#endif // BMS_TRACERBULLET_H

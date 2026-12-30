//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Gonarch mortars and spit waves (bmortar, bspitwave)
//
//=============================================================================//

#ifndef NPC_GONARCMORTAR_H
#define NPC_GONARCMORTAR_H
#ifdef _WIN32
#pragma once
#endif

#include "baseanimating.h"

class CNewLightPoint;
class CSprite;

enum
{
	MORTAR_TYPE_INSTANT = 0,	// explodes on touch
	MORTAR_TYPE_DELAYED,		// sticks, explodes after m_flExplodeDelay
	MORTAR_TYPE_ACID,			// acid pool, damages over time
};

// Passed by value to CBMortar::Shoot, sizeof 0x20
struct MortarParams_t
{
	int		m_nType;
	bool	m_bPredict;
	float	m_flDamage;
	float	m_flRadius;
	float	m_flScale;
	float	m_flDmgTime;
	float	m_flExplodeDelay;
	float	m_flPredictionTime;
};

class CBMortar : public CBaseAnimating
{
public:
	DECLARE_CLASS( CBMortar, CBaseAnimating );
	DECLARE_DATADESC();

	CBMortar();
	virtual ~CBMortar() {}

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual int OnTakeDamage( CTakeDamageInfo const& a0 );
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void Touch( CBaseEntity* a0 );
	void Animate();
	void Explode_DelayedExplosion( bool bRemove );
	void Explode_ACID();
	void Explode_InstaDeath( CBaseEntity *pOther );

	static CBMortar *Shoot( CBaseEntity *pOwner, Vector vecStart, Vector vecVelocity, MortarParams_t params );

private:
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad_lead[1192 - sizeof( CBaseAnimating )];
#endif
	float	m_flDmgTime;		// 0x4a8
	float	m_flMagnitude;		// 0x4ac
	float	m_flRadius;			// 0x4b0
	int		m_nType;			// 0x4b4
	float	m_flExplodeDelay;	// 0x4b8
	float	m_flExplodeTime;	// 0x4bc
	float	m_flDamage;			// 0x4c0, acid damage per second
	float	m_flBaseRadius;		// 0x4c4, acid radius; the light reaches 250 further
	bool	m_bTouched;			// 0x4c8
	bool	m_bExploded;		// 0x4c9
	int		m_nMortarID;		// 0x4cc
	CHandle<CNewLightPoint>	m_hLight;	// 0x4d0
	// sizeof 1236 (0x4d4)
};

class CBSpitWave : public CBaseAnimating
{
public:
	DECLARE_CLASS( CBSpitWave, CBaseAnimating );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void Touch( CBaseEntity* a0 );
	void Animate();

	static CBSpitWave *Shoot( CBaseEntity *pOwner, Vector vecStart, Vector vecVelocity, float flDamage, float flRadius );

private:
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad_lead[1192 - sizeof( CBaseAnimating )];
#endif
	float	m_flDmgTime;	// 0x4a8
	float	m_flDamage;	// 0x4ac
	float	m_flRadius;	// 0x4b0
	int	m_maxFrame;	// 0x4b4
	int	m_iFrame;	// 0x4b8
	CSprite *	pSprite;	// 0x4bc
	// sizeof 1216 (0x4c0)
};

class CGonMortarArea : public CBaseEntity
{
public:
	DECLARE_CLASS( CGonMortarArea, CBaseEntity );
	DECLARE_DATADESC();

	CGonMortarArea();
	virtual ~CGonMortarArea() {}

	virtual void Spawn() {}

private:
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad_lead[872 - sizeof( CBaseEntity )];
#endif
	float	m_fSizeX;	// 0x368
	// sizeof 876 (0x36c)
};

Vector VecCheckSplatToss( CBaseEntity *pEnt, const Vector &vecSpot1, Vector vecSpot2, float maxHeight );
Vector VecCheckSplatToss2( CBaseEntity *pEnt, const Vector &vecSpot1, Vector vecSpot2, float flHeight, float flTime );
Vector VecCheckSplatTossWave( CBaseEntity *pEnt, const Vector &vecSpot1, Vector vecSpot2, float maxHeight );
void MortarSpray( const Vector &position, const Vector &direction, int spriteModel, int count, float flUnused );

bool CalculateRandomPointsInSphereFractal3( float flRadius, float flRandom, CUtlVector<Vector> &points );
bool CalculateRandomPointsInSphereFractal4( float flRadius, float flRandom, CUtlVector<Vector> &points );
bool CalculateRandomPointsInSphereFractal9( float flRadius1, float flRandom1, float flRadius2, float flRandom2, CUtlVector<Vector> &points );
bool CalculateRandomPointsInSphereFractal12( float flRadius1, float flRandom1, float flRadius2, float flRandom2, CUtlVector<Vector> &points );
bool CalculateRandomPointsInSphereFractal16( float flRadius1, float flRandom1, float flRadius2, float flRandom2, CUtlVector<Vector> &points );

extern int gSpitSprite2;
extern int gSpitDebrisSprite2;

#endif // NPC_GONARCMORTAR_H

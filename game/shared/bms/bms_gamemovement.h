//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa player movement (long jump, double jump, air boost)
//
//=============================================================================//

#ifndef BMS_GAMEMOVEMENT_H
#define BMS_GAMEMOVEMENT_H
#ifdef _WIN32
#pragma once
#endif

#include "hl_gamemovement.h"

class CBlackMesaGameMovement : public CHL2GameMovement
{
	typedef CHL2GameMovement BaseClass;
public:
	CBlackMesaGameMovement();
	virtual ~CBlackMesaGameMovement();

	virtual unsigned int PlayerSolidMask( bool brushOnly = false, CBasePlayer *testPlayer = NULL ) const;
	virtual void	DecayPunchAngle( void );
	virtual bool	CheckJumpButton( void );
	virtual bool	CheckWater( void );
	virtual void	CheckParameters( void );
	virtual void	ReduceTimers( void );
	virtual void	CheckFalling( void );
	virtual void	Duck( void );
	virtual void	HandleDuckingSpeedCrop( void );

	virtual void	WaterTransitionSound( bool bEnter );
	virtual void	PlayJumpSound( bool bLanding, float flVolume );
	virtual bool	DidWaterJump( void );
	virtual bool	DidAirBoostJump( float flGroundFactor, bool bDucked );
	virtual bool	DidDoubleJump( float flGroundFactor, bool bDucked );
	virtual bool	DidLongJump( float flGroundFactor, bool bDucked );
	virtual bool	DidNormalJump( float flGroundFactor, bool bDucked );

	float			CalcJumpSpeed( float flGroundFactor, float flHeight );
};

#endif // BMS_GAMEMOVEMENT_H

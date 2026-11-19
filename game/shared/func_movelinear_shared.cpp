//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Shared part of func_movelinear (water analog fluid controller)
//
//=============================================================================//

#include "cbase.h"
#ifdef CLIENT_DLL
#include "c_func_movelinear.h"
#else
#include "func_movelinear.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

void CFuncMoveLinear::SetupFluidController( void )
{
	IPhysicsObject *pPhysics = VPhysicsGetObject();
	if ( !pPhysics )
	{
		pPhysics = VPhysicsInitShadow( false, false );
	}

	fluidparams_t fluid;

	Assert( CollisionProp()->GetCollisionAngles() == vec3_angle );
	fluid.damping = 0.01f;
	fluid.surfacePlane[0] = 0;
	fluid.surfacePlane[1] = 0;
	fluid.surfacePlane[2] = 1;
	fluid.surfacePlane[3] = CollisionProp()->GetCollisionOrigin().z + CollisionProp()->OBBMaxs().z - 1;
	fluid.currentVelocity.Init(0,0,0);
	fluid.torqueFactor = 0.1f;
	fluid.viscosityFactor = 0.01f;
	fluid.pGameData = static_cast<void *>(this);

	//FIXME: Currently there's no way to specify that you want slime
	fluid.contents = CONTENTS_WATER;

	m_pFluidController = physenv->CreateFluidController( pPhysics, &fluid );
}

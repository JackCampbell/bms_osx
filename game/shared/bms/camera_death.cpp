//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Physics-driven camera the dead player's view follows: an invisible ball that rolls and falls from where
//			the player died. Made by CBlackMesaPlayer::DeathCamEntity (bms_player.cpp).
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "vphysics/object_hash.h"
#include "physics.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CCameraDeath C_CameraDeath
#endif

class CCameraDeath : public CBaseEntity
{
public:
	DECLARE_CLASS( CCameraDeath, CBaseEntity );
	DECLARE_NETWORKCLASS();

#ifndef CLIENT_DLL
	virtual void Spawn( void )
	{
		objectparams_t params = { NULL, 9.0f, 1.0f, 0.3f, 25.0f, 0.05f, "death_camera", this, 0.0f, 1.0f, true };

		// Radius 12 units, 9 kg. The high spin damping (25) keeps the view from tumbling.
		IPhysicsObject *pPhysics = physenv->CreateSphereObject( 12.0f, physprops->GetSurfaceIndex( "flesh" ), GetAbsOrigin(), GetAbsAngles(), &params, false );
		if ( pPhysics )
		{
			VPhysicsSetObject( pPhysics );
			SetSolid( SOLID_VPHYSICS );
			SetMoveType( MOVETYPE_VPHYSICS );
			pPhysics->Wake();
		}
		else
		{
			Vector mins, maxs; maxs.z = 12; maxs.y = 12; maxs.x = 12; mins.x = -12; mins.y = -12; mins.z = -12; SetCollisionBounds( mins, maxs );
			SetSolid( SOLID_BBOX );
			SetMoveType( MOVETYPE_FLYGRAVITY );
		}

		SetCollisionGroup( COLLISION_GROUP_DEBRIS );
		SetSolidFlags( FSOLID_NOT_STANDABLE );
		AddEffects( EF_NODRAW | EF_NOSHADOW );
	}

	virtual int UpdateTransmitState( void )
	{
		return SetTransmitState( FL_EDICT_ALWAYS );
	}
#endif
};

IMPLEMENT_NETWORKCLASS_ALIASED( CameraDeath, DT_CameraDeath )

BEGIN_NETWORK_TABLE( CCameraDeath, DT_CameraDeath )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( camera_death, CCameraDeath );

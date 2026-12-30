//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: env_laser with a configurable impact decal. Set "decalname": the usual BigShot is not the default
//			here, an empty name is.
//
//=============================================================================//

#include "cbase.h"
#include "EnvLaser.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CEnv_Laser : public CEnvLaser
{
public:
	DECLARE_CLASS( CEnv_Laser, CEnvLaser );
	DECLARE_DATADESC();

	virtual const char *GetDecalName( void );

private:
	string_t m_iszDecal;
};

BEGIN_DATADESC( CEnv_Laser )
	DEFINE_KEYFIELD( m_iszDecal, FIELD_STRING, "decalname" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_laser, CEnv_Laser );

const char *CEnv_Laser::GetDecalName( void )
{
	return STRING( m_iszDecal );
}

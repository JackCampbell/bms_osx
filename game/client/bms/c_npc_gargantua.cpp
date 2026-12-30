//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gargantua (eye light)
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "clienteffectprecachesystem.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CLIENTEFFECT_REGISTER_BEGIN( PrecacheGargantuaFX )
CLIENTEFFECT_MATERIAL( "particle/particle_glow_04_additive" )
CLIENTEFFECT_REGISTER_END()

// Read once when the gargantua appears, so changes show only on the next one. skill.cfg sets them all.
ConVar cl_garg_eyeL_light_on( "cl_garg_eyeL_light_on", "1", FCVAR_CLIENTDLL, "" );
ConVar cl_garg_eyeL_light_col_R( "cl_garg_eyeL_light_col_R", "245", FCVAR_CLIENTDLL, "" );
ConVar cl_garg_eyeL_light_col_G( "cl_garg_eyeL_light_col_G", "128", FCVAR_CLIENTDLL, "" );
ConVar cl_garg_eyeL_light_col_B( "cl_garg_eyeL_light_col_B", "0", FCVAR_CLIENTDLL, "" );
ConVar cl_garg_eyeL_light_intensity( "cl_garg_eyeL_light_intensity", "4000", FCVAR_CLIENTDLL, "" );	// 100 shipped (skill.cfg)
ConVar cl_garg_eyeL_light_range( "cl_garg_eyeL_light_range", "1024", FCVAR_CLIENTDLL, "" );	// 100 units shipped

class C_NPC_Gargantua : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Gargantua, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	C_NPC_Gargantua();
	virtual ~C_NPC_Gargantua();

	virtual void Spawn( void );
	virtual int DrawModel( int flags );

private:
	CMaterialReference m_EyeMaterial;					// Never loaded or drawn
	newCodeLight_Point_t *m_pEyeLight;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Gargantua, DT_NPC_Gargantua, CNPC_Gargantua )
END_RECV_TABLE()

C_NPC_Gargantua::C_NPC_Gargantua()
{
	m_pEyeLight = NULL;
}

C_NPC_Gargantua::~C_NPC_Gargantua()
{
	m_EyeMaterial.Shutdown();

	if ( m_pEyeLight )
	{
		g_NewRenderer.RemoveCodeLight( m_pEyeLight );
		g_NewRenderer.FreeCodePointLight( m_pEyeLight );
		m_pEyeLight = NULL;
	}
}

int C_NPC_Gargantua::DrawModel( int flags )
{
	if ( !BaseClass::DrawModel( flags ) )
		return 0;

	if ( IsAlive() && IsBoneAccessAllowed() && m_pEyeLight )
	{
		Vector vecEye;
		QAngle angEye;
		GetAttachment( LookupAttachment( "eyes" ), vecEye, angEye );
		SetCodeLightOrigin( m_pEyeLight, vecEye );
	}

	return 0;
}

void C_NPC_Gargantua::Spawn( void )
{
	BaseClass::Spawn();

	if ( !cl_garg_eyeL_light_on.GetBool() )
		return;

	newCodeLight_Point_t *pLight = g_NewRenderer.CreateCodePointLight( 1 );
	if ( !pLight )
		return;

	m_pEyeLight = pLight;
	pLight->m_bActive = true;
	pLight->m_nUnknown34[1] = 2;
	CodeLightSetOrigin( pLight, GetAbsOrigin() );
	pLight->m_vecColor.x = GammaToLinearFullRange( cl_garg_eyeL_light_col_R.GetFloat() / 255.0f );
	pLight->m_vecColor.y = GammaToLinearFullRange( cl_garg_eyeL_light_col_G.GetFloat() / 255.0f );
	pLight->m_vecColor.z = GammaToLinearFullRange( cl_garg_eyeL_light_col_B.GetFloat() / 255.0f );
	// Despite its name this member is the brightness; m_flRange is the distance
	pLight->m_flMaxDist = cl_garg_eyeL_light_intensity.GetFloat();
	pLight->m_flRange = cl_garg_eyeL_light_range.GetFloat();
	CodeLightStyle( pLight ) = 0;
	pLight->m_nQualityLevel = 2;
	g_NewRenderer.AddCodeLight( pLight );
}

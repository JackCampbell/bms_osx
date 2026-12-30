//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Interloper barrel, a physics prop with a light of its own (c_prop_xen_int_barrel.cpp on the client).
//			"PodLightColor" has to be set: without it the light is black and nothing shows.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CXenIntBarrel : public CPhysicsProp
{
public:
	DECLARE_CLASS( CXenIntBarrel, CPhysicsProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CXenIntBarrel();

	virtual void Spawn();
	virtual bool KeyValue( const char *szKeyName, const char *szValue );
	virtual void OnRestore();
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void UpdateOnRemove();

	void InputForceInvisON( inputdata_t &inputdata );
	void InputForceInvisOFF( inputdata_t &inputdata );
	void InputSetPodLightColor( inputdata_t &inputdata );

	CNetworkVar( bool, m_bEnablePodLight );
	CNetworkVar( bool, m_bEnableShadows );
	CNetworkVar( color32, m_PodLightColor32 );
};

LINK_ENTITY_TO_CLASS( prop_xen_int_barrel, CXenIntBarrel );

IMPLEMENT_SERVERCLASS_ST( CXenIntBarrel, DT_XenIntBarrel )
	SendPropBool( SENDINFO( m_bEnablePodLight ) ),
	SendPropBool( SENDINFO( m_bEnableShadows ) ),
	SendPropInt( SENDINFO( m_PodLightColor32 ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CXenIntBarrel )
	DEFINE_KEYFIELD( m_bEnablePodLight, FIELD_BOOLEAN, "EnablePodLight" ),
	DEFINE_KEYFIELD( m_bEnableShadows, FIELD_BOOLEAN, "EnablePodShadows" ),
	DEFINE_KEYFIELD( m_PodLightColor32, FIELD_COLOR32, "PodLightColor" ),
	// The word "Input" really is part of these names, in Hammer and with ent_fire.
	DEFINE_INPUTFUNC( FIELD_VOID, "InputForceInvisON", InputForceInvisON ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputForceInvisOFF", InputForceInvisOFF ),
	DEFINE_INPUTFUNC( FIELD_COLOR32, "InputSetPodLightColor", InputSetPodLightColor ),
END_DATADESC()

CXenIntBarrel::CXenIntBarrel()
{
	if ( GetModelName() == NULL_STRING )
	{
		SetModelName( AllocPooledString( "models/props_xen/interloper/int_barrel.mdl" ) );
	}

	if ( g_pGameRules->IsMultiplayer() )
	{
		UseClientSideAnimation();
	}

	m_bEnablePodLight = true;
	m_bEnableShadows = false;
}

void CXenIntBarrel::Spawn()
{
	BaseClass::Spawn();

	if ( IsMarkedForDeletion() )
		return;

	RemoveFlag( FL_STATICPROP );
}

bool CXenIntBarrel::KeyValue( const char *szKeyName, const char *szValue )
{
	bool bRet = BaseClass::KeyValue( szKeyName, szValue );

	if ( !szKeyName )
		return bRet;

	if ( FStrEq( szKeyName, "EnablePodLight" ) )
	{
		NetworkStateChanged( &m_bEnablePodLight );
	}

	if ( FStrEq( szKeyName, "EnablePodShadows" ) )
	{
		NetworkStateChanged( &m_bEnableShadows );
	}

	if ( FStrEq( szKeyName, "PodLightColor" ) )
	{
		NetworkStateChanged( &m_PodLightColor32 );
	}

	return bRet;
}

void CXenIntBarrel::OnRestore()
{
	BaseClass::OnRestore();
}

void CXenIntBarrel::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );
}

void CXenIntBarrel::UpdateOnRemove()
{
	BaseClass::UpdateOnRemove();
}

void CXenIntBarrel::InputForceInvisON( inputdata_t &inputdata )
{
	AddEffects( EF_NODRAW | EF_NOSHADOW | EF_NORECEIVESHADOW );
}

void CXenIntBarrel::InputForceInvisOFF( inputdata_t &inputdata )
{
	RemoveEffects( EF_NODRAW | EF_NOSHADOW | EF_NORECEIVESHADOW );
}

void CXenIntBarrel::InputSetPodLightColor( inputdata_t &inputdata )
{
	color32 clr = inputdata.value.Color32();
	clr.a = 255;
	m_PodLightColor32.Set( clr );
}

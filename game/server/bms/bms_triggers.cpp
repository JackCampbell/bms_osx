//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: HL2 triggers kept for Black Mesa maps (trigger_weapon_strip,
//			trigger_physics_trap).
//
//=============================================================================//

#include "cbase.h"
#include "triggers.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Weapon-strip trigger. "KillWeapons" 0: drops all weapons, and none can be picked up while inside.
// "KillWeapons" 1: deletes the weapons, but new ones can be picked up while inside.
//-----------------------------------------------------------------------------
class CTriggerWeaponStrip : public CTriggerMultiple
{
	DECLARE_CLASS( CTriggerWeaponStrip, CTriggerMultiple );
	DECLARE_DATADESC();

public:
	//-----------------------------------------------------------------------------
	// Drops all weapons, marks the character as not being able to pick up weapons
	//-----------------------------------------------------------------------------
	void StartTouch( CBaseEntity *pOther )
	{
		BaseClass::StartTouch( pOther );

		if ( PassesTriggerFilters( pOther ) == false )
			return;

		CBaseCombatCharacter *pCharacter = pOther->MyCombatCharacterPointer();

		// Crashes if the spawnflags let in something that isn't a character, such as a physics object.
		if ( m_bKillWeapons )
		{
			for ( int i = 0 ; i < pCharacter->WeaponCount(); ++i )
			{
				CBaseCombatWeapon *pWeapon = pCharacter->GetWeapon( i );
				if ( !pWeapon )
					continue;

				pCharacter->Weapon_Drop( pWeapon );
				UTIL_Remove( pWeapon );
			}
			return;
		}

		// Strip the player of his weapons
		if ( pCharacter && pCharacter->IsAllowedToPickupWeapons() )
		{
			pCharacter->Weapon_DropAll( true );
			pCharacter->SetPreventWeaponPickup( true );
		}
	}

	//-----------------------------------------------------------------------------
	// Purpose: Called when an entity stops touching us.
	//-----------------------------------------------------------------------------
	void EndTouch( CBaseEntity *pOther )
	{
		if ( IsTouching( pOther ) )
		{
			CBaseCombatCharacter *pCharacter = pOther->MyCombatCharacterPointer();
			if ( pCharacter )
			{
				pCharacter->SetPreventWeaponPickup( false );
			}
		}

		BaseClass::EndTouch( pOther );
	}

private:
	bool m_bKillWeapons;
};

LINK_ENTITY_TO_CLASS( trigger_weapon_strip, CTriggerWeaponStrip );

BEGIN_DATADESC( CTriggerWeaponStrip )
	DEFINE_KEYFIELD( m_bKillWeapons,	FIELD_BOOLEAN, "KillWeapons" ),
END_DATADESC()

//-----------------------------------------------------------------------------
// Dissolves whatever model touches it, players and NPCs too if the spawnflags let them in
//-----------------------------------------------------------------------------
class CTriggerPhysicsTrap : public CTriggerMultiple
{
	DECLARE_CLASS( CTriggerPhysicsTrap, CTriggerMultiple );
	DECLARE_DATADESC();

public:
	void Touch( CBaseEntity *pOther )
	{
		if ( !PassesTriggerFilters( pOther ) )
			return;

		CBaseAnimating *pAnim = pOther->GetBaseAnimating();
		if ( !pAnim )
			return;

		pAnim->Dissolve( NULL, gpGlobals->curtime, false, m_nDissolveType );
	}

private:
	void InputEnable( inputdata_t &inputdata )
	{
		if ( m_bDisabled )
		{
			Enable();
		}
	}

	void InputDisable( inputdata_t &inputdata )
	{
		if ( !m_bDisabled )
		{
			Disable();
		}
	}

	void InputToggle( inputdata_t &inputdata )
	{
		if ( m_bDisabled )
		{
			InputEnable( inputdata );
		}
		else
		{
			InputDisable( inputdata );
		}
	}

	int m_nDissolveType;
};

LINK_ENTITY_TO_CLASS( trigger_physics_trap, CTriggerPhysicsTrap );

BEGIN_DATADESC( CTriggerPhysicsTrap )

	DEFINE_KEYFIELD( m_nDissolveType,	FIELD_INTEGER,	"dissolvetype" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Toggle", InputToggle ),

END_DATADESC()

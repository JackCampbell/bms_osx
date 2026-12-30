//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Armoured hitboxes. A hitbox whose hitgroup number has 0x1000 added in the model ($hbox group
//			4096 + the normal hitgroup) sparks and takes reduced damage from bullets, buckshot and melee.
//
//=============================================================================//

#include "cbase.h"
#include "bms_hitgroup_special.h"
#include "ammodef.h"
#include "IEffects.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Damage multiplier for a ricochet, applied before the normal hitgroup multiplier. 0.8 shipped (skill.cfg).
ConVar sk_npc_ricochet( "sk_npc_ricochet", "" );

// Called from TraceAttack of NPCs and server ragdolls. Also takes the 0x1000 bit off ptr->hitgroup, so the
// caller sees a normal hitgroup afterwards.
void DoHitBoxGroupSpecial( CBaseEntity *pEntity, CTakeDamageInfo *pInfo, const Vector &vecDir, CGameTrace *ptr )
{
	if ( !pInfo || !ptr || !pEntity || !( ptr->hitgroup & HITGROUP_SPECIAL_FLAG ) )
		return;

	ptr->hitgroup &= ~HITGROUP_SPECIAL_FLAG;

	if ( ( pInfo->GetDamageType() & DMG_BULLET ) || ( pInfo->GetDamageType() & DMG_BUCKSHOT ) || ( pInfo->GetDamageType() & DMG_CLUB ) )
	{
		g_pEffects->Ricochet( ptr->endpos, ptr->plane.normal );

		// The .357 makes the spark but keeps its full damage
		if ( pInfo->GetAmmoType() != GetAmmoDef()->Index( "357" ) )
		{
			Vector vecReflect;
			VectorMA( vecDir, -2.0f * DotProduct( vecDir, ptr->plane.normal ), ptr->plane.normal, vecReflect );

			Vector vecEnd = ptr->endpos + ( RandomVector( -0.2f, 0.2f ) + vecReflect ) * 8192.0f;

			trace_t tr;
			UTIL_TraceLine( ptr->endpos, vecEnd, MASK_SHOT, pEntity, COLLISION_GROUP_NONE, &tr );
			// Only a tracer: the bounced bullet can't hurt anything
			UTIL_Tracer( tr.startpos, tr.endpos, 0, TRACER_DONT_USE_ATTACHMENT, 3000.0f, true );

			pInfo->ScaleDamage( sk_npc_ricochet.GetFloat() );
		}
	}
}

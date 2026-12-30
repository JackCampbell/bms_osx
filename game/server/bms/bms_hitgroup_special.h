//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Ricochet off hitboxes flagged as special (armored) in the model.
//
//=============================================================================//

#ifndef BMS_HITGROUP_SPECIAL_H
#define BMS_HITGROUP_SPECIAL_H
#ifdef _WIN32
#pragma once
#endif

class CBaseEntity;
class CTakeDamageInfo;
class CGameTrace;

// Set in trace_t::hitgroup on top of the regular hitgroup, straight from the model's hitbox group number.
// Blood is skipped when it was set (CAI_BaseNPC::TraceAttack).
#define HITGROUP_SPECIAL_FLAG	0x1000

void DoHitBoxGroupSpecial( CBaseEntity *pEntity, CTakeDamageInfo *pInfo, const Vector &vecDir, CGameTrace *ptr );

#endif // BMS_HITGROUP_SPECIAL_H

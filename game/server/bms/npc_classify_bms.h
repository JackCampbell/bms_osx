//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa Class_T values used by the bms NPCs.
//
//=============================================================================//

#ifndef NPC_CLASSIFY_BMS_H
#define NPC_CLASSIFY_BMS_H
#ifdef _WIN32
#pragma once
#endif

// Retail Class_T has 27 entries (NUM_AI_CLASSES); the names are not recoverable.
// baseentity.h defines BMS_CLASS_T once it carries the Black Mesa enum.
#ifndef BMS_CLASS_T
const Class_T CLASS_MACHINE			= (Class_T)6;
const Class_T CLASS_HUMAN_MILITARY	= (Class_T)8;
const Class_T CLASS_ALIEN_MILITARY	= (Class_T)9;
const Class_T CLASS_ALIEN_MONSTER	= (Class_T)10;
const Class_T CLASS_INSECT			= (Class_T)14;
const Class_T CLASS_ALIEN_BIOWEAPON	= (Class_T)17;
const Class_T CLASS_ALIEN_CONTROLLER	= (Class_T)24;
const Class_T CLASS_NIHILANTH_PROP	= (Class_T)26;
#endif

#endif // NPC_CLASSIFY_BMS_H

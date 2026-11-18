//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef HL2_SHAREDDEFS_H
#define HL2_SHAREDDEFS_H

#ifdef _WIN32
#pragma once
#endif

#include "const.h"


//--------------------------------------------------------------------------
// Collision groups
//--------------------------------------------------------------------------

// Black Mesa's collision groups: values from retail SetCollisionGroup() callers;
// names not recovered from the binary are guesses from those callers.
enum
{
	BMSCOLLISION_GROUP_GONARCH = LAST_SHARED_COLLISION_GROUP,	// 20
	BMSCOLLISION_GROUP_21,
	BMSCOLLISION_GROUP_BABYCRAB,		// 22
	BMSCOLLISION_GROUP_NIHILANTH,		// 23: nihilanth, shields, portals, teleprops
	BMSCOLLISION_GROUP_EDITOR,			// 24: new lights, xog volumes
	BMSCOLLISION_GROUP_GRENADE,			// 25: grenades, snark nests
	BMSCOLLISION_GROUP_PROJECTILE,		// 26: projectiles, bolts, snarks, tow missiles
	BMSCOLLISION_GROUP_27,
	HL2COLLISION_GROUP_HEADCRAB,		// 28
	BMSCOLLISION_GROUP_DYNAMIC_PROP,	// 29
	BMSCOLLISION_GROUP_30,
	HL2COLLISION_GROUP_CROW,			// 31

	// HL2 groups still named by SDK code
	HL2COLLISION_GROUP_PLASMANODE,
	HL2COLLISION_GROUP_SPIT,
	HL2COLLISION_GROUP_HOMING_MISSILE,
	HL2COLLISION_GROUP_COMBINE_BALL,
	HL2COLLISION_GROUP_FIRST_NPC,
	HL2COLLISION_GROUP_HOUNDEYE,
	HL2COLLISION_GROUP_STRIDER,
	HL2COLLISION_GROUP_GUNSHIP,
	HL2COLLISION_GROUP_ANTLION,
	HL2COLLISION_GROUP_LAST_NPC,
	HL2COLLISION_GROUP_COMBINE_BALL_NPC,
};


//--------------
// HL2 SPECIFIC
//--------------
#define DMG_SNIPER			(DMG_LASTGENERICFLAG<<1)	// This is sniper damage
#define DMG_MISSILEDEFENSE	(DMG_LASTGENERICFLAG<<2)	// The only kind of damage missiles take. (special missile defense)



#endif // HL2_SHAREDDEFS_H

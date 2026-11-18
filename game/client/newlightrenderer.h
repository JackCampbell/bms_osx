//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's deferred light renderer (gbuffer lights and shadows).
//
//=============================================================================//

#ifndef NEWLIGHTRENDERER_H
#define NEWLIGHTRENDERER_H
#ifdef _WIN32
#pragma once
#endif

struct newLightPoint_t;
struct newLightSpot_t;

class CNewLightRenderer
{
public:
	void SetNerf4Ways( bool bEnable );
	void SetDisableGbufferOnSecondaryCams( bool bEnable );
	void SetDisableGbufferOnRefractions( bool bEnable );
	void SetDisableGbufferOnReflections( bool bEnable );

	void RemovePointLight( newLightPoint_t *pLight );
	void RemoveSpotLight( newLightSpot_t *pLight );
	void RemoveSpawnedLight( newLightPoint_t *pLight );
};

extern CNewLightRenderer g_NewLightRenderer;

#endif // NEWLIGHTRENDERER_H

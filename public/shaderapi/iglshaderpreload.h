//========= Copyright Valve Corporation, All rights reserved. ============//

#ifndef IGLSHADERPRELOAD_H
#define IGLSHADERPRELOAD_H
#pragma once

#define GL_SHADER_PRELOAD_INTERFACE_VERSION "GLShaderPreload005"

class IGLShaderPreload
{
public:
	virtual bool HasPendingShaderPreload() const = 0;

	// Call on the thread that owns the GL context. A zero budget drains the cache.
	virtual void PreloadShaderCache( double flBudgetSeconds ) = 0;

	// Call with the material system locked. Returns whether menu preloading uses a worker.
	virtual bool StopBackgroundShaderPreload() = 0;

	// A map finished loading (the end of its loading plaque). Metal builds the pipelines of the shader-pair list's rows
	// whose shaders the map loaded, and returns once they are built; GL has nothing to do.
	virtual void EndMapLoad() = 0;
};

#endif

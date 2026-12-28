# studiorender

Interfaces provided by `studiorender.dll` on Windows and `studiorender.so` on Linux. [Back to the index](README.md).

## IStudioRender

- **Version name:** `VStudioRender025`
- **Declared in:** [public/istudiorender.h](../../public/istudiorender.h#L278)
- **Provided by:** `CStudioRenderContext` in [studiorender/studiorendercontext.cpp](../../studiorender/studiorendercontext.cpp#L55)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | 5 | `const AppSystemInfo_t* GetDependencies()` | **Added for Black Mesa.** From `IAppSystem`. Returns all dependent libraries |
| 6 | 6 | `AppSystemTier_t GetTier()` | **Added for Black Mesa.** From `IAppSystem`. Returns the tier |
| 7 | 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | **Added for Black Mesa.** From `IAppSystem`. Reconnect to a particular interface |
| 8 | 8 | `void BeginFrame( void )` |  |
| 9 | 9 | `void EndFrame( void )` |  |
| 10 | 10 | `void Mat_Stub( IMaterialSystem *pMatSys )` | Used for the mat_stub console command. |
| 11 | 11 | `void UpdateConfig( const StudioRenderConfig_t& config )` | Updates the rendering configuration |
| 12 | 12 | `void GetCurrentConfig( StudioRenderConfig_t& config )` |  |
| 13 | 13 | `bool LoadModel( studiohdr_t *pStudioHdr, void *pVtxData, studiohwdata_t *pHardwareData )` | Load, unload model data |
| 14 | 14 | `void UnloadModel( studiohwdata_t *pHardwareData )` |  |
| 15 | 15 | `void RefreshStudioHdr( studiohdr_t* pStudioHdr, studiohwdata_t* pHardwareData )` | Refresh the studiohdr since it was lost... |
| 16 | 16 | `void SetEyeViewTarget( const studiohdr_t *pStudioHdr, int nBodyIndex, const Vector& worldPosition )` | This is needed to do eyeglint and calculate the correct texcoords for the eyes. |
| 17 | 17 | `int GetNumAmbientLightSamples()` | Methods related to lighting state NOTE: SetAmbientLightColors assumes that the arraysize is the same as returned from GetNumAmbientLightSamples |
| 18 | 18 | `const Vector *GetAmbientLightDirections()` |  |
| 19 | 20 | `void SetAmbientLightColors( const Vector4D *pAmbientOnlyColors )` |  |
| 20 | 19 | `void SetAmbientLightColors( const Vector *pAmbientOnlyColors )` |  |
| 21 | 21 | `void SetLocalLights( int numLights, const LightDesc_t *pLights )` |  |
| 22 | 22 | `void SetViewState( const Vector& viewOrigin, const Vector& viewRight, const Vector& viewUp, const Vector& viewPlaneNormal )` | Sets information about the camera location + orientation |
| 23 | 23 | `void LockFlexWeights( int nWeightCount, float **ppFlexWeights, float **ppFlexDelayedWeights = NULL )` | Allocates flex weights for use in rendering NOTE: Pass in a non-null second parameter to lock delayed flex weights |
| 24 | 24 | `void UnlockFlexWeights()` |  |
| 25 | 25 | `matrix3x4_t* LockBoneMatrices( int nBoneCount )` | Used to allocate bone matrices to be used to pass into DrawModel |
| 26 | 26 | `void UnlockBoneMatrices()` |  |
| 27 | 27 | `int GetNumLODs( const studiohwdata_t &hardwareData ) const` | LOD stuff |
| 28 | 28 | `float GetLODSwitchValue( const studiohwdata_t &hardwareData, int lod ) const` |  |
| 29 | 29 | `void SetLODSwitchValue( studiohwdata_t &hardwareData, int lod, float switchValue )` |  |
| 30 | 30 | `void SetColorModulation( float const* pColor )` | Sets the color/alpha modulation |
| 31 | 31 | `void SetAlphaModulation( float flAlpha )` |  |
| 32 | 32 | `void DrawModel( DrawModelResults_t *pResults, const DrawModelInfo_t& info, matrix3x4_t *pBoneToWorld, float *pFlexWeights, float *pFlexDelayedWeights, const Vector &modelOrigin, int flags = STUDIORENDER_DRAW_ENTIRE_MODEL )` | Draws the model |
| 33 | 33 | `void DrawModelStaticProp( const DrawModelInfo_t& drawInfo, const matrix3x4_t &modelToWorld, int flags = STUDIORENDER_DRAW_ENTIRE_MODEL )` | Methods related to static prop rendering |
| 34 | 34 | `void DrawStaticPropDecals( const DrawModelInfo_t &drawInfo, const matrix3x4_t &modelToWorld )` |  |
| 35 | 35 | `void DrawStaticPropShadows( const DrawModelInfo_t &drawInfo, const matrix3x4_t &modelToWorld, int flags )` |  |
| 36 | 36 | `void ForcedMaterialOverride( IMaterial *newMaterial, OverrideType_t nOverrideType = OVERRIDE_NORMAL )` | Causes a material to be used instead of the materials the model was compiled with |
| 37 | 37 | `StudioDecalHandle_t CreateDecalList( studiohwdata_t *pHardwareData )` | Create, destroy list of decals for a particular model |
| 38 | 38 | `void DestroyDecalList( StudioDecalHandle_t handle )` |  |
| 39 | 39 | `void AddDecal( StudioDecalHandle_t handle, studiohdr_t *pStudioHdr, matrix3x4_t *pBoneToWorld, const Ray_t & ray, const Vector& decalUp, IMaterial* pDecalMaterial, float radius, int body, bool noPokethru = false, int maxLODToDecal = ADDDECAL_TO_ALL_LODS )` | Add decals to a decal list by doing a planar projection along the ray The BoneToWorld matrices must be set before this is called |
| 40 | 40 | `void ComputeLighting( const Vector* pAmbient, int lightCount, LightDesc_t* pLights, const Vector& pt, const Vector& normal, Vector& lighting )` | Compute the lighting at a point and normal |
| 41 | 41 | `void ComputeLightingConstDirectional( const Vector* pAmbient, int lightCount, LightDesc_t* pLights, const Vector& pt, const Vector& normal, Vector& lighting, float flDirectionalAmount )` | Compute the lighting at a point, constant directional component is passed as flDirectionalAmount |
| 42 | 42 | `void AddShadow( IMaterial* pMaterial, void* pProxyData, FlashlightState_t *m_pFlashlightState = NULL, VMatrix *pWorldToTexture = NULL, ITexture *pFlashlightDepthTexture = NULL )` | Shadow state (affects the models as they are rendered) |
| 43 | 43 | `void ClearAllShadows()` |  |
| 44 | 44 | `int ComputeModelLod( studiohwdata_t* pHardwareData, float unitSphereSize, float *pMetric = NULL )` | Gets the model LOD; pass in the screen size in pixels of a sphere of radius 1 that has the same origin as the model to get the LOD out... |
| 45 | 45 | `void GetPerfStats( DrawModelResults_t *pResults, const DrawModelInfo_t &info, CUtlBuffer *pSpewBuf = NULL ) const` | Return a number that is usable for budgets, etc. Things that we care about: 1) effective triangle count (factors in batch sizes, state changes, etc) 2) texture memory usage Get Triangles returns the LOD used |
| 46 | 46 | `void GetTriangles( const DrawModelInfo_t& info, matrix3x4_t *pBoneToWorld, GetTriangles_Output_t &out )` |  |
| 47 | 47 | `int GetMaterialList( studiohdr_t *pStudioHdr, int count, IMaterial** ppMaterials )` | Returns materials used by a particular model |
| 48 | 48 | `int GetMaterialListFromBodyAndSkin( MDLHandle_t studio, int nSkin, int nBody, int nCountOutputMaterials, IMaterial** ppOutputMaterials )` |  |
| 49 | 49 | `void DrawModelArray( const DrawModelInfo_t &drawInfo, int arrayCount, model_array_instance_t *pInstanceData, int instanceStride, int flags = STUDIORENDER_DRAW_ENTIRE_MODEL )` | draw an array of models with the same state |
| 50 | 50 | `void GetMaterialOverride( IMaterial** ppOutForcedMaterial, OverrideType_t* pOutOverrideType )` |  |

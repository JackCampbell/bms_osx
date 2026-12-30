# shaderapidx9

Interfaces provided by `shaderapidx9.dll` on Windows and `shaderapidx9.so` on Linux. [Back to the index](README.md).

## IDebugTextureInfo

- **Version name:** `DebugTextureInfo001`
- **Declared in:** [public/materialsystem/idebugtextureinfo.h](../../public/materialsystem/idebugtextureinfo.h#L21)
- **Provided by:** `CShaderAPIDx8` in [materialsystem/shaderapidx9/shaderapidx8.cpp](../../materialsystem/shaderapidx9/shaderapidx8.cpp#L2020)

| # | Function | Notes |
|--:|---|---|
| 0 | `void EnableDebugTextureList( bool bEnable )` |  |
| 1 | `void EnableGetAllTextures( bool bEnable )` | If this is on, then it will return all textures that exist, not just the ones that were bound in the last frame. It is required to enable debug texture list to get this. |
| 2 | `KeyValues* GetDebugTextureList()` | Use this to get the results of the texture list. Do NOT release the KeyValues after using them. There will be a bunch of subkeys, each with these values: Name - the texture's filename Binds - how many times the texture was bound Format - ImageFormat of the texture Width - Width of the texture Height - Height of the texture It is required to enable debug texture list to get this. |
| 3 | `int GetTextureMemoryUsed( TextureMemoryType eTextureMemory )` | This returns how much memory was used. |
| 4 | `bool IsDebugTextureListFresh( int numFramesAllowed = 1 )` | Use this to determine if texture debug info was computed within last numFramesAllowed frames. |
| 5 | `bool SetDebugTextureRendering( bool bEnable )` | Enable debug texture rendering when texture binds should not count towards textures used during a frame. Returns the old state of debug texture rendering flag to use it for restoring the mode. |

## IMaterialSystemHardwareConfig

Material system configuration

- **Version name:** `MaterialSystemHardwareConfig012`
- **Declared in:** [public/materialsystem/imaterialsystemhardwareconfig.h](../../public/materialsystem/imaterialsystemhardwareconfig.h#L112)
- **Provided by:** `CHardwareConfig` in [materialsystem/shaderapidx9/hardwareconfig.cpp](../../materialsystem/shaderapidx9/hardwareconfig.cpp#L27)
- **Only in the SP SDK:** `GetTextureStageCount`

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool HasDestAlphaBuffer() const` |  |
| 1 | 1 | `bool HasStencilBuffer() const` |  |
| 2 | 2 | `int GetFrameBufferColorDepth() const` |  |
| 3 | 3 | `int GetSamplerCount() const` |  |
| 4 | 4 | `bool HasSetDeviceGammaRamp() const` |  |
| 5 | 5 | `bool SupportsCompressedTextures() const` |  |
| 6 | 6 | `VertexCompressionType_t SupportsCompressedVertices() const` |  |
| 7 | 7 | `bool SupportsNormalMapCompression() const` |  |
| 8 | 8 | `bool SupportsVertexAndPixelShaders() const` |  |
| 9 | 9 | `bool SupportsPixelShaders_1_4() const` |  |
| 10 | 10 | `bool SupportsStaticControlFlow() const` |  |
| 11 | 11 | `bool SupportsPixelShaders_2_0() const` |  |
| 12 | 12 | `bool SupportsVertexShaders_2_0() const` |  |
| 13 | 13 | `int MaximumAnisotropicLevel() const` | 0 means no anisotropic filtering |
| 14 | 14 | `int MaxTextureWidth() const` |  |
| 15 | 15 | `int MaxTextureHeight() const` |  |
| 16 | 16 | `int TextureMemorySize() const` |  |
| 17 | 17 | `bool SupportsOverbright() const` |  |
| 18 | 18 | `bool SupportsCubeMaps() const` |  |
| 19 | 19 | `bool SupportsMipmappedCubemaps() const` |  |
| 20 | 20 | `bool SupportsNonPow2Textures() const` |  |
| 21 | 21 | `int NumVertexShaderConstants() const` |  |
| 22 | 22 | `int NumPixelShaderConstants() const` |  |
| 23 | 23 | `int MaxNumLights() const` |  |
| 24 | 24 | `bool SupportsHardwareLighting() const` |  |
| 25 | 25 | `int MaxBlendMatrices() const` |  |
| 26 | 26 | `int MaxBlendMatrixIndices() const` |  |
| 27 | 27 | `int MaxTextureAspectRatio() const` |  |
| 28 | 28 | `int MaxVertexShaderBlendMatrices() const` |  |
| 29 | 29 | `int MaxUserClipPlanes() const` |  |
| 30 | 30 | `bool UseFastClipping() const` |  |
| 31 | 31 | `int GetDXSupportLevel() const` | This here should be the major item looked at when checking for compat from anywhere other than the material system shaders |
| 32 | 32 | `const char *GetShaderDLLName() const` |  |
| 33 | 33 | `bool ReadPixelsFromFrontBuffer() const` |  |
| 34 | 34 | `bool PreferDynamicTextures() const` | Are dx dynamic textures preferred? |
| 35 | 35 | `bool SupportsHDR() const` |  |
| 36 | 36 | `bool HasProjectedBumpEnv() const` |  |
| 37 | 37 | `bool SupportsSpheremapping() const` |  |
| 38 | 38 | `bool NeedsAAClamp() const` |  |
| 39 | 39 | `bool NeedsATICentroidHack() const` |  |
| 40 | 40 | `bool SupportsColorOnSecondStream() const` |  |
| 41 | 41 | `bool SupportsStaticPlusDynamicLighting() const` |  |
| 42 | 42 | `bool PreferReducedFillrate() const` | Does our card have a hard time with fillrate relative to other cards w/ the same dx level? |
| 43 | 43 | `int GetMaxDXSupportLevel() const` | This is the max dx support level supported by the card |
| 44 | 44 | `bool SpecifiesFogColorInLinearSpace() const` | Does the card specify fog color in linear space when sRGBWrites are enabled? |
| 45 | 45 | `bool SupportsSRGB() const` | Does the card support sRGB reads/writes? |
| 46 | 46 | `bool FakeSRGBWrite() const` |  |
| 47 | 47 | `bool CanDoSRGBReadFromRTs() const` |  |
| 48 | 48 | `bool SupportsGLMixedSizeTargets() const` |  |
| 49 | 49 | `bool IsAAEnabled() const` | Is antialiasing being used? |
| 50 | 50 | `int GetVertexTextureCount() const` | NOTE: Anything after this was added after shipping HL2. |
| 51 | 51 | `int GetMaxVertexTextureDimension() const` |  |
| 52 | 52 | `int MaxTextureDepth() const` |  |
| 53 | 53 | `HDRType_t GetHDRType() const` |  |
| 54 | 54 | `HDRType_t GetHardwareHDRType() const` |  |
| 55 | 55 | `bool SupportsPixelShaders_2_b() const` |  |
| 56 | 56 | `bool SupportsStreamOffset() const` |  |
| 57 | 57 | `int StencilBufferBits() const` |  |
| 58 | 58 | `int MaxViewports() const` |  |
| 59 | 59 | `void OverrideStreamOffsetSupport( bool bOverrideEnabled, bool bEnableSupport )` |  |
| 60 | 61 | `int GetShadowFilterMode( bool bForceLowQualityShadows, bool bPS30 ) const` | **Changed for Black Mesa.** |
| 61 | 60 | `int GetShadowFilterMode() const` |  |
| 62 | 62 | `int NeedsShaderSRGBConversion() const` |  |
| 63 | 63 | `bool UsesSRGBCorrectBlending() const` |  |
| 64 | 64 | `bool SupportsShaderModel_3_0() const` |  |
| 65 | 65 | `bool HasFastVertexTextures() const` |  |
| 66 | 66 | `int MaxHWMorphBatchCount() const` |  |
| 67 | 67 | `bool ActuallySupportsPixelShaders_2_b() const` | Does the board actually support this? |
| 68 | 68 | `bool SupportsHDRMode( HDRType_t nHDRMode ) const` |  |
| 69 | 69 | `bool GetHDREnabled( void ) const` |  |
| 70 | 70 | `void SetHDREnabled( bool bEnable )` |  |
| 71 | 71 | `bool SupportsBorderColor( void ) const` |  |
| 72 | 72 | `bool SupportsFetch4( void ) const` |  |
| 73 | 73 | `bool CanStretchRectFromTextures( void ) const` | **Not in the SP SDK.** |
| 74 | 74 | `float GetShadowDepthBias() const` | **Added for Black Mesa.** |
| 75 | 75 | `float GetShadowSlopeScaleDepthBias() const` | **Added for Black Mesa.** |
| 76 | 76 | `bool SupportsShadowDepthTextures( void ) const` | **Added for Black Mesa.** |
| 77 | 77 | `ImageFormat GetShadowDepthTextureFormat( void ) const` | **Added for Black Mesa.** |
| 78 | 78 | `ImageFormat GetHighPrecisionShadowDepthTextureFormat( void ) const` | **Added for Black Mesa.** |
| 79 | 79 | `ImageFormat GetNullTextureFormat( void ) const` | **Added for Black Mesa.** |
| 80 | 80 | `ImageFormat GetCSMDepthTextureFormat_Low( void ) const` | **Added for Black Mesa.** |
| 81 | 81 | `ImageFormat GetCSMDepthTextureFormat_High( void ) const` | **Added for Black Mesa.** |
| 82 | 82 | `ImageFormat GetDefShadow_DepthTextureFormat_Low( void ) const` | **Added for Black Mesa.** |
| 83 | 83 | `ImageFormat GetDefShadow_DepthTextureFormat_High( void ) const` | **Added for Black Mesa.** |
| 84 | 84 | `ImageFormat GetGbuffer_DepthRT_32( void ) const` | **Added for Black Mesa.** |
| 85 | 85 | `ImageFormat GetGbuffer_DepthRT_16( void ) const` | **Added for Black Mesa.** |
| 86 | 86 | `ImageFormat GetGbuffer_Normal_32( void ) const` | **Added for Black Mesa.** |
| 87 | 87 | `ImageFormat GetGbuffer_Normal_64( void ) const` | **Added for Black Mesa.** |
| 88 | 88 | `ImageFormat GetGbuffer_Warp_RGB( void ) const` | **Added for Black Mesa.** |
| 89 | 89 | `ImageFormat GetGbuffer_Warp_ARGB( void ) const` | **Added for Black Mesa.** |
| 90 | 90 | `ImageFormat GetGbuffer_Diff_RGB8( void ) const` | **Added for Black Mesa.** |
| 91 | 91 | `ImageFormat GetGbuffer_Diff_RGB10( void ) const` | **Added for Black Mesa.** |
| 92 | 92 | `ImageFormat GetGbuffer_Diff_RGB16( void ) const` | **Added for Black Mesa.** |
| 93 | 93 | `float GetLightMapScaleFactor( void ) const` | **Added for Black Mesa.** |
| 94 | 94 | `bool SupportsCascadedShadowMapping() const` | **Added for Black Mesa.** |
| 95 | 95 | `CSMQualityMode_t GetCSMQuality() const` | **Added for Black Mesa.** |
| 96 | 96 | `bool SupportsBilinearPCFSampling() const` | **Added for Black Mesa.** |
| 97 | 97 | `CSMShaderMode_t GetCSMShaderMode( CSMQualityMode_t nQualityLevel ) const` | **Added for Black Mesa.** |
| 98 | 98 | `bool GetCSMAccurateBlending( void ) const` | **Added for Black Mesa.** |
| 99 | 99 | `void SetCSMAccurateBlending( bool bEnable )` | **Added for Black Mesa.** |
| 100 | 100 | `bool PlatformRequiresNonNullPixelShaders() const` | **Added for Black Mesa.** |

## IShaderAPI

- **Version name:** `ShaderApi030`
- **Declared in:** [public/shaderapi/ishaderapi.h](../../public/shaderapi/ishaderapi.h#L139)
- **Provided by:** `CShaderAPIDx8` in [materialsystem/shaderapidx9/shaderapidx8.cpp](../../materialsystem/shaderapidx9/shaderapidx8.cpp#L2014)
- **Only in the SP SDK:** `SetTextureTransformDimension`, `DisableTextureTransform`, `SetBumpEnvMatrix`

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void SetViewports( int nCount, const ShaderViewport_t* pViewports )` | From `IShaderDynamicAPI`. |
| 1 | 1 | `int GetViewports( ShaderViewport_t* pViewports, int nMax ) const` | From `IShaderDynamicAPI`. |
| 2 | 2 | `double CurrentTime() const` | From `IShaderDynamicAPI`. returns the current time in seconds.... |
| 3 | 3 | `void GetLightmapDimensions( int *w, int *h )` | From `IShaderDynamicAPI`. Gets the lightmap dimensions |
| 4 | 4 | `MaterialFogMode_t GetSceneFogMode( )` | From `IShaderDynamicAPI`. Scene fog state. This is used by the shaders for picking the proper vertex shader for fogging based on dynamic state. |
| 5 | 5 | `void GetSceneFogColor( unsigned char *rgb )` | From `IShaderDynamicAPI`. |
| 6 | 6 | `void MatrixMode( MaterialMatrixMode_t matrixMode )` | From `IShaderDynamicAPI`. stuff related to matrix stacks |
| 7 | 7 | `void PushMatrix()` | From `IShaderDynamicAPI`. |
| 8 | 8 | `void PopMatrix()` | From `IShaderDynamicAPI`. |
| 9 | 9 | `void LoadMatrix( float *m )` | From `IShaderDynamicAPI`. |
| 10 | 10 | `void MultMatrix( float *m )` | From `IShaderDynamicAPI`. |
| 11 | 11 | `void MultMatrixLocal( float *m )` | From `IShaderDynamicAPI`. |
| 12 | 12 | `void GetMatrix( MaterialMatrixMode_t matrixMode, float *dst )` | From `IShaderDynamicAPI`. |
| 13 | 13 | `void LoadIdentity( void )` | From `IShaderDynamicAPI`. |
| 14 | 14 | `void LoadCameraToWorld( void )` | From `IShaderDynamicAPI`. |
| 15 | 15 | `void Ortho( double left, double right, double bottom, double top, double zNear, double zFar )` | From `IShaderDynamicAPI`. |
| 16 | 16 | `void PerspectiveX( double fovx, double aspect, double zNear, double zFar )` | From `IShaderDynamicAPI`. |
| 17 | 17 | `void PickMatrix( int x, int y, int width, int height )` | From `IShaderDynamicAPI`. |
| 18 | 18 | `void Rotate( float angle, float x, float y, float z )` | From `IShaderDynamicAPI`. |
| 19 | 19 | `void Translate( float x, float y, float z )` | From `IShaderDynamicAPI`. |
| 20 | 20 | `void Scale( float x, float y, float z )` | From `IShaderDynamicAPI`. |
| 21 | 21 | `void ScaleXY( float x, float y )` | From `IShaderDynamicAPI`. |
| 22 | 22 | `void Color3f( float r, float g, float b )` | From `IShaderDynamicAPI`. Sets the color to modulate by |
| 23 | 23 | `void Color3fv( float const* pColor )` | From `IShaderDynamicAPI`. |
| 24 | 24 | `void Color4f( float r, float g, float b, float a )` | From `IShaderDynamicAPI`. |
| 25 | 25 | `void Color4fv( float const* pColor )` | From `IShaderDynamicAPI`. |
| 26 | 26 | `void Color3ub( unsigned char r, unsigned char g, unsigned char b )` | From `IShaderDynamicAPI`. |
| 27 | 27 | `void Color3ubv( unsigned char const* pColor )` | From `IShaderDynamicAPI`. |
| 28 | 28 | `void Color4ub( unsigned char r, unsigned char g, unsigned char b, unsigned char a )` | From `IShaderDynamicAPI`. |
| 29 | 29 | `void Color4ubv( unsigned char const* pColor )` | From `IShaderDynamicAPI`. |
| 30 | 30 | `void SetVertexShaderConstant( int var, float const* pVec, int numConst = 1, bool bForce = false )` | From `IShaderDynamicAPI`. Sets the constant register for vertex and pixel shaders |
| 31 | 31 | `void SetPixelShaderConstant( int var, float const* pVec, int numConst = 1, bool bForce = false )` | From `IShaderDynamicAPI`. |
| 32 | 32 | `void SetDefaultState()` | From `IShaderDynamicAPI`. Sets the default *dynamic* state |
| 33 | 33 | `void GetWorldSpaceCameraPosition( float* pPos ) const` | From `IShaderDynamicAPI`. Get the current camera position in world space. |
| 34 | 34 | `int GetCurrentNumBones( void ) const` | From `IShaderDynamicAPI`. |
| 35 | 35 | `int GetCurrentLightCombo( void ) const` | From `IShaderDynamicAPI`. |
| 36 | 36 | `MaterialFogMode_t GetCurrentFogType( void ) const` | From `IShaderDynamicAPI`. |
| 37 | 37 | `void SetVertexShaderIndex( int vshIndex = -1 )` | From `IShaderDynamicAPI`. Sets the vertex and pixel shaders |
| 38 | 38 | `void SetPixelShaderIndex( int pshIndex = 0 )` | From `IShaderDynamicAPI`. |
| 39 | 39 | `void GetBackBufferDimensions( int& width, int& height ) const` | From `IShaderDynamicAPI`. Get the dimensions of the back buffer. |
| 40 | 40 | `int GetMaxLights( void ) const` | From `IShaderDynamicAPI`. Get the lights |
| 41 | 41 | `const LightDesc_t& GetLight( int lightNum ) const` | From `IShaderDynamicAPI`. |
| 42 | 42 | `void SetPixelShaderFogParams( int reg )` | From `IShaderDynamicAPI`. |
| 43 | 43 | `void SetVertexShaderStateAmbientLightCube()` | From `IShaderDynamicAPI`. Render state for the ambient light cube |
| 44 | 44 | `void SetPixelShaderStateAmbientLightCube( int pshReg, bool bForceToBlack = false )` | From `IShaderDynamicAPI`. |
| 45 | 45 | `void CommitPixelShaderLighting( int pshReg )` | From `IShaderDynamicAPI`. |
| 46 | 46 | `CMeshBuilder* GetVertexModifyBuilder()` | From `IShaderDynamicAPI`. Use this to get the mesh builder that allows us to modify vertex data |
| 47 | 47 | `bool InFlashlightMode() const` | From `IShaderDynamicAPI`. |
| 48 | 48 | `const FlashlightState_t &GetFlashlightState( VMatrix &worldToTexture ) const` | From `IShaderDynamicAPI`. |
| 49 | 49 | `bool InEditorMode() const` | From `IShaderDynamicAPI`. |
| 50 | 50 | `MorphFormat_t GetBoundMorphFormat()` | From `IShaderDynamicAPI`. Gets the bound morph's vertex format; returns 0 if no morph is bound |
| 51 | 51 | `void BindStandardTexture( Sampler_t sampler, StandardTextureId_t id )` | From `IShaderDynamicAPI`. Binds a standard texture |
| 52 | 52 | `ITexture *GetRenderTargetEx( int nRenderTargetID )` | From `IShaderDynamicAPI`. |
| 53 | 53 | `void SetToneMappingScaleLinear( const Vector &scale )` | From `IShaderDynamicAPI`. |
| 54 | 54 | `const Vector &GetToneMappingScaleLinear( void ) const` | From `IShaderDynamicAPI`. |
| 55 | 55 | `float GetLightMapScaleFactor( void ) const` | From `IShaderDynamicAPI`. |
| 56 | 56 | `void LoadBoneMatrix( int boneIndex, const float *m )` | From `IShaderDynamicAPI`. |
| 57 | 57 | `void PerspectiveOffCenterX( double fovx, double aspect, double zNear, double zFar, double bottom, double top, double left, double right )` | From `IShaderDynamicAPI`. |
| 58 | 58 | `void SetFloatRenderingParameter(int parm_number, float value)` | From `IShaderDynamicAPI`. |
| 59 | 59 | `void SetIntRenderingParameter(int parm_number, int value)` | From `IShaderDynamicAPI`. |
| 60 | 60 | `void SetVectorRenderingParameter(int parm_number, Vector const &value)` | From `IShaderDynamicAPI`. |
| 61 | 61 | `float GetFloatRenderingParameter(int parm_number) const` | From `IShaderDynamicAPI`. |
| 62 | 62 | `int GetIntRenderingParameter(int parm_number) const` | From `IShaderDynamicAPI`. |
| 63 | 63 | `Vector GetVectorRenderingParameter(int parm_number) const` | From `IShaderDynamicAPI`. |
| 64 | 64 | `void SetStencilEnable(bool onoff)` | From `IShaderDynamicAPI`. stencil buffer operations. |
| 65 | 65 | `void SetStencilFailOperation(StencilOperation_t op)` | From `IShaderDynamicAPI`. |
| 66 | 66 | `void SetStencilZFailOperation(StencilOperation_t op)` | From `IShaderDynamicAPI`. |
| 67 | 67 | `void SetStencilPassOperation(StencilOperation_t op)` | From `IShaderDynamicAPI`. |
| 68 | 68 | `void SetStencilCompareFunction(StencilComparisonFunction_t cmpfn)` | From `IShaderDynamicAPI`. |
| 69 | 69 | `void SetStencilReferenceValue(int ref)` | From `IShaderDynamicAPI`. |
| 70 | 70 | `void SetStencilTestMask(uint32 msk)` | From `IShaderDynamicAPI`. |
| 71 | 71 | `void SetStencilWriteMask(uint32 msk)` | From `IShaderDynamicAPI`. |
| 72 | 72 | `void ClearStencilBufferRectangle( int xmin, int ymin, int xmax, int ymax,int value)` | From `IShaderDynamicAPI`. |
| 73 | 73 | `void GetDXLevelDefaults(uint &max_dxlevel,uint &recommended_dxlevel)` | From `IShaderDynamicAPI`. |
| 74 | 74 | `const FlashlightState_t &GetFlashlightStateEx( VMatrix &worldToTexture, ITexture **pFlashlightDepthTexture ) const` | From `IShaderDynamicAPI`. |
| 75 | 75 | `float GetAmbientLightCubeLuminance()` | From `IShaderDynamicAPI`. |
| 76 | 76 | `void GetDX9LightState( LightState_t *state ) const` | From `IShaderDynamicAPI`. |
| 77 | 77 | `int GetPixelFogCombo( )` | From `IShaderDynamicAPI`. 0 is either range fog, or no fog simulated with rigged range fog values. 1 is height fog |
| 78 | 78 | `void BindStandardVertexTexture( VertexTextureSampler_t sampler, StandardTextureId_t id )` | From `IShaderDynamicAPI`. |
| 79 | 79 | `bool IsHWMorphingEnabled( ) const` | From `IShaderDynamicAPI`. Is hardware morphing enabled? |
| 80 | 80 | `void GetStandardTextureDimensions( int *pWidth, int *pHeight, StandardTextureId_t id )` | From `IShaderDynamicAPI`. |
| 81 | 81 | `void SetBooleanVertexShaderConstant( int var, BOOL const* pVec, int numBools = 1, bool bForce = false )` | From `IShaderDynamicAPI`. |
| 82 | 82 | `void SetIntegerVertexShaderConstant( int var, int const* pVec, int numIntVecs = 1, bool bForce = false )` | From `IShaderDynamicAPI`. |
| 83 | 83 | `void SetBooleanPixelShaderConstant( int var, BOOL const* pVec, int numBools = 1, bool bForce = false )` | From `IShaderDynamicAPI`. |
| 84 | 84 | `void SetIntegerPixelShaderConstant( int var, int const* pVec, int numIntVecs = 1, bool bForce = false )` | From `IShaderDynamicAPI`. |
| 85 | 85 | `bool ShouldWriteDepthToDestAlpha( void ) const` | From `IShaderDynamicAPI`. Are we in a configuration that needs access to depth data through the alpha channel later? |
| 86 | 86 | `void PushDeformation( DeformationBase_t const *Deformation )` | From `IShaderDynamicAPI`. deformations |
| 87 | 87 | `void PopDeformation( )` | From `IShaderDynamicAPI`. |
| 88 | 88 | `int GetNumActiveDeformations() const` | From `IShaderDynamicAPI`. |
| 89 | 89 | `int GetPackedDeformationInformation( int nMaskOfUnderstoodDeformations, float *pConstantValuesOut, int nBufferSize, int nMaximumDeformations, int *pNumDefsOut ) const` | From `IShaderDynamicAPI`. for shaders to set vertex shader constants. returns a packed state which can be used to set the dynamic combo. returns # of active deformations |
| 90 | 90 | `void MarkUnusedVertexFields( unsigned int nFlags, int nTexCoordCount, bool *pUnusedTexCoords )` | From `IShaderDynamicAPI`. This lets the lower level system that certain vertex fields requested in the shadow state aren't actually being read given particular state known only at dynamic state time. It's here only to silence warnings. |
| 91 | 91 | `void ExecuteCommandBuffer( uint8 *pCmdBuffer )` | From `IShaderDynamicAPI`. |
| 92 | 92 | `void SetStandardTextureHandle( StandardTextureId_t nId, ShaderAPITextureHandle_t nHandle )` | From `IShaderDynamicAPI`. interface for mat system to tell shaderapi about standard texture handles |
| 93 | 93 | `void GetCurrentColorCorrection( ShaderColorCorrectionInfo_t* pInfo )` | From `IShaderDynamicAPI`. Interface for mat system to tell shaderapi about color correction |
| 94 | 94 | `void SetPSNearAndFarZ( int pshReg )` | From `IShaderDynamicAPI`. |
| 95 | 95 | `void SetDepthFeatheringPixelShaderConstant( int iConstant, float fDepthBlendScale )` | From `IShaderDynamicAPI`. |
| 96 | 96 | `bool IsCascadedShadowMapping() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. Cascaded shadow maps |
| 97 | 97 | `bool IsCSMDeferred() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 98 | 98 | `CSMQualityMode_t GetCSMQualityMode() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 99 | 99 | `const CascadedShadowMappingState_t &GetCascadedShadowMappingState( ITexture **pDepthTextureAtlas, bool bStatic ) const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 100 | 100 | `int GetGBufferViewModelMode() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. Deferred renderer state |
| 101 | 101 | `int GetGBufferEnableNoise() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 102 | 102 | `GPU_GBUFFER_MODES_TYPE_T GetGBufferMode() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 103 | 103 | `int GetGBuffer_QualityLevel() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 104 | 104 | `int GetGLightBuffer_qualityLevel() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 105 | 105 | `int GetGBNormalCompressedMode() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 106 | 106 | `GPU_GBufferState_t GetGBufferState() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 107 | 107 | `ITexture *GetGBufferTexDepth() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 108 | 108 | `ITexture *GetGBufferTexNormal() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 109 | 109 | `ITexture *GetGBufferTexLightSpec() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 110 | 110 | `ITexture *GetGBufferTexLightDiff() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 111 | 111 | `ITexture *GetGBufferTexLightDiffNeg() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 112 | 112 | `ITexture *GetGBufferTexLightRim() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 113 | 113 | `ITexture *GetGBufferTexShadowMap() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 114 | 114 | `ITexture *GetGBufferTexShadowMapStatic() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 115 | 115 | `ITexture *GetGBufferTNoise() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 116 | 116 | `GPU_GBCsmData_t *GetGpuCsmData() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 117 | 117 | `ITexture *GetGBufferTexCSM() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 118 | 118 | `ITexture *GetCSM_StaticMap() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 119 | 119 | `ITexture *GetCSM_StaticMapRT() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 120 | 120 | `ITexture *GetCSM_AtlasMap() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 121 | 121 | `ITexture *GetCSM_AtlasMapRT() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 122 | 122 | `GPU_GodRayState_t GetGodRayState() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 123 | 123 | `ITexture *GetGodRayBackBuffer() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 124 | 124 | `ITexture *GetGodRayBlur() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 125 | 125 | `ITexture *GetGodRayMask() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 126 | 126 | `GPU_XogState_t GetXogState() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 127 | 127 | `ITexture *GetXogGradientTex() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 128 | 128 | `GPU_NIHI_SHIELD_DATA_t GetNihiShieldState() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 129 | 129 | `GPU_NEXTGEN_BLOOM_t GetNextGenBloomState() const` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 130 | 130 | `void SetAutoConstantsEnabledDisabled( bool bEnabled )` | **Added for Black Mesa.** From `IShaderDynamicAPI`. |
| 131 | 131 | `void ClearBuffers( bool bClearColor, bool bClearDepth, bool bClearStencil, int renderTargetWidth, int renderTargetHeight )` | Buffer clearing |
| 132 | 132 | `void ClearColor3ub( unsigned char r, unsigned char g, unsigned char b )` |  |
| 133 | 133 | `void ClearColor4ub( unsigned char r, unsigned char g, unsigned char b, unsigned char a )` |  |
| 134 | 134 | `void BindVertexShader( VertexShaderHandle_t hVertexShader )` | Methods related to binding shaders |
| 135 | 135 | `void BindGeometryShader( GeometryShaderHandle_t hGeometryShader )` |  |
| 136 | 136 | `void BindPixelShader( PixelShaderHandle_t hPixelShader )` |  |
| 137 | 137 | `void SetRasterState( const ShaderRasterState_t& state )` | Methods related to state objects |
| 138 | 138 | `bool SetMode( void* hwnd, int nAdapter, const ShaderDeviceInfo_t &info )` | Sets the mode... |
| 139 | 139 | `void ChangeVideoMode( const ShaderDeviceInfo_t &info )` |  |
| 140 | 140 | `StateSnapshot_t TakeSnapshot( )` | Returns the snapshot id for the shader state |
| 141 | 141 | `void TexMinFilter( ShaderTexFilterMode_t texFilterMode )` |  |
| 142 | 142 | `void TexMagFilter( ShaderTexFilterMode_t texFilterMode )` |  |
| 143 | 143 | `void TexWrap( ShaderTexCoordComponent_t coord, ShaderTexWrapMode_t wrapMode )` |  |
| 144 | 144 | `void CopyRenderTargetToTexture( ShaderAPITextureHandle_t textureHandle )` |  |
| 145 | 145 | `void Bind( IMaterial* pMaterial )` | Binds a particular material to render with |
| 146 | 146 | `void FlushBufferedPrimitives()` | Flushes any primitives that are buffered |
| 147 | 147 | `IMesh* GetDynamicMesh( IMaterial* pMaterial, int nHWSkinBoneCount, bool bBuffered = true, IMesh* pVertexOverride = 0, IMesh* pIndexOverride = 0)` | Gets the dynamic mesh; note that you've got to render the mesh before calling this function a second time. Clients should *not* call DestroyStaticMesh on the mesh returned by this call. |
| 148 | 148 | `IMesh* GetDynamicMeshEx( IMaterial* pMaterial, VertexFormat_t vertexFormat, int nHWSkinBoneCount, bool bBuffered = true, IMesh* pVertexOverride = 0, IMesh* pIndexOverride = 0 )` |  |
| 149 | 149 | `bool IsTranslucent( StateSnapshot_t id ) const` | Methods to ask about particular state snapshots |
| 150 | 150 | `bool IsAlphaTested( StateSnapshot_t id ) const` |  |
| 151 | 151 | `bool UsesVertexAndPixelShaders( StateSnapshot_t id ) const` |  |
| 152 | 152 | `bool IsDepthWriteEnabled( StateSnapshot_t id ) const` |  |
| 153 | 153 | `VertexFormat_t ComputeVertexFormat( int numSnapshots, StateSnapshot_t* pIds ) const` | Gets the vertex format for a set of snapshot ids |
| 154 | 154 | `VertexFormat_t ComputeVertexUsage( int numSnapshots, StateSnapshot_t* pIds ) const` | What fields in the vertex do we actually use? |
| 155 | 155 | `void BeginPass( StateSnapshot_t snapshot )` | Begins a rendering pass |
| 156 | 156 | `void RenderPass( int nPass, int nPassCount )` | Renders a single pass of a material |
| 157 | 157 | `void SetNumBoneWeights( int numBones )` | Set the number of bone weights |
| 158 | 158 | `void SetLight( int lightNum, const LightDesc_t& desc )` | Sets the lights |
| 159 | 159 | `void SetLightingOrigin( Vector vLightingOrigin )` | Lighting origin for the current model |
| 160 | 160 | `void SetAmbientLight( float r, float g, float b )` |  |
| 161 | 161 | `void SetAmbientLightCube( Vector4D cube[6] )` |  |
| 162 | 162 | `void ShadeMode( ShaderShadeMode_t mode )` | The shade mode |
| 163 | 163 | `void CullMode( MaterialCullMode_t cullMode )` | The cull mode |
| 164 | 164 | `void ForceDepthFuncEquals( bool bEnable )` | Force writes only when z matches. . . useful for stenciling things out by rendering the desired Z values ahead of time. |
| 165 | 165 | `void OverrideDepthEnable( bool bEnable, bool bDepthEnable )` | Forces Z buffering to be on or off |
| 166 | 166 | `void SetHeightClipZ( float z )` |  |
| 167 | 167 | `void SetHeightClipMode( enum MaterialHeightClipMode_t heightClipMode )` |  |
| 168 | 168 | `void SetClipPlane( int index, const float *pPlane )` |  |
| 169 | 169 | `void EnableClipPlane( int index, bool bEnable )` |  |
| 170 | 170 | `void SetSkinningMatrices()` | Put all the model matrices into vertex shader constants. |
| 171 | 171 | `ImageFormat GetNearestSupportedFormat( ImageFormat fmt, bool bFilteringRequired = true ) const` | Returns the nearest supported format |
| 172 | 172 | `ImageFormat GetNearestRenderTargetFormat( ImageFormat fmt ) const` |  |
| 173 | 173 | `bool DoRenderTargetsNeedSeparateDepthBuffer() const` | When AA is enabled, render targets are not AA and require a separate depth buffer. |
| 174 | 174 | `ShaderAPITextureHandle_t CreateTexture( int width, int height, int depth, ImageFormat dstImageFormat, int numMipLevels, int numCopies, int flags, const char *pDebugName, const char *pTextureGroupName )` | Texture management methods For CreateTexture also see CreateTextures below |
| 175 | 175 | `void DeleteTexture( ShaderAPITextureHandle_t textureHandle )` |  |
| 176 | 176 | `ShaderAPITextureHandle_t CreateDepthTexture( ImageFormat renderTargetFormat, int width, int height, const char *pDebugName, bool bTexture )` |  |
| 177 | 177 | `void *GetShareableTextureHandle( ShaderAPITextureHandle_t textureHandle )` | **Added for Black Mesa.** Shareable (cross-process) textures |
| 178 | 178 | `uint32 CompareExchangeShareableTextureLock( ShaderAPITextureHandle_t textureHandle, uint32 nExpected, uint32 nDesired )` | **Added for Black Mesa.** |
| 179 | 179 | `uint32 LoadShareableTextureLock( ShaderAPITextureHandle_t textureHandle )` | **Added for Black Mesa.** |
| 180 | 180 | `void ReleaseInternalShareableTextureLocks()` | **Added for Black Mesa.** |
| 181 | 181 | `bool IsTexture( ShaderAPITextureHandle_t textureHandle )` |  |
| 182 | 182 | `bool IsTextureResident( ShaderAPITextureHandle_t textureHandle )` |  |
| 183 | 183 | `void ModifyTexture( ShaderAPITextureHandle_t textureHandle )` | Indicates we're going to be modifying this texture TexImage2D, TexSubImage2D, TexWrap, TexMinFilter, and TexMagFilter all use the texture specified by this function. |
| 184 | 184 | `void TexImage2D( int level, int cubeFaceID, ImageFormat dstFormat, int zOffset, int width, int height, ImageFormat srcFormat, bool bSrcIsTiled, void *imageData )` |  |
| 185 | 185 | `void TexSubImage2D( int level, int cubeFaceID, int xOffset, int yOffset, int zOffset, int width, int height, ImageFormat srcFormat, int srcStride, bool bSrcIsTiled, void *imageData )` |  |
| 186 | 186 | `void TexImageFromVTF( IVTFTexture* pVTF, int iVTFFrame )` |  |
| 187 | 187 | `bool TexLock( int level, int cubeFaceID, int xOffset, int yOffset, int width, int height, CPixelWriter& writer )` | An alternate (and faster) way of writing image data (locks the current Modify Texture). Use the pixel writer to write the data after Lock is called Doesn't work for compressed textures |
| 188 | 188 | `void TexUnlock( )` |  |
| 189 | 189 | `void TexSetPriority( int priority )` | These are bound to the texture |
| 190 | 190 | `void BindTexture( Sampler_t sampler, ShaderAPITextureHandle_t textureHandle )` | Sets the texture state |
| 191 | 191 | `void SetRenderTarget( ShaderAPITextureHandle_t colorTextureHandle = SHADER_RENDERTARGET_BACKBUFFER, ShaderAPITextureHandle_t depthTextureHandle = SHADER_RENDERTARGET_DEPTHBUFFER )` | Set the render target to a texID. Set to SHADER_RENDERTARGET_BACKBUFFER if you want to use the regular framebuffer. Set to SHADER_RENDERTARGET_DEPTHBUFFER if you want to use the regular z buffer. |
| 192 | 192 | `void ClearBuffersObeyStencil( bool bClearColor, bool bClearDepth )` | stuff that isn't to be used from within a shader |
| 193 | 194 | `void ReadPixels( int x, int y, int width, int height, unsigned char *data, ImageFormat dstFormat )` |  |
| 194 | 193 | `void ReadPixels( Rect_t *pSrcRect, Rect_t *pDstRect, unsigned char *data, ImageFormat dstFormat, int nDstStride )` |  |
| 195 | 195 | `void FlushHardware()` |  |
| 196 | 196 | `void BeginFrame()` | Use this to begin and end the frame |
| 197 | 197 | `void EndFrame()` |  |
| 198 | 198 | `int SelectionMode( bool selectionMode )` | Selection mode methods |
| 199 | 199 | `void SelectionBuffer( unsigned int* pBuffer, int size )` |  |
| 200 | 200 | `void ClearSelectionNames( )` |  |
| 201 | 201 | `void LoadSelectionName( int name )` |  |
| 202 | 202 | `void PushSelectionName( int name )` |  |
| 203 | 203 | `void PopSelectionName()` |  |
| 204 | 204 | `void ForceHardwareSync()` | Force the hardware to finish whatever it's doing |
| 205 | 205 | `void ClearSnapshots()` | Used to clear the transition table when we know it's become invalid. |
| 206 | 206 | `void FogStart( float fStart )` |  |
| 207 | 207 | `void FogEnd( float fEnd )` |  |
| 208 | 208 | `void SetFogZ( float fogZ )` |  |
| 209 | 209 | `void SceneFogColor3ub( unsigned char r, unsigned char g, unsigned char b )` | Scene fog state. |
| 210 | 210 | `void SceneFogMode( MaterialFogMode_t fogMode )` |  |
| 211 | 211 | `bool CanDownloadTextures() const` | Can we download textures? |
| 212 | 212 | `void ResetRenderState( bool bFullReset = true )` |  |
| 213 | 213 | `int GetCurrentDynamicVBSize( void )` | We use smaller dynamic VBs during level transitions, to free up memory |
| 214 | 214 | `void DestroyVertexBuffers( bool bExitingLevel = false )` |  |
| 215 | 215 | `void EvictManagedResources()` |  |
| 216 | 216 | `void SetAnisotropicLevel( int nAnisotropyLevel )` | Level of anisotropic filtering |
| 217 | 217 | `void SyncToken( const char *pToken )` | For debugging and building recording files. This will stuff a token into the recording file, then someone doing a playback can watch for the token. |
| 218 | 218 | `void SetStandardVertexShaderConstants( float fOverbright )` | Setup standard vertex shader constants (that don't change) This needs to be called anytime that overbright changes. |
| 219 | 219 | `ShaderAPIOcclusionQuery_t CreateOcclusionQueryObject( void )` | Allocate and delete query objects. |
| 220 | 220 | `void DestroyOcclusionQueryObject( ShaderAPIOcclusionQuery_t )` |  |
| 221 | 221 | `void BeginOcclusionQueryDrawing( ShaderAPIOcclusionQuery_t )` | Bracket drawing with begin and end so that we can get counts next frame. |
| 222 | 222 | `void EndOcclusionQueryDrawing( ShaderAPIOcclusionQuery_t )` |  |
| 223 | 223 | `int OcclusionQuery_GetNumPixelsRendered( ShaderAPIOcclusionQuery_t hQuery, bool bFlush = false )` |  |
| 224 | 224 | `void SetFlashlightState( const FlashlightState_t &state, const VMatrix &worldToTexture )` |  |
| 225 | 225 | `void SetCascadedShadowMappingState( const CascadedShadowMappingState_t &state, ITexture *pDepthTextureAtlas )` | **Added for Black Mesa.** |
| 226 | 226 | `void SetGBufferViewModelMode( int nMode )` | **Added for Black Mesa.** |
| 227 | 227 | `void SetGBufferEnableNoise( int nEnable )` | **Added for Black Mesa.** |
| 228 | 228 | `void SetGBufferMode( GPU_GBUFFER_MODES_TYPE_T mode )` | **Added for Black Mesa.** |
| 229 | 229 | `void SetGBufferQualityLevel( int nLevel )` | **Added for Black Mesa.** |
| 230 | 230 | `void SetGBLightBufferQualityLevel( int nLevel )` | **Added for Black Mesa.** |
| 231 | 231 | `void SetGBNormalCompressMode( int nMode )` | **Added for Black Mesa.** |
| 232 | 232 | `void SetGBufferState( const GPU_GBufferState_t &state )` | **Added for Black Mesa.** |
| 233 | 233 | `void SetGBufferTexDepth( ITexture *pTexture )` | **Added for Black Mesa.** |
| 234 | 234 | `void SetGBufferTexNormal( ITexture *pTexture )` | **Added for Black Mesa.** |
| 235 | 235 | `void SetGBufferTexData( ITexture *pTexture )` | **Added for Black Mesa.** |
| 236 | 236 | `void SetGBufferTexLightDiff( ITexture *pTexture )` | **Added for Black Mesa.** |
| 237 | 237 | `void SetGBufferTexLightDiffNeg( ITexture *pTexture )` | **Added for Black Mesa.** |
| 238 | 238 | `void SetGBufferTexLightSpec( ITexture *pTexture )` | **Added for Black Mesa.** |
| 239 | 239 | `void SetGBufferTexLightRim( ITexture *pTexture )` | **Added for Black Mesa.** |
| 240 | 240 | `void SetGBufferShadowMap( ITexture *pTexture )` | **Added for Black Mesa.** |
| 241 | 241 | `void SetGBufferShadowMapStatic( ITexture *pTexture )` | **Added for Black Mesa.** |
| 242 | 242 | `void SetGBufferNoise( ITexture *pTexture )` | **Added for Black Mesa.** |
| 243 | 243 | `void SetGpuCsmData( GPU_GBCsmData_t *pData )` | **Added for Black Mesa.** |
| 244 | 244 | `void SetGBufferTexCSM( ITexture *pTexture )` | **Added for Black Mesa.** |
| 245 | 245 | `void SetCSM_StaticMap( ITexture *pTexture )` | **Added for Black Mesa.** |
| 246 | 246 | `void SetCSM_StaticMapRT( ITexture *pTexture )` | **Added for Black Mesa.** |
| 247 | 247 | `void SetCSM_AtlasMap( ITexture *pTexture )` | **Added for Black Mesa.** |
| 248 | 248 | `void SetCSM_AtlasMapRT( ITexture *pTexture )` | **Added for Black Mesa.** |
| 249 | 249 | `void SetGodRayState( const GPU_GodRayState_t &state )` | **Added for Black Mesa.** |
| 250 | 250 | `void SetGodRayBackBuffer( ITexture *pTexture )` | **Added for Black Mesa.** |
| 251 | 251 | `void SetGodRayBlur( ITexture *pTexture )` | **Added for Black Mesa.** |
| 252 | 252 | `void SetGodRayMask( ITexture *pTexture )` | **Added for Black Mesa.** |
| 253 | 253 | `void SetXogState( const GPU_XogState_t &state )` | **Added for Black Mesa.** |
| 254 | 254 | `void SetXogGradientTex( ITexture *pTexture )` | **Added for Black Mesa.** |
| 255 | 255 | `void SetNihiShieldState( const GPU_NIHI_SHIELD_DATA_t &state )` | **Added for Black Mesa.** |
| 256 | 256 | `void SetNextGenBloomState( const GPU_NEXTGEN_BLOOM_t &state )` | **Added for Black Mesa.** |
| 257 | 257 | `void ClearVertexAndPixelShaderRefCounts()` |  |
| 258 | 258 | `void PurgeUnusedVertexAndPixelShaders()` |  |
| 259 | 259 | `void DXSupportLevelChanged()` | Called when the dx support level has changed |
| 260 | 260 | `void EnableUserClipTransformOverride( bool bEnable )` | By default, the material system applies the VIEW and PROJECTION matrices to the user clip planes (which are specified in world space) to generate projection-space user clip planes Occasionally (for the particle system in hl2, for example), we want to override that behavior and explictly specify a View transform for user clip planes. The PROJECTION will be mutliplied against this instead of the normal VIEW matrix. |
| 261 | 261 | `void UserClipTransform( const VMatrix &worldToView )` |  |
| 262 | 262 | `MorphFormat_t ComputeMorphFormat( int numSnapshots, StateSnapshot_t* pIds ) const` | What fields in the morph do we actually use? |
| 263 | 263 | `void SetRenderTargetEx( int nRenderTargetID, ShaderAPITextureHandle_t colorTextureHandle = SHADER_RENDERTARGET_BACKBUFFER, ShaderAPITextureHandle_t depthTextureHandle = SHADER_RENDERTARGET_DEPTHBUFFER )` | Set the render target to a texID. Set to SHADER_RENDERTARGET_BACKBUFFER if you want to use the regular framebuffer. Set to SHADER_RENDERTARGET_DEPTHBUFFER if you want to use the regular z buffer. |
| 264 | 264 | `void CopyRenderTargetToTextureEx( ShaderAPITextureHandle_t textureHandle, int nRenderTargetID, Rect_t *pSrcRect = NULL, Rect_t *pDstRect = NULL )` |  |
| 265 | 265 | `void CopyTextureToRenderTargetEx( int nRenderTargetID, ShaderAPITextureHandle_t textureHandle, Rect_t *pSrcRect = NULL, Rect_t *pDstRect = NULL )` |  |
| 266 | 266 | `void HandleDeviceLost()` | For dealing with device lost in cases where SwapBuffers isn't called all the time (Hammer) |
| 267 | 267 | `void EnableLinearColorSpaceFrameBuffer( bool bEnable )` |  |
| 268 | 268 | `void SetFullScreenTextureHandle( ShaderAPITextureHandle_t h )` | Lets the shader know about the full-screen texture so it can |
| 269 | 269 | `void SetFastClipPlane( const float *pPlane )` |  |
| 270 | 270 | `void EnableFastClip( bool bEnable )` |  |
| 271 | 271 | `void GetMaxToRender( IMesh *pMesh, bool bMaxUntilFlush, int *pMaxVerts, int *pMaxIndices )` | Returns the number of vertices + indices we can render using the dynamic mesh Passing true in the second parameter will return the max # of vertices + indices we can use before a flush is provoked and may return different values if called multiple times in succession. Passing false into the second parameter will return the maximum possible vertices + indices that can be rendered in a single batch |
| 272 | 272 | `int GetMaxVerticesToRender( IMaterial *pMaterial )` | Returns the max number of vertices we can render for a given material |
| 273 | 273 | `int GetMaxIndicesToRender( )` |  |
| 274 | 274 | `void DisableAllLocalLights()` | disables all local lights |
| 275 | 275 | `int CompareSnapshots( StateSnapshot_t snapshot0, StateSnapshot_t snapshot1 )` |  |
| 276 | 276 | `IMesh *GetFlexMesh()` |  |
| 277 | 277 | `void SetFlashlightStateEx( const FlashlightState_t &state, const VMatrix &worldToTexture, ITexture *pFlashlightDepthTexture )` |  |
| 278 | 278 | `bool SupportsMSAAMode( int nMSAAMode )` |  |
| 279 | 279 | `bool OwnGPUResources( bool bEnable )` |  |
| 280 | 280 | `void GetFogDistances( float *fStart, float *fEnd, float *fFogZ )` | get fog distances entered with FogStart(), FogEnd(), and SetFogZ() |
| 281 | 281 | `void BeginPIXEvent( unsigned long color, const char *szName )` | Hooks for firing PIX events from outside the Material System... |
| 282 | 282 | `void EndPIXEvent()` |  |
| 283 | 283 | `void SetPIXMarker( unsigned long color, const char *szName )` |  |
| 284 | 284 | `void EnableAlphaToCoverage()` | Enables and disables for Alpha To Coverage |
| 285 | 285 | `void DisableAlphaToCoverage()` |  |
| 286 | 286 | `void ComputeVertexDescription( unsigned char* pBuffer, VertexFormat_t vertexFormat, MeshDesc_t& desc ) const` | Computes the vertex buffer pointers |
| 287 | 287 | `bool SupportsShadowDepthTextures( void ) const` | **Changed for Black Mesa.** |
| 288 | 288 | `void SetDisallowAccess( bool )` |  |
| 289 | 289 | `void EnableShaderShaderMutex( bool )` |  |
| 290 | 290 | `void ShaderLock()` |  |
| 291 | 291 | `void ShaderUnlock()` |  |
| 292 | 292 | `ImageFormat GetShadowDepthTextureFormat( void ) const` | **Changed for Black Mesa.** |
| 293 | 293 | `ImageFormat GetCSMDepthTextureFormat_Low( void ) const` | **Added for Black Mesa.** |
| 294 | 294 | `ImageFormat GetCSMDepthTextureFormat_High( void ) const` | **Added for Black Mesa.** |
| 295 | 295 | `ImageFormat GetDefShadow_DepthTextureFormat_Low( void ) const` | **Added for Black Mesa.** |
| 296 | 296 | `ImageFormat GetDefShadow_DepthTextureFormat_High( void ) const` | **Added for Black Mesa.** |
| 297 | 297 | `ImageFormat GetGbuffer_DepthRT_32( void ) const` | **Added for Black Mesa.** |
| 298 | 298 | `ImageFormat GetGbuffer_DepthRT_16( void ) const` | **Added for Black Mesa.** |
| 299 | 299 | `ImageFormat GetGbuffer_Normal_32( void ) const` | **Added for Black Mesa.** |
| 300 | 300 | `ImageFormat GetGbuffer_Normal_64( void ) const` | **Added for Black Mesa.** |
| 301 | 301 | `ImageFormat GetGbuffer_Warp_RGB( void ) const` | **Added for Black Mesa.** |
| 302 | 302 | `ImageFormat GetGbuffer_Warp_ARGB( void ) const` | **Added for Black Mesa.** |
| 303 | 303 | `ImageFormat GetGbuffer_Diff_RGB8( void ) const` | **Added for Black Mesa.** |
| 304 | 304 | `ImageFormat GetGbuffer_Diff_RGB10( void ) const` | **Added for Black Mesa.** |
| 305 | 305 | `ImageFormat GetGbuffer_Diff_RGB16( void ) const` | **Added for Black Mesa.** |
| 306 | 306 | `bool SupportsFetch4( void )` |  |
| 307 | 307 | `void SetShadowDepthBiasFactors( float fShadowSlopeScaleDepthBias, float fShadowDepthBias )` |  |
| 308 | 308 | `void BindVertexBuffer( int nStreamID, IVertexBuffer *pVertexBuffer, int nOffsetInBytes, int nFirstVertex, int nVertexCount, VertexFormat_t fmt, int nRepetitions = 1 )` | ------------ New Vertex/Index Buffer interface ---------------------------- |
| 309 | 309 | `void BindIndexBuffer( IIndexBuffer *pIndexBuffer, int nOffsetInBytes )` |  |
| 310 | 310 | `void Draw( MaterialPrimitiveType_t primitiveType, int nFirstIndex, int nIndexCount )` |  |
| 311 | 311 | `void PerformFullScreenStencilOperation( void )` | Apply stencil operations to every pixel on the screen without disturbing depth or color buffers |
| 312 | 312 | `void SetScissorRect( const int nLeft, const int nTop, const int nRight, const int nBottom, const bool bEnableScissor )` |  |
| 313 | 313 | `bool SupportsCSAAMode( int nNumSamples, int nQualityLevel )` | nVidia CSAA modes, different from SupportsMSAAMode() |
| 314 | 314 | `void InvalidateDelayedShaderConstants( void )` | Notifies the shaderapi to invalidate the current set of delayed constants because we just finished a draw pass. Either actual or not. |
| 315 | 315 | `float GammaToLinear_HardwareSpecific( float fGamma ) const` | Gamma&lt;->Linear conversions according to the video hardware we're running on |
| 316 | 316 | `float LinearToGamma_HardwareSpecific( float fLinear ) const` |  |
| 317 | 317 | `void SetLinearToGammaConversionTextures( ShaderAPITextureHandle_t hSRGBWriteEnabledTexture, ShaderAPITextureHandle_t hIdentityTexture )` | Set's the linear->gamma conversion textures to use for this hardware for both srgb writes enabled and disabled(identity) |
| 318 | 318 | `ImageFormat GetNullTextureFormat( void ) const` | **Changed for Black Mesa.** |
| 319 | 319 | `void BindVertexTexture( VertexTextureSampler_t nSampler, ShaderAPITextureHandle_t textureHandle )` |  |
| 320 | 320 | `void EnableHWMorphing( bool bEnable )` | Enables hardware morphing |
| 321 | 321 | `void SetFlexWeights( int nFirstWeight, int nCount, const MorphWeight_t* pWeights )` | Sets flexweights for rendering |
| 322 | 322 | `void FogMaxDensity( float flMaxDensity )` |  |
| 323 | 323 | `void CreateTextures( ShaderAPITextureHandle_t *pHandles, int count, int width, int height, int depth, ImageFormat dstImageFormat, int numMipLevels, int numCopies, int flags, const char *pDebugName, const char *pTextureGroupName )` | Create a multi-frame texture (equivalent to calling "CreateTexture" multiple times, but more efficient) |
| 324 | 324 | `void AcquireThreadOwnership()` |  |
| 325 | 325 | `void ReleaseThreadOwnership()` |  |
| 326 | 326 | `bool SupportsNormalMapCompression() const` |  |
| 327 | 327 | `void EnableBuffer2FramesAhead( bool bEnable )` | Only does anything on XBox360. This is useful to eliminate stalls |
| 328 | 328 | `void PrintfVA( char *fmt, va_list vargs )` | debug logging only implemented in some subclasses |
| 329 | 329 | `void Printf( PRINTF_FORMAT_STRING const char *fmt, ... )` |  |
| 330 | 330 | `float Knob( char *knobname, float *setvalue = NULL )` |  |
| 331 | 331 | `void OverrideAlphaWriteEnable( bool bEnable, bool bAlphaWriteEnable )` | Allows us to override the alpha write setting of a material |
| 332 | 332 | `void OverrideColorWriteEnable( bool bOverrideEnable, bool bColorWriteEnable )` |  |
| 333 | 333 | `void ClearBuffersObeyStencilEx( bool bClearColor, bool bClearAlpha, bool bClearDepth )` | extended clear buffers function with alpha independent from color |
| 334 | 334 | `void CopyRenderTargetToScratchTexture( ShaderAPITextureHandle_t srcRt, ShaderAPITextureHandle_t dstTex, Rect_t *pSrcRect = NULL, Rect_t *pDstRect = NULL )` | **Not in the SP SDK.** Allows copying a render target to another texture by specifying them both. |
| 335 | 335 | `void LockRect( void** pOutBits, int* pOutPitch, ShaderAPITextureHandle_t texHandle, int mipmap, int x, int y, int w, int h, bool bWrite, bool bRead )` | **Not in the SP SDK.** Allows locking and unlocking of very specific surface types. |
| 336 | 336 | `void UnlockRect( ShaderAPITextureHandle_t texHandle, int mipmap )` | **Not in the SP SDK.** |
| 337 | 337 | `void TexLodClamp( int finest )` | **Not in the SP SDK.** Set the finest mipmap that can be used for the texture which is currently being modified. |
| 338 | 338 | `void TexLodBias( float bias )` | **Not in the SP SDK.** Set the Lod Bias for the texture which is currently being modified. |
| 339 | 339 | `void CopyTextureToTexture( ShaderAPITextureHandle_t srcTex, ShaderAPITextureHandle_t dstTex )` | **Not in the SP SDK.** |
| 340 | 340 | `void AddShaderComboInformation( const ShaderComboSemantics_t *pSemantics )` | **Added for Black Mesa.** |

## IShaderDevice

- **Version name:** `ShaderDevice001`
- **Declared in:** [public/shaderapi/IShaderDevice.h](../../public/shaderapi/IShaderDevice.h#L187)
- **Provided by:** `CShaderAPIDx8` in [materialsystem/shaderapidx9/shaderapidx8.cpp](../../materialsystem/shaderapidx9/shaderapidx8.cpp#L2017)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void ReleaseResources()` |  |
| 1 | 1 | `void ReacquireResources()` |  |
| 2 | 2 | `ImageFormat GetBackBufferFormat() const` | returns the backbuffer format and dimensions |
| 3 | 3 | `void GetBackBufferDimensions( int& width, int& height ) const` |  |
| 4 | 4 | `int GetCurrentAdapter() const` | Returns the current adapter in use |
| 5 | 5 | `bool IsUsingGraphics() const` | Are we using graphics? |
| 6 | 6 | `void SpewDriverInfo() const` | Use this to spew information about the 3D layer |
| 7 | 7 | `int StencilBufferBits() const` | What's the bit depth of the stencil buffer? |
| 8 | 8 | `bool IsAAEnabled() const` | Are we using a mode that uses MSAA |
| 9 | 9 | `void Present()` | Does a page flip |
| 10 | 10 | `void GetWindowSize( int &nWidth, int &nHeight ) const` | Returns the window size |
| 11 | 11 | `void SetHardwareGammaRamp( float fGamma, float fGammaTVRangeMin, float fGammaTVRangeMax, float fGammaTVExponent, bool bTVEnabled )` | Gamma ramp control |
| 12 | 12 | `bool AddView( void* hWnd )` | Creates/ destroys a child window |
| 13 | 13 | `void RemoveView( void* hWnd )` |  |
| 14 | 14 | `void SetView( void* hWnd )` | Activates a view |
| 15 | 15 | `IShaderBuffer* CompileShader( const char *pProgram, size_t nBufLen, const char *pShaderVersion )` | Shader compilation |
| 16 | 16 | `VertexShaderHandle_t CreateVertexShader( IShaderBuffer* pShaderBuffer )` | Shader creation, destruction |
| 17 | 17 | `void DestroyVertexShader( VertexShaderHandle_t hShader )` |  |
| 18 | 18 | `GeometryShaderHandle_t CreateGeometryShader( IShaderBuffer* pShaderBuffer )` |  |
| 19 | 19 | `void DestroyGeometryShader( GeometryShaderHandle_t hShader )` |  |
| 20 | 20 | `PixelShaderHandle_t CreatePixelShader( IShaderBuffer* pShaderBuffer )` |  |
| 21 | 21 | `void DestroyPixelShader( PixelShaderHandle_t hShader )` |  |
| 22 | 22 | `IMesh* CreateStaticMesh( VertexFormat_t vertexFormat, const char *pTextureBudgetGroup, IMaterial * pMaterial = NULL )` | NOTE: Deprecated!! Use CreateVertexBuffer/CreateIndexBuffer instead Creates/destroys Mesh |
| 23 | 23 | `void DestroyStaticMesh( IMesh* mesh )` |  |
| 24 | 24 | `IVertexBuffer *CreateVertexBuffer( ShaderBufferType_t type, VertexFormat_t fmt, int nVertexCount, const char *pBudgetGroup )` | Creates/destroys static vertex + index buffers |
| 25 | 25 | `void DestroyVertexBuffer( IVertexBuffer *pVertexBuffer )` |  |
| 26 | 26 | `IIndexBuffer *CreateIndexBuffer( ShaderBufferType_t bufferType, MaterialIndexFormat_t fmt, int nIndexCount, const char *pBudgetGroup )` |  |
| 27 | 27 | `void DestroyIndexBuffer( IIndexBuffer *pIndexBuffer )` |  |
| 28 | 28 | `IVertexBuffer *GetDynamicVertexBuffer( int nStreamID, VertexFormat_t vertexFormat, bool bBuffered = true )` | Do we need to specify the stream here in the case of locking multiple dynamic VBs on different streams? |
| 29 | 29 | `IIndexBuffer *GetDynamicIndexBuffer( MaterialIndexFormat_t fmt, bool bBuffered = true )` |  |
| 30 | 30 | `void EnableNonInteractiveMode( MaterialNonInteractiveMode_t mode, ShaderNonInteractiveInfo_t *pInfo = NULL )` | A special path used to tick the front buffer while loading on the 360 |
| 31 | 31 | `void RefreshFrontBufferNonInteractive( )` |  |
| 32 | 32 | `void HandleThreadEvent( uint32 threadEvent )` |  |
| 33 | – | `void DoStartupShaderPreloading( void )` |  |
| 34 | 33 | `char *GetDisplayDeviceName()` |  |

## IShaderDeviceMgr

- **Version name:** `ShaderDeviceMgr001`
- **Declared in:** [public/shaderapi/IShaderDevice.h](../../public/shaderapi/IShaderDevice.h#L147)
- **Provided by:** `CShaderDeviceMgrDx8` in [materialsystem/shaderapidx9/shaderdevicedx8.cpp](../../materialsystem/shaderapidx9/shaderdevicedx8.cpp#L83)

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | `const AppSystemInfo_t* GetDependencies()` | From `IAppSystem`. Returns all dependent libraries |
| 6 | `AppSystemTier_t GetTier()` | From `IAppSystem`. Returns the tier |
| 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | From `IAppSystem`. Reconnect to a particular interface |
| 8 | `int GetAdapterCount() const` |  |
| 9 | `void GetAdapterInfo( int nAdapter, MaterialAdapterInfo_t& info ) const` | Returns info about each adapter |
| 10 | `bool GetRecommendedConfigurationInfo( int nAdapter, int nDXLevel, KeyValues *pConfiguration )` | Gets recommended congifuration for a particular adapter at a particular dx level |
| 11 | `int GetModeCount( int nAdapter ) const` | Returns the number of modes |
| 12 | `void GetModeInfo( ShaderDisplayMode_t* pInfo, int nAdapter, int nMode ) const` | Returns mode information.. |
| 13 | `void GetCurrentModeInfo( ShaderDisplayMode_t* pInfo, int nAdapter ) const` | Returns the current mode info for the requested adapter |
| 14 | `bool SetAdapter( int nAdapter, int nFlags )` | Initialization, shutdown |
| 15 | `CreateInterfaceFn SetMode( void *hWnd, int nAdapter, const ShaderDeviceInfo_t& mode )` | Sets the mode Use the returned factory to get at an IShaderDevice and an IShaderRender and any other interfaces we decide to create. A returned factory of NULL indicates the mode was not set properly. |
| 16 | `void AddModeChangeCallback( ShaderModeChangeCallbackFunc_t func )` | Installs a callback to get called |
| 17 | `void RemoveModeChangeCallback( ShaderModeChangeCallbackFunc_t func )` |  |

## IShaderShadow

the shader API interface (methods called from shaders)

- **Version name:** `ShaderShadow010`
- **Declared in:** [public/shaderapi/ishadershadow.h](../../public/shaderapi/ishadershadow.h#L245)
- **Provided by:** `CShaderShadowDX8` in [materialsystem/shaderapidx9/shadershadowdx8.cpp](../../materialsystem/shaderapidx9/shadershadowdx8.cpp#L200)
- **Only in the SP SDK:** `EnableStencil`, `StencilFunc`, `StencilPassOp`, `StencilFailOp`, `StencilDepthFailOp`, `StencilReference`, `StencilMask`, `StencilWriteMask`, `EnableConstantColor`, `EnableLighting`, `EnableSpecular`, `EnableVertexBlend`, `OverbrightValue`, `EnableTexGen`, `TexGen`, `EnableCustomPixelPipe`, `CustomTextureStages`, `CustomTextureOperation`, `DrawFlags`, `EnableAlphaPipe`, `EnableConstantAlpha`, `EnableVertexAlpha`, `EnableTextureAlpha`, `SetDiffuseMaterialSource`
- **Reordered:** some functions in both versions are in a different order here

| # | Function | Notes |
|--:|---|---|
| 0 | `void SetDefaultState()` |  |
| 1 | `void DepthFunc( ShaderDepthFunc_t depthFunc )` | Methods related to depth buffering |
| 2 | `void EnableDepthWrites( bool bEnable )` |  |
| 3 | `void EnableDepthTest( bool bEnable )` |  |
| 4 | `void EnablePolyOffset( PolygonOffsetMode_t nOffsetMode )` |  |
| 5 | `void EnableColorWrites( bool bEnable )` | Suppresses/activates color writing |
| 6 | `void EnableAlphaWrites( bool bEnable )` |  |
| 7 | `void EnableBlending( bool bEnable )` | Methods related to alpha blending |
| 8 | `void BlendFunc( ShaderBlendFactor_t srcFactor, ShaderBlendFactor_t dstFactor )` |  |
| 9 | `void EnableBlendingSeparateAlpha( bool bEnable )` | GR - Separate alpha blending |
| 10 | `void BlendFuncSeparateAlpha( ShaderBlendFactor_t srcFactor, ShaderBlendFactor_t dstFactor )` |  |
| 11 | `void EnableAlphaTest( bool bEnable )` | Alpha testing |
| 12 | `void AlphaFunc( ShaderAlphaFunc_t alphaFunc, float alphaRef )` |  |
| 13 | `void PolyMode( ShaderPolyModeFace_t face, ShaderPolyMode_t polyMode )` | Wireframe/filled polygons |
| 14 | `void EnableCulling( bool bEnable )` | Back face culling |
| 15 | `void VertexShaderVertexFormat( unsigned int nFlags, int nTexCoordCount, int* pTexCoordDimensions, int nUserDataSize )` | Indicates the vertex format for use with a vertex shader The flags to pass in here come from the VertexFormatFlags_t enum If pTexCoordDimensions is *not* specified, we assume all coordinates are 2-dimensional |
| 16 | `void SetVertexShader( const char* pFileName, int nStaticVshIndex )` | Pixel and vertex shader methods |
| 17 | `void SetPixelShader( const char* pFileName, int nStaticPshIndex = 0 )` |  |
| 18 | `void EnableSRGBWrite( bool bEnable )` | Convert from linear to gamma color space on writes to frame buffer. |
| 19 | `void EnableSRGBRead( Sampler_t sampler, bool bEnable )` | Convert from gamma to linear on texture fetch. |
| 20 | `void EnableTexture( Sampler_t sampler, bool bEnable )` |  |
| 21 | `void FogMode( ShaderFogMode_t fogMode )` |  |
| 22 | `void SetMorphFormat( MorphFormat_t flags )` | Indicates the morph format for use with a vertex shader The flags to pass in here come from the MorphFormatFlags_t enum |
| 23 | `void DisableFogGammaCorrection( bool bDisable )` | some blending modes won't work properly with corrected fog |
| 24 | `void EnableAlphaToCoverage( bool bEnable )` | Alpha to coverage |
| 25 | `void SetShadowDepthFiltering( Sampler_t stage )` | Shadow map filtering |
| 26 | `void BlendOp( ShaderBlendOp_t blendOp )` | More alpha blending state |
| 27 | `void BlendOpSeparateAlpha( ShaderBlendOp_t blendOp )` |  |
| 28 | `float GetLightMapScaleFactor( void ) const` | **Added for Black Mesa.** |

## IVBAllocTracker

Interface to the VB mem alloc tracker

- **Version name:** `VBAllocTracker001`
- **Declared in:** [public/materialsystem/ivballoctracker.h](../../public/materialsystem/ivballoctracker.h#L24)
- **Provided by:** `CVBAllocTracker` in [materialsystem/shaderapidx9/cvballoctracker.cpp](../../materialsystem/shaderapidx9/cvballoctracker.cpp#L226)

| # | Function | Notes |
|--:|---|---|
| 0 | `void CountVB( void * buffer, bool isDynamic, int bufferSize, int vertexSize, VertexFormat_t fmt )` |  |
| 1 | `void UnCountVB( void * buffer )` | This should be called wherever VertexBuffers are freed |
| 2 | `bool TrackMeshAllocations( const char * allocatorName )` | Track mesh allocations (set this before an allocation, clear it after) |

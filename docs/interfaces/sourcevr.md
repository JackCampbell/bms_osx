# sourcevr

Interfaces provided by `sourcevr.dll` on Windows and `sourcevr.so` on Linux. [Back to the index](README.md).

## ISourceVirtualReality

- **Version name:** `SourceVirtualReality001`
- **Declared in:** [public/sourcevr/isourcevirtualreality.h](../../public/sourcevr/isourcevirtualreality.h#L50)
- **Provided by:** `CSourceVirtualReality` in [sourcevr/sourcevirtualreality.cpp](../../sourcevr/sourcevirtualreality.cpp#L21)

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
| 8 | 8 | `~ISourceVirtualReality()` |  |
| 10 | 9 | `bool ShouldRunInVR()` | Returns true if the game should run in VR mode |
| 11 | 10 | `bool IsHmdConnected()` | Returns true if there is a compatible HMD connected |
| 12 | 11 | `void GetViewportBounds( VREye eEye, int *pnX, int *pnY, int *pnWidth, int *pnHeight )` | The size and position of the viewport for the specified eye |
| 13 | 12 | `bool DoDistortionProcessing ( VREye eEye )` | Performs the distortion post-processing. |
| 14 | 13 | `bool CompositeHud ( VREye eEye, float ndcHudBounds[4], bool bDoUndistort, bool bBlackout, bool bTranslucent )` | Composites the HUD directly onto the backbuffer / render target, including undistort. |
| 15 | 14 | `VMatrix GetMideyePose()` | returns the pose relative to the zero point |
| 16 | 15 | `bool SampleTrackingState ( float PlayerGameFov, float fPredictionSeconds )` | All-in-one interfaces (they call GetCameraPoseZeroFromCurrent) Grabs the current tracking data and sets up state for the Override* calls. |
| 17 | 16 | `bool GetDisplayBounds( VRRect_t *pRect )` | Passes back the bounds of the window that the game should create. This might span two displays if we're dealing with a two-input display. Returns true if the bounds were set. |
| 18 | 17 | `bool GetEyeProjectionMatrix ( VMatrix *pResult, VREye, float zNear, float zFar, float fovScale )` | Computes and returns the projection matrix for the eye |
| 19 | 18 | `VMatrix GetMidEyeFromEye( VREye eEye )` | Returns the transform from the mid-eye to the specified eye. Multiply this by the tweaked (for mouse rotation and WASD translation) mideye position to get the view matrix. This matrix takes the user's IPD into account. |
| 20 | 19 | `int GetVRModeAdapter()` | returns the adapter index to use for VR mode |
| 21 | 20 | `bool WillDriftInYaw()` |  |
| 22 | 21 | `void CreateRenderTargets( IMaterialSystem *pMaterialSystem )` | Sets up the pre-distortion render targets. |
| 23 | 22 | `void ShutdownRenderTargets()` |  |
| 24 | 23 | `ITexture *GetRenderTarget( VREye eEye, EWhichRenderTarget eWhich )` | fetches the render target for the specified eye |
| 25 | 24 | `void GetRenderTargetFrameBufferDimensions( int & nWidth, int & nHeight )` | Returns the (possibly overridden) framebuffer size for render target sizing. |
| 26 | 25 | `bool Activate()` | Enter/leave VR mode |
| 27 | 26 | `void Deactivate()` |  |
| 28 | 27 | `bool ShouldForceVRMode()` |  |
| 29 | 28 | `void SetShouldForceVRMode()` |  |

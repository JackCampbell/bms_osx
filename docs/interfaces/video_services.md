# video_services

Interfaces provided by `video_services.dll` on Windows and `video_services.so` on Linux. [Back to the index](README.md).

## IVideoServices

- **Version name:** `IVideoServices002`
- **Declared in:** [public/video/ivideoservices.h](../../public/video/ivideoservices.h#L487)
- **Provided by:** `CValveVideoServices` in [video/videoservices.cpp](../../video/videoservices.cpp#L98)

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | `const AppSystemInfo_t* GetDependencies()` | **Added for Black Mesa.** From `IAppSystem`. Returns all dependent libraries |
| 6 | `AppSystemTier_t GetTier()` | **Added for Black Mesa.** From `IAppSystem`. Returns the tier |
| 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | **Added for Black Mesa.** From `IAppSystem`. Reconnect to a particular interface |
| 8 | `int GetAvailableVideoSystemCount()` |  |
| 9 | `VideoSystem_t GetAvailableVideoSystem( int n )` |  |
| 10 | `bool IsVideoSystemAvailable( VideoSystem_t videoSystem )` |  |
| 11 | `VideoSystemStatus_t GetVideoSystemStatus( VideoSystem_t videoSystem )` |  |
| 12 | `VideoSystemFeature_t GetVideoSystemFeatures( VideoSystem_t videoSystem )` |  |
| 13 | `const char *GetVideoSystemName( VideoSystem_t videoSystem )` |  |
| 14 | `VideoSystem_t FindNextSystemWithFeature( VideoSystemFeature_t features, VideoSystem_t startAfter = VideoSystem::NONE )` |  |
| 15 | `VideoResult_t GetLastResult()` |  |
| 16 | `int GetSupportedFileExtensionCount( VideoSystem_t videoSystem )` | deal with video file extensions and video system mappings |
| 17 | `const char *GetSupportedFileExtension( VideoSystem_t videoSystem, int extNum = 0 )` |  |
| 18 | `VideoSystemFeature_t GetSupportedFileExtensionFeatures( VideoSystem_t videoSystem, int extNum = 0 )` |  |
| 19 | `VideoSystem_t LocateVideoSystemForPlayingFile( const char *pFileName, VideoSystemFeature_t playMode = VideoSystemFeature::PLAY_VIDEO_FILE_IN_MATERIAL )` |  |
| 20 | `VideoResult_t LocatePlayableVideoFile( const char *pSearchFileName, const char *pPathID, VideoSystem_t *pPlaybackSystem, char *pPlaybackFileName, int fileNameMaxLen, VideoSystemFeature_t playMode = VideoSystemFeature::FULL_PLAYBACK )` |  |
| 21 | `IVideoMaterial *CreateVideoMaterial( const char *pMaterialName, const char *pVideoFileName, const char *pPathID = nullptr, VideoPlaybackFlags_t playbackFlags = VideoPlaybackFlags::DEFAULT_MATERIAL_OPTIONS, VideoSystem_t videoSystem = VideoSystem::DETERMINE_FROM_FILE_EXTENSION, bool PlayAlternateIfNotAvailable = true )` | Create/destroy a video material |
| 22 | `VideoResult_t DestroyVideoMaterial( IVideoMaterial* pVideoMaterial )` |  |
| 23 | `int GetUniqueMaterialID()` |  |
| 24 | `VideoResult_t IsRecordCodecAvailable( VideoSystem_t videoSystem, VideoEncodeCodec_t codec )` | Create/destroy a video encoder |
| 25 | `IVideoRecorder *CreateVideoRecorder( VideoSystem_t videoSystem )` |  |
| 26 | `VideoResult_t DestroyVideoRecorder( IVideoRecorder *pVideoRecorder )` |  |
| 27 | `VideoResult_t PlayVideoFileFullScreen( const char *pFileName, const char *pPathID, void *mainWindow, int windowWidth, int windowHeight, int desktopWidth, int desktopHeight, bool windowed, float forcedMinTime, VideoPlaybackFlags_t playbackFlags = VideoPlaybackFlags::DEFAULT_FULLSCREEN_OPTIONS, VideoSystem_t videoSystem = VideoSystem::DETERMINE_FROM_FILE_EXTENSION, bool PlayAlternateIfNotAvailable = true )` | Plays a given video file until it completes or the user presses ESC, SPACE, or ENTER |
| 28 | `VideoResult_t SoundDeviceCommand( VideoSoundDeviceOperation_t operation, void *pDevice = nullptr, void *pData = nullptr, VideoSystem_t videoSystem = VideoSystem::ALL_VIDEO_SYSTEMS )` | Sets the sound devices that the video will decode to |
| 29 | `const wchar_t *GetCodecName( VideoEncodeCodec_t nCodec )` | Get the (localized) name of a codec as a string |

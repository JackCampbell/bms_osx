#ifndef IPROXYUIENGINECLIENT_H
#define IPROXYUIENGINECLIENT_H

// What the menu can ask of the game. The client implements it (game/client/bms/init_0275_bms_ui_controllerinfo.cpp) and
// QML reaches it through BlackMesaUIEngineClient. Slot order is shared by both libraries: only add at the end.
// Functions with a pCount are called twice: with a null array to get the count, then with an array of that size.

#ifndef MAX_PATH
#define MAX_PATH 260
#endif

typedef unsigned long long ProxyUIUInt64;

struct ProxyUIVector3D
{
	ProxyUIVector3D() = default;
	ProxyUIVector3D( float x, float y, float z ) : x( x ), y( y ), z( z ) {}

	float x;
	float y;
	float z;
};

struct ProxyUIVideoModeDescription
{
#if defined( _WIN32 ) && defined( _M_IX86 )
	int width = 0;
	int height = 0;
	int bitsPerPixel = 0;
	int refreshRate = 0;
#else
	int width;
	int height;
	int bitsPerPixel;
	int refreshRate;
#endif
};

struct ProxyUIMultiplayerModel
{
	char name[64];
	char model[64];										// key in scripts/playermodel_manifest.txt, not a .mdl path
	int skins = 1;										// number of skins in the available list; the chosen skin in GetCurrentMultiplayerModel
};

struct ProxyUISaveEntry
{
	char fileName[128];
	char comment[128];
	char map[128];
	char chapter[128];									// first word of comment
	int elapsedSeconds;
	unsigned int dateCreated;
	unsigned int fileSize;
	int skillLevel;
	int skillPuzzleLevel;
};

struct ProxyUIAchievementEntry
{
	char name[128];
	int count;
	int goal;
	bool isAchieved;
	bool shouldHideUntilAchieved;
};

struct ProxyUIDlcEntry
{
	unsigned int appId;
	char name[128];
	bool isOwned;
	bool isInstalled;
};

struct ProxyUIWorkshopItem
{
	ProxyUIUInt64 id;
	char title[129];
	bool isMounted;
};

struct ProxyUIModEntry
{
	ProxyUIUInt64 workshopId;
	char title[128];
	char developer[128];
	char gameDirectory[MAX_PATH];
	bool isLocal;
	bool isActive;
};

// Steam's gameserveritem_t, as BlackMesaUIInstance::onMatchmakingServerResponded reads it (sizeof 0x2a0)
struct ProxyUIServerEntry
{
	char name[128];
	char map[128];
	char gameDirectory[128];
	char gameDescription[128];
	char connectionAddressString[128];
	unsigned int steamApplicationId;
	int ping;
	int playersOnServerCurrently;
	int playersOnServerMaximum;
	int botsOnServerCurrently;
	bool isPasswordProtected;
	bool isSecure;
	unsigned int lastPlayed;
	unsigned short queryPort;
	bool isResponding;
};

class IProxyUIEngineClient
{
public:
	virtual ~IProxyUIEngineClient() {}

	virtual void ExecuteServerCommand( const char *pCommandString ) = 0;
	virtual void ExecuteClientCommand( const char *pCommandString ) = 0;
	virtual void ExecuteClientCommandUnrestricted( const char *pCommandString ) = 0;
	virtual bool IsInGame() = 0;
	virtual bool IsInMultiplayerMode() = 0;
	virtual bool IsLevelMainMenuBackground() = 0;
	// Returns the previous lock value: the exchange happened if it equals nComparand
	virtual unsigned int CompareExchangeShareableTextureLock( unsigned int nExchange, unsigned int nComparand ) = 0;
	virtual unsigned int LoadShareableTextureLock() = 0;
	virtual void WriteHostMultiplayerSettings() = 0;	// replaces cfg/server.cfg
	virtual void GetAvailableMultiplayerModels( int *pCount, ProxyUIMultiplayerModel *pModels ) = 0;
	virtual void GetCurrentMultiplayerModel( ProxyUIMultiplayerModel *pModel ) = 0;
	virtual int GetMultiplayerModelSkins( const char *pModel ) = 0;
	virtual void SetCurrentMultiplayerModel( const char *pModel, int nSkin ) = 0;
	virtual int GetMaxClients() = 0;
	virtual const char *GetGameDirectory() = 0;
	virtual void GetChapterName( char *pBuffer, int nBufferSize ) = 0;
	virtual void GetMainMenuBackgroundName( char *pBuffer, int nBufferSize ) = 0;
	virtual const char *GetLevelName() = 0;
	virtual const char *GetLevelNameShort() = 0;
	virtual int GetLevelVersion() = 0;
	virtual const char *KeyLookupBinding( const char *pBinding ) = 0;
	virtual void KeyLookupBindingList( const char *pBinding, char *pBuffer, int nBufferSize ) = 0;
	virtual const char *KeyLookupBindingExact( const char *pBinding ) = 0;
	virtual void KeyLookupBindingListExact( const char *pBinding, char *pBuffer, int nBufferSize ) = 0;
	virtual const char *KeyBindingForKey( int nButtonCode ) = 0;
	virtual const char *KeyButtonCodeToString( int nButtonCode ) = 0;
	virtual int KeyButtonStringToCode( const char *pButtonString ) = 0;
	virtual void RequestKeyCapture() = 0;
	virtual int GetEngineBuildNumber() = 0;
	virtual const char *GetProductVersionString() = 0;
	virtual int GetClientVersion() = 0;
	virtual bool IsWindowedMode() = 0;
	virtual bool IsWindowedBorderlessMode() = 0;
	virtual void ListVideoModes( int *pCount, ProxyUIVideoModeDescription *pModes ) = 0;
	virtual void PlaySoundEffect( const char *pSoundName ) = 0;	// a .wav path under sound/, not a sound script name
	virtual int PlayAmbientSound( const char *pSoundName, float flVolume ) = 0;
	virtual bool IsSoundStillPlaying( int nSoundId ) = 0;
	virtual void StopSoundById( int nSoundId ) = 0;
	virtual void SetVolumeById( int nSoundId, float flVolume ) = 0;
	virtual void StopAllAmbientSounds() = 0;
	virtual const char *GetLocalizedString( const char *pStringId ) = 0;
	virtual int ReadFile( void *pOutput, int nSize, void *hFile ) = 0;
	virtual int WriteFile( const void *pInput, int nSize, void *hFile ) = 0;
	virtual void *OpenFile( const char *pFileName, const char *pOptions, const char *pPathID ) = 0;
	virtual void CloseFile( void *hFile ) = 0;
	virtual void SeekFile( void *hFile, int nPosition, int nSeekType ) = 0;
	virtual unsigned int TellFile( void *hFile ) = 0;
	virtual unsigned int SizeFile( void *hFile ) = 0;
	virtual void FlushFile( void *hFile ) = 0;
	virtual bool IsDirectory( const char *pFileName, const char *pPathID ) = 0;
	virtual void ListDirectoryEntries( const char *pWildCard, char *pBuffer, int nBufferSize, const char *pPathID ) = 0;
	virtual float GetConsoleVariableAsFloat( const char *pName ) = 0;
	virtual int GetConsoleVariableAsInt( const char *pName ) = 0;
	virtual bool GetConsoleVariableAsBoolean( const char *pName ) = 0;
	virtual ProxyUIVector3D GetConsoleVariableAsVector( const char *pName ) = 0;
	virtual const char *GetConsoleVariableAsString( const char *pName ) = 0;
	virtual void SetConsoleVariableAsFloat( const char *pName, float flValue ) = 0;
	virtual void SetConsoleVariableAsInt( const char *pName, int nValue ) = 0;
	virtual void SetConsoleVariableAsBoolean( const char *pName, bool bValue ) = 0;
	virtual void SetConsoleVariableAsVector( const char *pName, const ProxyUIVector3D &value ) = 0;
	virtual void SetConsoleVariableAsString( const char *pName, const char *pValue ) = 0;
	virtual void ListConsoleAutocompleteEntries( const char *pPartialCommand, char *pBuffer, int nBufferSize ) = 0;
	virtual void ListConsoleSuggestions( const char *pCommand, const char *pPartialArgument, char *pBuffer, int nBufferSize ) = 0;
	virtual void LoadVTFImage( const char *pFileName, int *pWidth, int *pHeight, unsigned char *pData ) = 0;
	virtual void LoadTGAImage( const char *pFileName, int *pWidth, int *pHeight, unsigned char *pData ) = 0;
	virtual void GrabInputForGameUI() = 0;
	virtual void ReleaseInputFromGameUI() = 0;
	virtual bool ShouldUpdateProgressBar() = 0;
	virtual void SetShouldUpdateProgressBar( bool bUpdate ) = 0;
	virtual bool GetRootPanelVisibility() = 0;
	virtual void SetRootPanelVisibility( bool bVisible ) = 0;
	virtual void ListSaveEntries( int *pCount, ProxyUISaveEntry *pEntries ) = 0;
	virtual bool RemoveSaveEntry( const char *pSaveEntryName ) = 0;
	virtual void ActivateSteamOverlay( const char *pDialogName ) = 0;
	virtual void ActivateSteamOverlayToWebPage( const char *pURL ) = 0;
	virtual void MatchmakingCancelQuery( void *hQuery ) = 0;
	virtual void *RequestFavoritesServerList() = 0;
	virtual void *RequestFriendsServerList() = 0;
	virtual void *RequestHistoryServerList() = 0;
	virtual void *RequestInternetServerList() = 0;
	virtual void *RequestLANServerList() = 0;
	virtual void *RequestSpectatorServerList() = 0;
	virtual int GetSteamApplicationId() = 0;
	virtual void ListAchievementEntries( int *pCount, ProxyUIAchievementEntry *pEntries ) = 0;
	virtual const char *GetControllerType() = 0;
	virtual void ListDlcEntries( int *pCount, ProxyUIDlcEntry *pEntries ) = 0;
	virtual void ShowCharacterPreview( const char *pModel, int nSkin, float flYaw, int x, int y, int w, int h ) = 0;
	virtual void HideCharacterPreview() = 0;
	virtual void SendMessage( const char *pMessage ) = 0;
	virtual ProxyUIUInt64 GetWorkshopItemIdForFile( const char *pFileName, const char *pPathID ) = 0;
	virtual void ListWorkshopItems( int *pCount, ProxyUIWorkshopItem *pItems ) = 0;
	virtual void ListModEntries( int *pCount, ProxyUIModEntry *pEntries ) = 0;
};

#endif // IPROXYUIENGINECLIENT_H

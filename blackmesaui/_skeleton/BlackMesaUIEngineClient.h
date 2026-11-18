// BlackMesaUIEngineClient: skeleton generated from retail BlackMesaUI.so (build 26713286) by
// devtools/bytematch/bms/ui/bmui_skeleton.py. Return types are unknown (Itanium names omit them).
// sizeof 60 (operator new), bases: QObject @0

class BlackMesaUIEngineClient : public QObject
{
	Q_OBJECT
public:
	// vtable 0 (offset_to_top 0), 13 slots
	//  [0] BlackMesaUIEngineClient::metaObject() const
	//  [1] BlackMesaUIEngineClient::qt_metacast(char const*)
	//  [2] BlackMesaUIEngineClient::qt_metacall(QMetaObject::Call, int, void**)
	//  [3] BlackMesaUIEngineClient::~BlackMesaUIEngineClient()
	//  [4] BlackMesaUIEngineClient::~BlackMesaUIEngineClient()
	//  [5] import
	//  [6] import
	//  [7] import
	//  [8] import
	//  [9] import
	//  [10] import
	//  [11] import
	//  [12] import
Q_SIGNALS:
	void isInGameChanged(bool const&);	// 0x2f8c0 74 B
	void isInMultiplayerModeChanged(bool const&);	// 0x2f910 74 B
	void isLevelMainMenuBackgroundChanged(bool const&);	// 0x2f960 74 B
	void maxClientsChanged(int const&);	// 0x2f9b0 74 B
	void gameDirectoryChanged(QString const&);	// 0x2fa00 74 B
	void chapterNameChanged(QString const&);	// 0x2fa50 74 B
	void mainMenuBackgroundNameChanged(QString const&);	// 0x2faa0 74 B
	void levelNameChanged(QString const&);	// 0x2faf0 74 B
	void levelNameShortChanged(QString const&);	// 0x2fb40 74 B
	void levelVersionChanged(int const&);	// 0x2fb90 74 B
	void engineBuildNumberChanged(int const&);	// 0x2fbe0 74 B
	void productVersionStringChanged(QString const&);	// 0x2fc30 74 B
	void clientVersionChanged(int const&);	// 0x2fc80 74 B
	void isWindowedModeChanged(bool const&);	// 0x2fcd0 74 B
	void isWindowedBorderlessModeChanged(bool const&);	// 0x2fd20 74 B
	void steamApplicationIdChanged(int const&);	// 0x2fd70 74 B
	void currentSceneNameChanged(QString const&);	// 0x2fdc0 74 B
	void currentScenePathChanged(QString const&);	// 0x2fe10 74 B
	void controllerTypeChanged(QString const&);	// 0x2fe60 74 B
	void shouldUpdateProgressBarChanged(bool const&);	// 0x2feb0 74 B
	void rootPanelVisibilityChanged(bool const&);	// 0x2ff00 74 B
	void levelLoadingStarted(QString const&, bool, bool);	// 0x2ff50 106 B
	void levelLoadingFinished(bool, QString const&, QString const&);	// 0x2ffc0 98 B
	void disconnectedFromServer();	// 0x30030 58 B
	void updateProgressValue(float, QString const&);	// 0x30070 82 B
	void gameUIActived();	// 0x300d0 58 B
	void gameUIHidden();	// 0x30110 58 B
	void keyCaptured(BlackMesaUIEngineClient::KeyCode);	// 0x30150 74 B
	void gameConsoleActived();	// 0x301a0 58 B
	void gameConsoleHidden();	// 0x301e0 58 B
	void gameConsoleCleared();	// 0x30220 58 B
	void gameConsoleMessagesReceived(QList<QVariant> const&);	// 0x30260 74 B
	void matchmakingServerResponded(QMap<QString, QVariant> const&, QString const&);	// 0x302b0 82 B
	void matchmakingQueryCompleted(QString const&);	// 0x30310 74 B
	void navigationSourceChanged(unsigned int);	// 0x30360 74 B
	void messageReceived(QMap<QString, QVariant> const&);	// 0x303b0 74 B
public:
	/*ret*/ updateSimpleProperties();	// 0x1ee80 2 B
	/*ret*/ listCampaignEntries()::'lambda0'(QJsonValue const&, QJsonValue const&)::operator()(QJsonValue const&, QJsonValue const&) const (.isra.34);	// 0x1eff0 235 B
	/*ret*/ executeServerCommand(QString const&);	// 0x1fe10 182 B
	/*ret*/ executeClientCommand(QString const&);	// 0x1fed0 182 B
	/*ret*/ executeClientCommandUnrestricted(QString const&);	// 0x1ff90 182 B
	/*ret*/ writeHostMultiplayerSettings();	// 0x20050 22 B
	/*ret*/ getCurrentMultiplayerModelSkins(QString const&);	// 0x20070 168 B
	/*ret*/ setCurrentMultiplayerModel(QString const&, int);	// 0x20120 170 B
	/*ret*/ showCharacterPreview(QString const&, int, double, QRectF const&);	// 0x201d0 599 B
	/*ret*/ hideCharacterPreview();	// 0x20430 25 B
	/*ret*/ sendMessage(QMap<QString, QVariant> const&);	// 0x20450 249 B
	/*ret*/ keyLookupBinding(QString const&);	// 0x20550 215 B
	/*ret*/ keyLookupBindingList(QString const&);	// 0x20630 390 B
	/*ret*/ keyLookupBindingExact(QString const&);	// 0x207c0 215 B
	/*ret*/ keyLookupBindingListExact(QString const&);	// 0x208a0 390 B
	/*ret*/ keyBindingForKey(BlackMesaUIEngineClient::KeyCode);	// 0x20a30 88 B
	/*ret*/ keyButtonCodeToString(BlackMesaUIEngineClient::KeyCode);	// 0x20a90 88 B
	/*ret*/ keyButtonStringToCode(QString const&);	// 0x20af0 168 B
	/*ret*/ requestKeyCapture();	// 0x20ba0 22 B
	/*ret*/ playSoundEffect(QString const&);	// 0x20bc0 162 B
	/*ret*/ playAmbientSound(QString const&, float);	// 0x20c70 176 B
	/*ret*/ isSoundStillPlaying(int) const;	// 0x20d20 33 B
	/*ret*/ stopSoundById(int);	// 0x20d50 33 B
	/*ret*/ setVolumeById(int, float);	// 0x20d80 41 B
	/*ret*/ stopAllAmbientSounds();	// 0x20db0 25 B
	/*ret*/ getLocalizedString(QString const&) const;	// 0x20dd0 331 B
	/*ret*/ isDirectory(QString const&, QString const&) const;	// 0x20f20 289 B
	/*ret*/ fileExists(QString const&, QString const&) const;	// 0x21050 310 B
	/*ret*/ listDirectoryEntries(QString const&, QString const&);	// 0x21190 446 B
	/*ret*/ getConsoleVariableAsFloat(QString const&) const;	// 0x21350 168 B
	/*ret*/ getConsoleVariableAsInt(QString const&) const;	// 0x21400 168 B
	/*ret*/ getConsoleVariableAsBoolean(QString const&) const;	// 0x214b0 168 B
	/*ret*/ getConsoleVariableAsVector(QString const&) const;	// 0x21560 196 B
	/*ret*/ getConsoleVariableAsString(QString const&) const;	// 0x21630 196 B
	/*ret*/ setConsoleVariableAsFloat(QString const&, float);	// 0x21700 170 B
	/*ret*/ setConsoleVariableAsInt(QString const&, int);	// 0x217b0 170 B
	/*ret*/ setConsoleVariableAsBoolean(QString const&, bool);	// 0x21860 178 B
	/*ret*/ setConsoleVariableAsVector(QString const&, QVector3D const&);	// 0x21920 194 B
	/*ret*/ setConsoleVariableAsString(QString const&, QString const&);	// 0x219f0 275 B
	/*ret*/ listConsoleAutocompleteEntries(QString const&);	// 0x21b10 318 B
	/*ret*/ listConsoleSuggestions(QString const&, QString const&);	// 0x21c50 446 B
	/*ret*/ grabInputForGameUI();	// 0x21e10 25 B
	/*ret*/ releaseInputFromGameUI();	// 0x21e30 25 B
	/*ret*/ removeSaveEntry(QString const&);	// 0x21e50 168 B
	/*ret*/ activateSteamOverlay(QString const&);	// 0x21f00 162 B
	/*ret*/ activateSteamOverlayToWebPage(QString const&);	// 0x21fb0 162 B
	/*ret*/ matchmakingCancelQuery(QString const&);	// 0x22060 70 B
	/*ret*/ requestFavoritesServerList();	// 0x220b0 73 B
	/*ret*/ requestFriendsServerList();	// 0x22100 73 B
	/*ret*/ requestHistoryServerList();	// 0x22150 73 B
	/*ret*/ requestInternetServerList();	// 0x221a0 73 B
	/*ret*/ requestLANServerList();	// 0x221f0 73 B
	/*ret*/ requestSpectatorServerList();	// 0x22240 73 B
	/*ret*/ readAllText(QString const&, QString const&);	// 0x22290 770 B
	/*ret*/ updateInitializationProperties();	// 0x225a0 482 B
	/*ret*/ updateSessionProperties();	// 0x22790 1106 B
	/*ret*/ updateInterfaceProperties();	// 0x22bf0 110 B
	/*ret*/ updateInputProperties();	// 0x22c60 253 B
	/*ret*/ updateConfigurationProperties();	// 0x22d60 292 B
	/*ret*/ updateVideoProperties();	// 0x22e90 110 B
	/*ret*/ updateComplexProperties();	// 0x22f00 50 B
	/*ret*/ workshopPreviewSource(unsigned long long);	// 0x22f40 402 B
	virtual /*ret*/ ~BlackMesaUIEngineClient();	// 0x230e0 232 B
	virtual /*ret*/ ~BlackMesaUIEngineClient();	// 0x231d0 42 B
	/*ret*/ BlackMesaUIEngineClient(IProxyUIEngineClient*, QObject*);	// 0x23200 1478 B
	/*ret*/ spewConsoleMessages();	// 0x237d0 153 B
	/*ret*/ getAvailableMultiplayerModels();	// 0x23870 1173 B
	/*ret*/ getCurrentMultiplayerModel();	// 0x23d10 802 B
	/*ret*/ listVideoModes();	// 0x24040 1130 B
	/*ret*/ listSaveEntries();	// 0x244b0 2652 B
	/*ret*/ listAchievementEntries();	// 0x24f10 2662 B
	/*ret*/ listDlcEntries();	// 0x25980 2307 B
	/*ret*/ printConsoleMessage(QColor const&, QString const&);	// 0x26290 985 B
	/*ret*/ listWorkshopItems()::'lambda'(QVariant const&, QVariant const&)::operator()(QVariant const&, QVariant const&) const (.isra.87);	// 0x26670 529 B
	/*ret*/ listWorkshopMaps()::'lambda'(QVariant const&, QVariant const&)::operator()(QVariant const&, QVariant const&) const (.isra.88);	// 0x273b0 519 B
	/*ret*/ listModEntries();	// 0x280e0 1794 B
	/*ret*/ listWorkshopItems();	// 0x287f0 3503 B
	/*ret*/ listWorkshopMaps();	// 0x295a0 2867 B
	/*ret*/ listCampaignEntries();	// 0x2a8b0 3359 B
};

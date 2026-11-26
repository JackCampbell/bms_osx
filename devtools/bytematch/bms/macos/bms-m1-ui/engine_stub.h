#ifndef BMS_M1_UI_ENGINE_STUB_H
#define BMS_M1_UI_ENGINE_STUB_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector3D>
#include <QColor>
#include <QRectF>
#include <QJsonArray>

// Offscreen-test stand-in for CrowbarCollective.BlackMesaEngine. Methods return
// empty values so retail QML can instantiate without the engine.
class BlackMesaEngineStub : public QObject
{
	Q_OBJECT
	Q_PROPERTY(bool isInGame READ isInGame NOTIFY dummy)
	Q_PROPERTY(bool isInMultiplayerMode READ isInMultiplayerMode NOTIFY dummy)
	Q_PROPERTY(bool isLevelMainMenuBackground READ isLevelMainMenuBackground NOTIFY dummy)
	Q_PROPERTY(int maxClients READ maxClients NOTIFY dummy)
	Q_PROPERTY(QString gameDirectory READ gameDirectory NOTIFY dummy)
	Q_PROPERTY(QString chapterName READ chapterName NOTIFY dummy)
	Q_PROPERTY(QString mainMenuBackgroundName READ mainMenuBackgroundName NOTIFY dummy)
	Q_PROPERTY(QString levelName READ levelName NOTIFY dummy)
	Q_PROPERTY(QString levelNameShort READ levelNameShort NOTIFY dummy)
	Q_PROPERTY(int steamApplicationId READ steamApplicationId NOTIFY dummy)
	Q_PROPERTY(QString currentSceneName READ currentSceneName WRITE setCurrentSceneName NOTIFY dummy)
	Q_PROPERTY(QString currentScenePath READ currentScenePath WRITE setCurrentScenePath NOTIFY dummy)
	Q_PROPERTY(QString controllerType READ controllerType NOTIFY dummy)
	Q_PROPERTY(bool shouldUpdateProgressBar READ shouldUpdateProgressBar WRITE setShouldUpdateProgressBar NOTIFY dummy)
	Q_PROPERTY(bool rootPanelVisibility READ rootPanelVisibility WRITE setRootPanelVisibility NOTIFY dummy)
	Q_PROPERTY(bool isWindowedMode READ isWindowedMode NOTIFY dummy)
	Q_PROPERTY(bool isWindowedBorderlessMode READ isWindowedBorderlessMode NOTIFY dummy)

public:
	bool isInGame() const { return false; }
	bool isInMultiplayerMode() const { return false; }
	bool isLevelMainMenuBackground() const { return true; }
	int maxClients() const { return 1; }
	QString gameDirectory() const { return m_gameDir; }
	QString chapterName() const { return QString(); }
	QString mainMenuBackgroundName() const { return QStringLiteral("background01"); }
	QString levelName() const { return QString(); }
	QString levelNameShort() const { return QString(); }
	int steamApplicationId() const { return 362890; }
	QString currentSceneName() const { return m_sceneName; }
	QString currentScenePath() const { return m_scenePath; }
	QString controllerType() const { return QStringLiteral("none"); }
	bool shouldUpdateProgressBar() const { return false; }
	bool rootPanelVisibility() const { return true; }
	bool isWindowedMode() const { return true; }
	bool isWindowedBorderlessMode() const { return false; }
	void setCurrentSceneName(const QString &v) { m_sceneName = v; }
	void setCurrentScenePath(const QString &v) { m_scenePath = v; }
	void setShouldUpdateProgressBar(bool) {}
	void setRootPanelVisibility(bool) {}
	void setGameDirectory(const QString &v) { m_gameDir = v; }

	Q_INVOKABLE void executeServerCommand(const QString &) {}
	Q_INVOKABLE void executeClientCommand(const QString &) {}
	Q_INVOKABLE void executeClientCommandUnrestricted(const QString &) {}
	Q_INVOKABLE void writeHostMultiplayerSettings() {}
	Q_INVOKABLE QVariantList getAvailableMultiplayerModels() { return {}; }
	Q_INVOKABLE QVariantMap getCurrentMultiplayerModel() { return {}; }
	Q_INVOKABLE int getCurrentMultiplayerModelSkins(const QString &) { return 0; }
	Q_INVOKABLE void setCurrentMultiplayerModel(const QString &, int) {}
	Q_INVOKABLE void showCharacterPreview(const QString &, int, double, const QRectF &) {}
	Q_INVOKABLE void hideCharacterPreview() {}
	Q_INVOKABLE void sendMessage(const QVariantMap &) {}
	Q_INVOKABLE QString keyLookupBinding(const QString &) { return {}; }
	Q_INVOKABLE QStringList keyLookupBindingList(const QString &) { return {}; }
	Q_INVOKABLE QString keyLookupBindingExact(const QString &) { return {}; }
	Q_INVOKABLE QStringList keyLookupBindingListExact(const QString &) { return {}; }
	Q_INVOKABLE QString keyBindingForKey(int) { return {}; }
	Q_INVOKABLE QString keyButtonCodeToString(int) { return {}; }
	Q_INVOKABLE int keyButtonStringToCode(const QString &) { return 0; }
	Q_INVOKABLE void requestKeyCapture() {}
	Q_INVOKABLE QVariantList listVideoModes() { return {}; }
	Q_INVOKABLE void playSoundEffect(const QString &) {}
	Q_INVOKABLE int playAmbientSound(const QString &, float) { return 0; }
	Q_INVOKABLE bool isSoundStillPlaying(int) const { return false; }
	Q_INVOKABLE void stopSoundById(int) {}
	Q_INVOKABLE void setVolumeById(int, float) {}
	Q_INVOKABLE void stopAllAmbientSounds() {}
	Q_INVOKABLE QString getLocalizedString(const QString &id) const { return id; }
	Q_INVOKABLE bool isDirectory(const QString &, const QString &) const { return false; }
	Q_INVOKABLE QStringList listDirectoryEntries(const QString &, const QString &) { return {}; }
	Q_INVOKABLE float getConsoleVariableAsFloat(const QString &) const { return 0; }
	Q_INVOKABLE int getConsoleVariableAsInt(const QString &) const { return 0; }
	Q_INVOKABLE bool getConsoleVariableAsBoolean(const QString &) const { return false; }
	Q_INVOKABLE QVector3D getConsoleVariableAsVector(const QString &) const { return {}; }
	Q_INVOKABLE QString getConsoleVariableAsString(const QString &) const { return {}; }
	Q_INVOKABLE void setConsoleVariableAsFloat(const QString &, float) {}
	Q_INVOKABLE void setConsoleVariableAsInt(const QString &, int) {}
	Q_INVOKABLE void setConsoleVariableAsBoolean(const QString &, bool) {}
	Q_INVOKABLE void setConsoleVariableAsVector(const QString &, const QVector3D &) {}
	Q_INVOKABLE void setConsoleVariableAsString(const QString &, const QString &) {}
	Q_INVOKABLE QStringList listConsoleAutocompleteEntries(const QString &) { return {}; }
	Q_INVOKABLE QStringList listConsoleSuggestions(const QString &, const QString &) { return {}; }
	Q_INVOKABLE void grabInputForGameUI() {}
	Q_INVOKABLE void releaseInputFromGameUI() {}
	Q_INVOKABLE QVariantList listSaveEntries() { return {}; }
	Q_INVOKABLE bool removeSaveEntry(const QString &) { return false; }
	Q_INVOKABLE void activateSteamOverlay(const QString &) {}
	Q_INVOKABLE void activateSteamOverlayToWebPage(const QString &) {}
	Q_INVOKABLE void matchmakingCancelQuery(const QString &) {}
	Q_INVOKABLE QString requestFavoritesServerList() { return {}; }
	Q_INVOKABLE QString requestFriendsServerList() { return {}; }
	Q_INVOKABLE QString requestHistoryServerList() { return {}; }
	Q_INVOKABLE QString requestInternetServerList() { return {}; }
	Q_INVOKABLE QString requestLANServerList() { return {}; }
	Q_INVOKABLE QString requestSpectatorServerList() { return {}; }
	Q_INVOKABLE QVariantList listAchievementEntries() { return {}; }
	Q_INVOKABLE QVariantList listDlcEntries() { return {}; }
	Q_INVOKABLE void printConsoleMessage(const QColor &, const QString &) {}
	Q_INVOKABLE QString readAllText(const QString &, const QString &) { return {}; }
	Q_INVOKABLE QJsonArray listCampaignEntries() { return {}; }
	Q_INVOKABLE QVariantList listWorkshopItems() { return {}; }
	Q_INVOKABLE QVariantList listWorkshopMaps() { return {}; }
	Q_INVOKABLE QVariantList listModEntries() { return {}; }

signals:
	void dummy();
	void gameUIActived();

private:
	QString m_gameDir;
	QString m_sceneName;
	QString m_scenePath;
};

#endif

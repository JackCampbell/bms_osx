// Native SteamAPI_Init check for Black Mesa (app 362890).
#include "steam/steam_api.h"
#include <stdio.h>
#include <stdlib.h>

static void report(const char *name, const void *p)
{
	printf("%s: %s\n", name, p ? "ok" : "null");
}

int main()
{
	setenv("SteamAppId", "362890", 1);
	setenv("SteamGameId", "362890", 1);

	SteamErrMsg err = {0};
	ESteamAPIInitResult r = SteamAPI_InitFlat(&err);
	printf("SteamAPI_InitFlat: %d\n", (int)r);
	if (err[0])
		printf("err: %s\n", err);

	bool ok = SteamAPI_Init();
	printf("SteamAPI_Init: %s\n", ok ? "true" : "false");
	printf("SteamAPI_IsSteamRunning: %s\n", SteamAPI_IsSteamRunning() ? "true" : "false");

	ISteamClient *client = SteamClient();
	report("SteamClient", client);
	ISteamUser *user = SteamUser();
	report("SteamUser", user);
	ISteamUtils *utils = SteamUtils();
	report("SteamUtils", utils);
	ISteamFriends *friends = SteamFriends();
	report("SteamFriends", friends);
	ISteamApps *apps = SteamApps();
	report("SteamApps", apps);
	ISteamUserStats *stats = SteamUserStats();
	report("SteamUserStats", stats);
	ISteamMatchmaking *mm = SteamMatchmaking();
	report("SteamMatchmaking", mm);
	ISteamRemoteStorage *rs = SteamRemoteStorage();
	report("SteamRemoteStorage", rs);
	ISteamScreenshots *ss = SteamScreenshots();
	report("SteamScreenshots", ss);
	ISteamHTTP *http = SteamHTTP();
	report("SteamHTTP", http);
	ISteamUGC *ugc = SteamUGC();
	report("SteamUGC", ugc);
	ISteamInput *input = SteamInput();
	report("SteamInput", input);
	ISteamController *controller = SteamController();
	report("SteamController", controller);

	if (client)
	{
		HSteamPipe pipe = SteamAPI_GetHSteamPipe();
		HSteamUser huser = SteamAPI_GetHSteamUser();
		printf("pipe=%u user=%u\n", (unsigned)pipe, (unsigned)huser);
		const char *versions[] = {
			STEAMCLIENT_INTERFACE_VERSION,
			STEAMUSER_INTERFACE_VERSION,
			STEAMUTILS_INTERFACE_VERSION,
			STEAMFRIENDS_INTERFACE_VERSION,
			STEAMAPPS_INTERFACE_VERSION,
			STEAMUSERSTATS_INTERFACE_VERSION,
			STEAMMATCHMAKING_INTERFACE_VERSION,
			STEAMREMOTESTORAGE_INTERFACE_VERSION,
			STEAMSCREENSHOTS_INTERFACE_VERSION,
			STEAMHTTP_INTERFACE_VERSION,
			STEAMUGC_INTERFACE_VERSION,
			STEAMINPUT_INTERFACE_VERSION,
			STEAMCONTROLLER_INTERFACE_VERSION,
			NULL,
		};
		for (int i = 0; versions[i]; ++i)
		{
			void *p = SteamInternal_CreateInterface(versions[i]);
			printf("CreateInterface %s: %s\n", versions[i], p ? "ok" : "null");
		}
	}

	if (user)
		printf("SteamUser SteamID: %llu\n", (unsigned long long)user->GetSteamID().ConvertToUint64());
	if (utils)
		printf("AppID: %u universe=%d\n", utils->GetAppID(), (int)utils->GetConnectedUniverse());
	if (apps)
		printf("BIsSubscribedApp(362890): %s\n", apps->BIsSubscribedApp(362890) ? "true" : "false");

	SteamAPI_Shutdown();
	return r == k_ESteamAPIInitResult_OK ? 0 : 1;
}

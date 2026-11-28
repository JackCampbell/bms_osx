// Offline stand-in for libsteam_api.dylib in this lane's private test stage only (Steam was not running).
// Based on lane bms-r8-save-compat's Linux fixture. It never talks to a Steam client: no IPC, no account data.
// Interfaces are objects whose virtual slots return 0, except the few the game needs a real value from.
// Slot numbers follow public/steam/*.h in this tree (the headers the Mac build is compiled with), counting the
// STEAM_PRIVATE_API methods, which are real vtable entries.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>

typedef int32_t HSteamPipe;
typedef int32_t HSteamUser;
typedef uint64_t SteamAPICall_t;

namespace {
const int kSlots = 128;
struct Object { void **vtable; const char *name; };
struct Entry { char name[96]; void *slots[kSlots]; Object obj; };
Entry g_entries[64];
int g_count;

uint64_t Zero(Object *) { return 0; }
uint64_t One(Object *) { return 1; }
const char *Empty(Object *) { return ""; }
const char *English(Object *) { return "english"; }
const char *Persona(Object *) { return "hudglow-test"; }
uint64_t OfflineID(Object *) { return (uint64_t(4) << 56) | (uint64_t(1) << 52) | (uint64_t(1) << 32) | 1; }  // dev universe, individual, desktop instance, account 1
uint64_t DevUniverse(Object *) { return 4; }
uint64_t AppID(Object *) { return 480; }
bool LocalApp(Object *, uint32_t app) { return app == 362890 || app == 215 || app == 480; }

Object *Find(const char *name);
void *ClientGet3(Object *, HSteamUser, HSteamPipe, const char *name) { return Find(name); }
void *ClientGet2(Object *, HSteamPipe, const char *name) { return Find(name); }

void Set(Entry &e, int slot, void *fn) { e.slots[slot] = fn; }

Object *Find(const char *name)
{
	if (!name) return nullptr;
	for (int i = 0; i < g_count; ++i)
		if (!strcmp(g_entries[i].name, name)) return &g_entries[i].obj;
	if (g_count == 64) return nullptr;
	Entry &e = g_entries[g_count++];
	snprintf(e.name, sizeof(e.name), "%s", name);
	for (int i = 0; i < kSlots; ++i) e.slots[i] = (void *)&Zero;
	e.obj.vtable = e.slots; e.obj.name = e.name;
	if (!strncmp(name, "SteamClient", 11)) {
		for (int s : {5, 6, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 24, 25, 26, 27, 28, 29, 30, 31, 35, 36, 37, 38, 39, 40})
			Set(e, s, (void *)&ClientGet3);
		Set(e, 9, (void *)&ClientGet2);
		Set(e, 0, (void *)&One); Set(e, 2, (void *)&One);
	} else if (!strncmp(name, "SteamUser0", 10)) {
		Set(e, 0, (void *)&One); Set(e, 2, (void *)&OfflineID);
	} else if (!strncmp(name, "SteamFriends", 12)) {
		Set(e, 0, (void *)&Persona); Set(e, 7, (void *)&Persona);
		for (int s : {9, 11, 14, 20, 21, 45, 47}) Set(e, s, (void *)&Empty);
	} else if (!strncmp(name, "SteamUtils", 10)) {
		Set(e, 2, (void *)&DevUniverse); Set(e, 4, (void *)&Empty); Set(e, 9, (void *)&AppID); Set(e, 23, (void *)&English);
	} else if (!strncmp(name, "STEAMAPPS_INTERFACE_VERSION", 27)) {
		Set(e, 0, (void *)&One); Set(e, 4, (void *)&English); Set(e, 5, (void *)&English);
		Set(e, 6, (void *)&LocalApp); Set(e, 19, (void *)&LocalApp); Set(e, 20, (void *)&OfflineID); Set(e, 21, (void *)&Empty);
	}
	fprintf(stderr, "[steamstub] interface %s\n", name);
	return &e.obj;
}
}  // namespace

#define S_API extern "C" __attribute__((visibility("default")))
S_API bool SteamAPI_IsSteamRunning() { return true; }
S_API bool SteamAPI_InitSafe() { return false; }  // as the real library answers with no Steam client
S_API void SteamAPI_Shutdown() {}
S_API void SteamAPI_RunCallbacks() {}
S_API HSteamUser SteamAPI_GetHSteamUser() { return 1; }
S_API HSteamPipe SteamAPI_GetHSteamPipe() { return 1; }
S_API void SteamAPI_RegisterCallback(void *, int) {}
S_API void SteamAPI_UnregisterCallback(void *) {}
S_API void SteamAPI_RegisterCallResult(void *, SteamAPICall_t) {}
S_API void SteamAPI_UnregisterCallResult(void *, SteamAPICall_t) {}
S_API void SteamAPI_SetTryCatchCallbacks(bool) {}
S_API void SteamAPI_UseBreakpadCrashHandler(const char *, const char *, const char *, bool, void *, void *) {}
S_API void SteamAPI_SetMiniDumpComment(const char *) {}
S_API void SteamAPI_SetBreakpadAppID(uint32_t) {}
S_API void *SteamInternal_CreateInterface(const char *name) { return Find(name); }
S_API void *SteamInternal_FindOrCreateUserInterface(HSteamUser, const char *name) { return Find(name); }
S_API void *SteamInternal_FindOrCreateGameServerInterface(HSteamUser, const char *) { return nullptr; }
S_API bool SteamInternal_GameServer_Init(uint32_t, uint16_t, uint16_t, uint16_t, int, const char *) { return false; }
S_API HSteamUser SteamGameServer_GetHSteamUser() { return 0; }
S_API HSteamPipe SteamGameServer_GetHSteamPipe() { return 0; }
S_API void SteamGameServer_RunCallbacks() {}
S_API uint32_t SteamGameServer_GetIPCCallCount() { return 0; }
S_API void *SteamInternal_ContextInit(void *raw)
{
	struct Context { void (*init)(void *); uintptr_t counter; void *ptr; };
	Context *ctx = static_cast<Context *>(raw);
	if (ctx->counter == 0) { ctx->init(&ctx->ptr); ctx->counter = 1; }
	return &ctx->ptr;
}

// Offline stand-in for libsteam_api.dylib for standalone single-player and private playtests.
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
#ifdef BMS_STANDALONE
const char *Persona(Object *) { return "Player"; }
uint64_t AppID(Object *) { return 362890; }
#else
const char *Persona(Object *) { return "hudglow-test"; }
uint64_t AppID(Object *) { return 480; }
#endif
uint64_t OfflineID(Object *) { return (uint64_t(4) << 56) | (uint64_t(1) << 52) | (uint64_t(1) << 32) | 1; }  // dev universe, individual, desktop instance, account 1
uint64_t DevUniverse(Object *) { return 4; }
bool LocalApp(Object *, uint32_t app) { return app == 362890 || app == 215 || app == 480; }

// ---- Workshop items (ISteamUGC), for tests of the Add-ons pages and of Workshop mounting.
// BMS_STEAMSTUB_UGC="<id>|<title>|<install folder>[;<id>|<title>|<folder>...]" makes the stand-in report those
// items as subscribed and installed at those folders (nothing is downloaded; the folders must already exist).
// Unset, the user is subscribed to nothing, as before.
#pragma pack(push, 4)  // the Steam headers' callback packing on macOS and Linux
struct UGCDetails {  // SteamUGCDetails_t in public/steam/isteamugc.h
	uint64_t id; int32_t result; int32_t fileType; uint32_t creatorApp, consumerApp;
	char title[129]; char description[8000]; uint64_t owner; uint32_t created, updated, added; int32_t visibility;
	bool banned, accepted, tagsTruncated; char tags[1025]; uint64_t file, preview; char fileName[260];
	int32_t fileSize, previewSize; char url[256]; uint32_t votesUp, votesDown; float score; uint32_t children;
};
struct UGCQueryCompleted {  // SteamUGCQueryCompleted_t, callback 3401
	uint64_t handle; int32_t result; uint32_t returned, total; bool cached; char nextCursor[256];
};
#pragma pack(pop)
static_assert(sizeof(UGCDetails) == 9764 && __builtin_offsetof(UGCDetails, title) == 24 &&
              __builtin_offsetof(UGCDetails, preview) == 9216, "SteamUGCDetails_t layout");
static_assert(sizeof(UGCQueryCompleted) == 280, "SteamUGCQueryCompleted_t layout");

struct Item { uint64_t id; char title[129]; char folder[1024]; };
Item g_items[8];
int g_itemCount = -1;

void LoadItems()
{
	if (g_itemCount >= 0) return;
	g_itemCount = 0;
	const char *spec = getenv("BMS_STEAMSTUB_UGC");
	for (const char *p = spec; p && *p && g_itemCount < 8;) {
		const char *end = strchr(p, ';');
		size_t len = end ? size_t(end - p) : strlen(p);
		char entry[1300];
		snprintf(entry, sizeof(entry), "%.*s", int(len < sizeof(entry) - 1 ? len : sizeof(entry) - 1), p);
		char *title = strchr(entry, '|');
		char *folder = title ? strchr(title + 1, '|') : nullptr;
		if (folder) {
			*title++ = 0; *folder++ = 0;
			Item &item = g_items[g_itemCount++];
			item.id = strtoull(entry, nullptr, 10);
			snprintf(item.title, sizeof(item.title), "%s", title);
			snprintf(item.folder, sizeof(item.folder), "%s", folder);
			fprintf(stderr, "[steamstub] Workshop item %llu \"%s\" installed at %s\n", (unsigned long long)item.id, item.title, item.folder);
		}
		p = end ? end + 1 : nullptr;
	}
}

const Item *FindItem(uint64_t id)
{
	LoadItems();
	for (int i = 0; i < g_itemCount; ++i)
		if (g_items[i].id == id) return &g_items[i];
	return nullptr;
}

// Call results: SendQueryUGCRequest completes on the next SteamAPI_RunCallbacks, like a quick Steam reply.
struct CallbackBase { virtual void Run(void *) = 0; virtual void Run(void *, bool, uint64_t) = 0; virtual int GetCallbackSizeBytes() = 0; };
struct Pending { CallbackBase *callback; SteamAPICall_t call; UGCQueryCompleted result; bool ready; };
Pending g_pending[16];
SteamAPICall_t g_nextCall = 0x5100;
const uint64_t kQueryHandle = 0x55aa0001;

uint32_t NumSubscribed(Object *) { LoadItems(); return uint32_t(g_itemCount); }
uint32_t Subscribed(Object *, uint64_t *ids, uint32_t max)
{
	LoadItems();
	uint32_t n = 0;
	for (; n < max && int(n) < g_itemCount; ++n) ids[n] = g_items[n].id;
	return n;
}
uint32_t ItemState(Object *, uint64_t id) { return FindItem(id) ? 1 | 4 : 0; }  // subscribed | installed
bool InstallInfo(Object *, uint64_t id, uint64_t *size, char *folder, uint32_t cch, uint32_t *stamp)
{
	const Item *item = FindItem(id);
	if (!item || !cch) return false;
	if (size) *size = 0;
	if (stamp) *stamp = 0;
	snprintf(folder, cch, "%s", item->folder);
	return true;
}
// With no items configured the query handle stays 0 and never completes, as the stand-in always behaved.
uint64_t UserQuery(Object *, uint32_t, int, int, int, uint32_t, uint32_t, uint32_t) { LoadItems(); return g_itemCount ? kQueryHandle : 0; }
SteamAPICall_t SendQuery(Object *, uint64_t handle)
{
	if (handle != kQueryHandle || !g_itemCount) return 0;
	for (Pending &p : g_pending) {
		if (p.call) continue;
		LoadItems();
		memset(&p, 0, sizeof(p));
		p.call = g_nextCall++;
		p.result.handle = handle; p.result.result = 1;  // k_EResultOK
		p.result.returned = p.result.total = uint32_t(g_itemCount);
		return p.call;
	}
	return 0;
}
bool QueryResult(Object *, uint64_t handle, uint32_t index, UGCDetails *details)
{
	LoadItems();
	if (handle != kQueryHandle || int(index) >= g_itemCount || !details) return false;
	memset(details, 0, sizeof(*details));
	details->id = g_items[index].id; details->result = 1; details->creatorApp = details->consumerApp = 362890;
	snprintf(details->title, sizeof(details->title), "%s", g_items[index].title);
	details->file = details->preview = ~0ull;  // k_UGCHandleInvalid: no preview to download
	return true;
}
bool ReleaseQuery(Object *, uint64_t handle) { return handle == kQueryHandle; }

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
	} else if (!strcmp(name, "STEAMUGC_INTERFACE_VERSION015")) {
		// Slots of ISteamUGC (STEAMUGC_INTERFACE_VERSION015) as engine.dylib and client.dylib call them (their vtable
		// offsets / 8, read from the arm64 disassembly of CBlackMesaWorkshopBase/Client and ListModEntries).
		Set(e, 0, (void *)&UserQuery); Set(e, 4, (void *)&SendQuery); Set(e, 5, (void *)&QueryResult);
		Set(e, 18, (void *)&ReleaseQuery); Set(e, 65, (void *)&NumSubscribed); Set(e, 66, (void *)&Subscribed);
		Set(e, 67, (void *)&ItemState); Set(e, 68, (void *)&InstallInfo);
	}
	fprintf(stderr, "[steamstub] interface %s\n", name);
	return &e.obj;
}
}  // namespace

#define S_API extern "C" __attribute__((visibility("default")))
S_API bool SteamAPI_IsSteamRunning() { return true; }
S_API bool SteamAPI_InitSafe() { return false; }  // as the real library answers with no Steam client
S_API void SteamAPI_Shutdown() {}
S_API void SteamAPI_RunCallbacks()
{
	for (Pending &p : g_pending) {
		if (!p.call || !p.callback || !p.ready) continue;
		CallbackBase *callback = p.callback;
		UGCQueryCompleted result = p.result;
		SteamAPICall_t call = p.call;
		p.call = 0; p.callback = nullptr;
		fprintf(stderr, "[steamstub] UGC query %llu completes: %u item(s)\n", (unsigned long long)call, result.returned);
		callback->Run(&result, false, call);
	}
	for (Pending &p : g_pending)
		if (p.call && p.callback) p.ready = true;  // registered this frame: delivered on the next one
}
S_API HSteamUser SteamAPI_GetHSteamUser() { return 1; }
S_API HSteamPipe SteamAPI_GetHSteamPipe() { return 1; }
S_API void SteamAPI_RegisterCallback(void *, int) {}
S_API void SteamAPI_UnregisterCallback(void *) {}
S_API void SteamAPI_RegisterCallResult(void *callback, SteamAPICall_t call)
{
	for (Pending &p : g_pending)
		if (p.call && p.call == call) p.callback = static_cast<CallbackBase *>(callback);
}
S_API void SteamAPI_UnregisterCallResult(void *callback, SteamAPICall_t call)
{
	for (Pending &p : g_pending)
		if (p.call && p.call == call && p.callback == callback) { p.call = 0; p.callback = nullptr; }
}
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

// Included in the headless smoke plugin for a Linux i386 compatibility audit.
#include <link.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "/src/public/networkstringtabledefs.h"

struct CompatModule
{
    const char *name;
    uintptr_t base;
};

static int CompatFindModule(dl_phdr_info *info, size_t, void *context)
{
    CompatModule *module = static_cast<CompatModule *>(context);
    const char *name = strrchr(info->dlpi_name, '/');
    if (strcmp(name ? name + 1 : info->dlpi_name, module->name) != 0)
        return 0;
    module->base = info->dlpi_addr;
    return 1;
}

static uintptr_t CompatAddress(const CompatModule &module, const char *variable)
{
    const char *offset = getenv(variable);
    if (!module.base || !offset || !*offset)
    {
        fprintf(stderr, "COMPAT missing %s or %s\n", module.name, variable);
        abort();
    }
    return module.base + strtoul(offset, NULL, 16);
}

struct CompatEvent
{
    char name[32];
    int id;
    void *keys;
    bool local;
    bool reliable;
    unsigned int listeners[5];
};

struct CompatEventManager
{
    void *vtable;
    CompatEvent *events;
    int capacity;
    int growSize;
    int count;
};

struct CompatServerClass
{
    const char *name;
    void *sendTable;
    CompatServerClass *next;
    int id;
};

static void CompatProbe(void *gameServer)
{
    static_assert(sizeof(void *) == 4 && sizeof(CompatEvent) == 64, "Linux i386 only");
    CompatModule engine = { "engine_srv.so", 0 };
    CompatModule server = { "server_srv.so", 0 };
    dl_iterate_phdr(CompatFindModule, &engine);
    dl_iterate_phdr(CompatFindModule, &server);

    typedef unsigned int (*GetCRC)();
    GetCRC getCRC = reinterpret_cast<GetCRC>(CompatAddress(engine, "COMPAT_CRC"));
    printf("COMPAT crc %08x\n", getCRC());

    CompatEventManager *manager = reinterpret_cast<CompatEventManager *>(
        CompatAddress(engine, "COMPAT_EVENTS"));
    if (manager->count <= 0 || manager->count > 512 || manager->count > manager->capacity)
        abort();
    for (int i = 0; i < manager->count; ++i)
    {
        const CompatEvent &event = manager->events[i];
        printf("COMPAT event %d %d %d %d %.32s\n",
               i, event.id, event.local, event.reliable, event.name);
    }

    INetworkStringTableContainer *tables = *reinterpret_cast<INetworkStringTableContainer **>(
        CompatAddress(engine, "COMPAT_STRINGS"));
    if (tables->GetNumTables() <= 0 || tables->GetNumTables() > MAX_TABLES)
        abort();
    for (int i = 0; i < tables->GetNumTables(); ++i)
    {
        INetworkStringTable *table = tables->GetTable(i);
        printf("COMPAT stringtable %d %d %d %s\n",
               table->GetTableId(), table->GetMaxStrings(), table->GetEntryBits(), table->GetTableName());
    }

    if (!gameServer)
        abort();
    typedef CompatServerClass *(*GetClasses)(void *);
    GetClasses getClasses = reinterpret_cast<GetClasses>(CompatAddress(server, "COMPAT_CLASSES"));
    int classCount = 0;
    for (CompatServerClass *cls = getClasses(gameServer); cls; cls = cls->next)
    {
        if (++classCount > 2048)
            abort();
        printf("COMPAT serverclass %d %s\n", cls->id, cls->name);
    }

    typedef bool (*GetMessage)(void *, int, char *, int, int &);
    GetMessage getMessage = reinterpret_cast<GetMessage>(CompatAddress(server, "COMPAT_MESSAGES"));
    for (int i = 0; i < 256; ++i)
    {
        char name[256];
        int size;
        if (!getMessage(gameServer, i, name, sizeof(name), size))
            break;
        printf("COMPAT message %d %d %s\n", i, size, name);
    }
    puts("COMPAT complete");
    fflush(stdout);
}

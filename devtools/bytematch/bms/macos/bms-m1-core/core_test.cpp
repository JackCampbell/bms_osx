// Headless compatibility test for the int12 i386 and Darwin core libraries.
#include "tier1/KeyValues.h"
#include "tier1/bitbuf.h"
#include "tier1/checksum_crc.h"
#include "tier1/checksum_md5.h"
#include "tier1/checksum_sha1.h"
#include "tier1/convar.h"
#include "tier1/reliabletimer.h"
#include "tier1/strtools.h"
#include "tier1/utlbuffer.h"
#include "tier0/fasttimer.h"
#include "bspfile.h"
#include "studio.h"
#ifdef OSX
#include "tier0/memalloc.h"
#include "tier1/interface.h"
#include "tier1/pathmatch.h"
#include "vstdlib/osversion.h"
#endif
#include "tier0/threadtools.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
        exit(1); \
    } \
} while (0)

static void PrintBytes(const char *label, const void *data, size_t length)
{
    printf("%s ", label);
    const unsigned char *bytes = static_cast<const unsigned char *>(data);
    for (size_t i = 0; i < length; ++i)
        printf("%02x", bytes[i]);
    putchar('\n');
}

static void TestBitBuffers()
{
    alignas(4) unsigned char wire[128] = {};
    alignas(4) const unsigned char payload[12] = {
        0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10, 0xf0, 0x01, 0x83, 0x7e
    };
    bf_write writer(wire, sizeof(wire));
    writer.WriteUBitLong(0xf193ae7d, 32);
    writer.WriteUBitLong(5, 3);
    writer.WriteLong(-123456789);
    writer.WriteFloat(-32.5f);
    writer.WriteLongLong(0x1029384756abcdefLL);
    writer.WriteVarInt32(1234567);
    writer.WriteSignedVarInt32(-987654);
    writer.WriteVarInt64(0xf0e1d2c3b4a59687ULL);
    writer.WriteString("BMS");
    CHECK(writer.WriteBits(payload, 93));
    CHECK(!writer.IsOverflowed());

    bf_read reader(wire, sizeof(wire), writer.GetNumBitsWritten());
    CHECK(reader.ReadUBitLong(32) == 0xf193ae7d);
    CHECK(reader.ReadUBitLong(3) == 5);
    CHECK(reader.ReadLong() == -123456789);
    CHECK(reader.ReadFloat() == -32.5f);
    CHECK(reader.ReadLongLong() == 0x1029384756abcdefLL);
    CHECK(reader.ReadVarInt32() == 1234567);
    CHECK(reader.ReadSignedVarInt32() == -987654);
    CHECK(reader.ReadVarInt64() == 0xf0e1d2c3b4a59687ULL);
    char name[8];
    CHECK(reader.ReadString(name, sizeof(name)));
    CHECK(Q_strcmp(name, "BMS") == 0);
    alignas(4) unsigned char result[sizeof(payload)] = {};
    reader.ReadBits(result, 93);
    CHECK(memcmp(payload, result, sizeof(payload) - 1) == 0);
    CHECK(result[11] == (payload[11] & 0x1f));
    CHECK(reader.GetNumBitsLeft() == 0 && !reader.IsOverflowed());
    PrintBytes("wire", wire, writer.GetNumBytesWritten());
}

static void TestValuesAndStrings()
{
    ConVar var("core_test", "3.5", FCVAR_ARCHIVE | FCVAR_REPLICATED);
    CHECK(var.GetFloat() == 3.5f && var.GetInt() == 3);
    var.SetValue(-142);
    CHECK(var.GetInt() == -142 && var.GetFloat() == -142.0f);
    var.SetValue("9.25");
    CHECK(var.GetFloat() == 9.25f && var.GetInt() == 9);
    var.AddFlags(FCVAR_NOTIFY);
    unsigned int flags = 0;
    for (unsigned int bit = 1; bit; bit <<= 1)
        if (var.IsFlagSet(static_cast<int>(bit)))
            flags |= bit;
    CHECK(flags == (FCVAR_ARCHIVE | FCVAR_REPLICATED | FCVAR_NOTIFY));
    printf("convar %s %d %08x\n", var.GetString(), var.GetInt(), flags);

    KeyValues *values = new KeyValues("core");
    CHECK(values->LoadFromBuffer("core_test",
          "\"core\" { \"name\" \"Black Mesa\" \"count\" \"27\" \"ratio\" \"0.5\" }"));
    values->SetUint64("serial", 0x456fa0b112345678ULL);
    values->SetColor("colour", Color(19, 39, 15, 255));
    CUtlBuffer bytes;
    CHECK(values->WriteAsBinary(bytes));
    PrintBytes("keyvalues", bytes.Base(), bytes.TellPut());
    KeyValues *decoded = new KeyValues("decode");
    CHECK(decoded->ReadAsBinary(bytes));
    CHECK(Q_strcmp(decoded->GetString("name"), "Black Mesa") == 0);
    CHECK(decoded->GetInt("count") == 27 && decoded->GetFloat("ratio") == 0.5f);
    CHECK(decoded->GetUint64("serial") == 0x456fa0b112345678ULL);
    CHECK(decoded->GetColor("colour") == Color(19, 39, 15, 255));
    decoded->deleteThis();
    values->deleteThis();

    char buffer[20];
    Q_snprintf(buffer, sizeof(buffer), "%s=%d", "test", -71);
    Q_strncat(buffer, "/path", sizeof(buffer), COPY_ALL_CHARACTERS);
    CHECK(Q_stricmp(buffer, "TEST=-71/PATH") == 0);
    CHECK(Q_strstr(buffer, "/path") == buffer + 8);
    char small[4];
    Q_strncpy(small, buffer, sizeof(small));
    CHECK(Q_strcmp(small, "tes") == 0);
    printf("strings %s %s\n", buffer, small);

    const char utf8[] = "M\xc3\xa9sa";
    ucs2 unicode[8] = {};
    char encoded[16] = {};
    CHECK(V_UTF8ToUCS2(utf8, sizeof(utf8), unicode, sizeof(unicode)) > 0);
    CHECK(unicode[0] == 'M' && unicode[1] == 0xe9 && unicode[4] == 0);
    CHECK(V_UCS2ToUTF8(unicode, encoded, sizeof(encoded)) > 0);
    CHECK(Q_strcmp(utf8, encoded) == 0);
}

static void TestChecksums()
{
    const char data[] = "123456789";
    const CRC32_t crc = CRC32_ProcessSingleBuffer(data, sizeof(data) - 1);
    CHECK(crc == 0xcbf43926);
    printf("crc32 %08x\n", static_cast<unsigned int>(crc));

    const unsigned char expectedMd5[16] = {
        0x90, 0x01, 0x50, 0x98, 0x3c, 0xd2, 0x4f, 0xb0,
        0xd6, 0x96, 0x3f, 0x7d, 0x28, 0xe1, 0x7f, 0x72
    };
    MD5Value_t md5;
    MD5_ProcessSingleBuffer("abc", 3, md5);
    CHECK(memcmp(&md5, expectedMd5, sizeof(expectedMd5)) == 0);
    PrintBytes("md5", &md5, sizeof(expectedMd5));

    unsigned char message[] = { 'a', 'b', 'c' };
    const unsigned char expectedSha1[20] = {
        0xa9, 0x99, 0x3e, 0x36, 0x47, 0x06, 0x81, 0x6a, 0xba, 0x3e,
        0x25, 0x71, 0x78, 0x50, 0xc2, 0x6c, 0x9c, 0xd0, 0xd8, 0x9d
    };
    CSHA1 sha1;
    unsigned char digest[20];
    sha1.Update(message, sizeof(message));
    sha1.Final();
    sha1.GetHash(digest);
    CHECK(memcmp(digest, expectedSha1, sizeof(digest)) == 0);
    PrintBytes("sha1", digest, sizeof(digest));
}

struct ThreadTest
{
    CThreadFastMutex mutex;
    int count = 0;
};

static unsigned CountWithMutex(void *context)
{
    ThreadTest &test = *static_cast<ThreadTest *>(context);
    for (int i = 0; i < 20000; ++i)
    {
        test.mutex.Lock();
        test.mutex.Lock();
        ++test.count;
        test.mutex.Unlock();
        test.mutex.Unlock();
    }
    return 0;
}

static void TestAtomicsAndTimers()
{
    struct
    {
        CInterlockedInt number;
        uint32 guard;
    } value;
    value.guard = 0xa4517b93;
    CHECK(++value.number == 1);
    CHECK(value.number.AssignIf(1, -7));
    value.number += 9;
    CHECK(value.number.GetRaw() == 2 && value.guard == 0xa4517b93);
    volatile int64 n64 = 0x21b0c4a7e8f3LL;
    CHECK(ThreadInterlockedCompareExchange64(&n64, 39, n64) == 0x21b0c4a7e8f3LL);
    CHECK(n64 == 39);
#ifdef OSX
    CHECK(ThreadInterlockedExchangeAdd64(&n64, 3) == 39);
    CHECK(ThreadInterlockedIncrement64(&n64) == 43);
    CHECK(ThreadInterlockedDecrement64(&n64) == 42);
#endif
    void *volatile ptr = NULL;
    CHECK(ThreadInterlockedExchangePointer(&ptr, &value) == NULL);
    CHECK(ThreadInterlockedCompareExchangePointer(&ptr, NULL, &value) == &value);
    CHECK(ptr == NULL);
    ThreadTest test;
    ThreadId_t id = 0;
    ThreadHandle_t child = CreateSimpleThread(CountWithMutex, &test, &id);
    CHECK(child && id && id != ThreadGetCurrentId());
    CountWithMutex(&test);
    CHECK(ThreadJoin(child) && test.count == 40000);
    puts("atomics 32-bit 64-bit pointer recursive-mutex");

    CReliableTimer reliable;
    CFastTimer fast;
    reliable.Start();
    fast.Start();
    const uint64 start = Plat_Rdtsc();
    ThreadSleep(30);
    const uint64 end = Plat_Rdtsc();
    fast.End();
    reliable.End();
    CHECK(end > start && g_ClockSpeed > 0);
    CHECK(reliable.GetMicroseconds() > 0);
    CHECK(fast.GetDuration().GetMicroseconds() > 0);
#ifdef OSX
    CHECK(g_ClockSpeed == 1000000000ULL);
    CHECK(reliable.GetMicroseconds() >= 20000 && reliable.GetMicroseconds() < 2000000);
    CHECK(fast.GetDuration().GetMicroseconds() >= 20000);
#endif
    puts("timers monotonic");
}

#ifdef OSX
static void TestDarwin()
{
    struct
    {
        mstudiomodel_t model;
        mstudiomesh_t mesh;
    } mdl;
    mdl.model.vertexindex = 2 * sizeof(mstudiovertex_t);
    mdl.mesh.modelindex = reinterpret_cast<const byte *>(&mdl.model) -
                          reinterpret_cast<const byte *>(&mdl.mesh);
    mdl.mesh.vertexoffset = 3;
    CHECK(mdl.mesh.vertexdata.ModelVertexData() == &mdl.model.vertexdata);
    CHECK(mdl.mesh.vertexdata.GetGlobalVertexIndex(1) == 6);

    bool is64Bit = false;
    CHECK(Q_strcmp(GetPlatformName(&is64Bit), "macos") == 0 && is64Bit);
    void *memory = MemAlloc_AllocAligned(43, 128);
    CHECK(memory && reinterpret_cast<uintptr_t>(memory) % 128 == 0);
    MemAlloc_FreeAligned(memory);
    void *systemMemory = malloc(43);
    CHECK(systemMemory && malloc_size(systemMemory) >= 43);
    free(systemMemory);

    alignas(16) volatile int128 wide = 0;
    int128 large = static_cast<int128>(1) << 90;
    CHECK(ThreadInterlockedAssignIf128(&wide, large, 0));
    CHECK(wide == large);
    CHECK(!ThreadInterlockedAssignIf128(&wide, 0, 0));

    alignas(4) const unsigned char leftBytes[] = { 0xab, 0x21, 0xcd, 0x2f, 0xf1 };
    alignas(4) const unsigned char rightBytes[] = { 0xab, 0x21, 0xcd, 0x2f, 0xf3 };
    bf_read left(leftBytes, sizeof(leftBytes));
    bf_read right(rightBytes, sizeof(rightBytes));
    CHECK(left.CompareBitsAt(0, &right, 0, 33) == 0);
    CHECK(left.CompareBitsAt(0, &right, 0, 40) == 2);
    CHECK(left.CompareBitsAt(1, &right, 1, 39) == 1);
    CHECK(left.CompareBitsAt(0, &right, 0, 41) != 0);
    CHECK(left.Seek(28) && left.ReadUBitLong(12) == 0xf12);
    CHECK(left.GetNumBitsLeft() == 0);

    CHECK(Sys_LoadModule("core_fixture", SYS_NOLOAD) == NULL);
    CSysModule *module = Sys_LoadModule("core_fixture");
    CHECK(module);
    CreateInterfaceFn factory = Sys_GetFactory(module);
    CHECK(factory);
    int code = -1;
    int *value = static_cast<int *>(factory("CoreFixture001", &code));
    CHECK(value && *value == 362890 && code == IFACE_OK);
    CHECK(factory("Unknown", &code) == NULL && code == IFACE_FAILED);
    CSysModule *loaded = Sys_LoadModule("core_fixture", SYS_NOLOAD);
    CHECK(loaded && Sys_GetFactory(loaded) == factory);
    Sys_UnloadModule(loaded);
    Sys_UnloadModule(module);

    if (const char *root = getenv("BMS_CORE_CASE_ROOT"))
    {
        char lower[512], expected[512], resolved[512];
        Q_snprintf(lower, sizeof(lower), "%s/mixedcase/data.vdf", root);
        Q_snprintf(expected, sizeof(expected), "%s/MixedCase/Data.vdf", root);
        CHECK(PathMatchDarwin(lower, resolved, sizeof(resolved)));
        CHECK(Q_strcmp(resolved, expected) == 0);
        CHECK(!PathMatchDarwin(resolved, lower, sizeof(lower)));
        fputs("Darwin: case-sensitive path matching passed\n", stderr);
    }
    fputs("Darwin: aligned allocation, 128-bit CAS, bit tails, MDL offsets, OS detection, Mach-O factory passed\n", stderr);
}
#endif

int main()
{
    TestBitBuffers();
    TestValuesAndStrings();
    TestChecksums();
    TestAtomicsAndTimers();
    CHECK(RoundFloatToInt(2.5f) == 2 && RoundFloatToInt(3.5f) == 4);
    CHECK(RoundFloatToInt(-3.5f) == -4 && RoundFloatToUnsignedLong(13.5f) == 14);
    float sine, cosine;
    SinCos(1.0f, &sine, &cosine);
    CHECK(fabsf(sine - 0.84147098f) < 1e-6f && fabsf(cosine - 0.54030231f) < 1e-6f);
    puts("math rounding and sincos");
    printf("disk layouts BSP %zu MDL %zu/%zu/%zu/%zu\n", sizeof(ddispinfo_t),
           sizeof(studiohdr_t), sizeof(mstudiomodel_t), sizeof(mstudiomesh_t),
           sizeof(mstudiotexture_t));
    CHECK(sizeof(ddispinfo_t) == 176);
    CHECK(sizeof(studiohdr_t) == 408 && sizeof(mstudiomodel_t) == 148 &&
          sizeof(mstudiomesh_t) == 116 && sizeof(mstudiotexture_t) == 64);
#ifdef OSX
    TestDarwin();
#endif
    return 0;
}

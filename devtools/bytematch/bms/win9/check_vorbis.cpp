// Headless comparison of two VAudio002 decoders on generated Ogg files.
#ifdef BMS_SCOUT_VORBIS
#include <dlfcn.h>
#define _countof(a) (sizeof(a) / sizeof((a)[0]))
#else
#include <windows.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vaudio/ivaudio.h"

class Source : public IAudioStreamEvent
{
public:
    FILE *file;
    int limit;
    Source(const char *path, int cap) : file(fopen(path, "rb")), limit(cap) {}
    ~Source() { if (file) fclose(file); }
    int StreamRequestData(void *buffer, int count, int offset) override
    {
        if (offset >= 0 && fseek(file, offset, SEEK_SET)) return 0;
        return (int)fread(buffer, 1, count < limit ? count : limit, file);
    }
};

static IVAudio *openDecoder(const char *path)
{
#ifdef BMS_SCOUT_VORBIS
    typedef void *(*Factory)(const char *, int *);
    void *library = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!library) { fprintf(stderr, "%s\n", dlerror()); return NULL; }
    Factory factory = (Factory)dlsym(library, "CreateInterface");
#else
    typedef void *(__cdecl *Factory)(const char *, int *);
    HMODULE library = LoadLibraryA(path);
    if (!library) return NULL;
    Factory factory = (Factory)GetProcAddress(library, "CreateInterface");
#endif
    return factory ? (IVAudio *)factory(VAUDIO_INTERFACE_VERSION, NULL) : NULL;
}

static int compare(IVAudio *a, IVAudio *b, const char *path, int cap, int size, unsigned seek)
{
    Source left(path, cap), right(path, cap);
    if (!left.file || !right.file) return 2;
    IAudioStream *x = a->CreateMP3StreamDecoder(&left);
    IAudioStream *y = b->CreateMP3StreamDecoder(&right);
    if (!x || !y) { printf("init failure %d %d\n", !!x, !!y); return 3; }
    if (x->GetOutputChannels() != y->GetOutputChannels() ||
        x->GetOutputBits() != y->GetOutputBits() || x->GetOutputRate() != y->GetOutputRate()) return 4;
    unsigned char u[16400], v[16400];
    int result = 5;
    unsigned char guard[16];
    memset(guard, 0xa5, sizeof guard);
    if (seek) { x->SetPosition(seek); y->SetPosition(seek); }
    for (int i = 0; i < 4096; ++i)
    {
        memset(u, 0xa5, sizeof u);
        memset(v, 0xa5, sizeof v);
        // Retail emits a whole packet even for sub-packet requests. Always
        // give it at least 4096 bytes. Compare the small request by prefix.
        int m = x->Decode(u, size < 4096 ? 4096 : size);
        if (size < 4096)
        {
            int frameBytes = 2 * y->GetOutputChannels();
            if (m <= size || m > 4096 || frameBytes <= 0 || frameBytes > size) break;
            int offset = 0;
            while (offset < m)
            {
                memset(v, 0xa5, sizeof v);
                int n = y->Decode(v, size);
                int expected = size - size % frameBytes;
                if (expected > m - offset) expected = m - offset;
                if (n != expected || x->GetPosition() != y->GetPosition() ||
                    memcmp(u + offset, v, n) || memcmp(v + n, guard, sizeof guard)) break;
                offset += n;
            }
            if (offset == m) result = 0;
            printf("first packet %d, reassembled %d\n", m, offset);
            break;
        }
        int n = y->Decode(v, size);
        if (m != n || m < 0 || m > size || x->GetPosition() != y->GetPosition() ||
            memcmp(u, v, size) || memcmp(u + size, guard, sizeof guard) ||
            memcmp(v + size, guard, sizeof guard))
        {
            printf("mismatch call %d counts %d/%d positions %u/%u\n",
                   i, m, n, x->GetPosition(), y->GetPosition());
            break;
        }
        if (!m)
        {
            if (i > 0) result = 0;
            printf("%d nonempty calls\n", i);
            break;
        }
    }
    a->DestroyMP3StreamDecoder(x);
    b->DestroyMP3StreamDecoder(y);
    return result;
}

// Only the rebuild guarantees bounded reads and handles a seek with PCM left over.
static bool checkInit(IVAudio *audio)
{
    class BadRead : public IAudioStreamEvent
    {
    public:
        int result;
        int StreamRequestData(void *buffer, int count, int) override
        {
            memset(buffer, 0, count);
            return result;
        }
    } bad;
    IAudioStream *stream = audio->CreateMP3StreamDecoder(NULL);
    if (stream)
    {
        audio->DestroyMP3StreamDecoder(stream);
        return false;
    }
    const int results[] = { -1, 0, 1, 4097 };
    for (int i = 0; i < _countof(results); ++i)
    {
        bad.result = results[i];
        stream = audio->CreateMP3StreamDecoder(&bad);
        if (stream)
        {
            audio->DestroyMP3StreamDecoder(stream);
            return false;
        }
    }
    return true;
}

static bool checkPendingSeek(IVAudio *audio, const char *path, unsigned seek)
{
    Source left(path, 4096), right(path, 4096);
    if (!left.file || !right.file) return false;
    IAudioStream *full = audio->CreateMP3StreamDecoder(&left);
    IAudioStream *partial = audio->CreateMP3StreamDecoder(&right);
    bool ok = false;
    if (full && partial)
    {
        unsigned char u[4112], v[4112], guard[16];
        memset(guard, 0xa5, sizeof guard);
        memset(v, 0xa5, sizeof v);
        int first = full->Decode(u, 4096);
        bool untouched = partial->Decode(v, 1) == 0 && !memcmp(v, guard, sizeof guard);
        int prefix = partial->Decode(v, 129);
        // Leave both decoders on the same page with different amounts of unread PCM.
        if (untouched && prefix == 128 && first > prefix && first <= 4096 &&
            !memcmp(u, v, prefix) && !memcmp(v + prefix, guard, sizeof guard) &&
            full->GetPosition() == partial->GetPosition() && full->GetPosition() != seek)
        {
            full->SetPosition(seek);
            partial->SetPosition(seek);
            memset(u, 0xa5, sizeof u);
            memset(v, 0xa5, sizeof v);
            int m = full->Decode(u, 4096);
            int n = partial->Decode(v, 4096);
            ok = m > 0 && m <= 4096 && m == n && full->GetPosition() == seek &&
                 partial->GetPosition() == seek && !memcmp(u, v, sizeof u) &&
                 !memcmp(v + m, guard, sizeof guard);
            printf("%s pending seek %u bytes=%d/%d\n", path, seek, m, n);
        }
    }
    if (full) audio->DestroyMP3StreamDecoder(full);
    if (partial) audio->DestroyMP3StreamDecoder(partial);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 5) return 1;
    setvbuf(stdout, NULL, _IONBF, 0);
#ifdef BMS_SCOUT_VORBIS
    IVAudio *a = openDecoder("./original.so"), *b = openDecoder("./candidate.so");
    if (!a || !b) { printf("factory failure\n"); return 2; }
#else
    IVAudio *a = openDecoder("original.dll"), *b = openDecoder("candidate.dll");
    if (!a || !b) { printf("factory failure %lu\n", GetLastError()); return 2; }
#endif
    if (!checkInit(b)) { printf("invalid input accepted\n"); return 3; }
    int failed = 0;
    for (int i = 1; i <= 2; ++i)
    {
        if (!checkPendingSeek(b, argv[i], (unsigned)strtoul(argv[i+2], NULL, 10)))
        {
            printf("%s pending seek failed\n", argv[i]);
            failed = 1;
        }
        const int sizes[] = { 129, 4096, 8193, 16384, 8192 };
        for (int j = 0; j < _countof(sizes); ++j)
        {
            int size = sizes[j], cap = j == 1 ? 257 : 4096;
            unsigned seek = j == 4 ? (unsigned)strtoul(argv[i+2], NULL, 10) : 0;
            printf("%s cap=%d bytes=%d seek=%u ", argv[i], cap, size, seek);
            int rc = compare(a, b, argv[i], cap, size, seek);
            if (rc) { printf("FAIL %d\n", rc); failed = 1; }
        }
    }
    return failed;
}

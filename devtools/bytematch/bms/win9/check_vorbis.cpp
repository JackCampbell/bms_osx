// Headless comparison of two VAudio002 decoders on generated Ogg files.
#include <windows.h>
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
    typedef void *(__cdecl *Factory)(const char *, int *);
    HMODULE library = LoadLibraryA(path);
    if (!library) return NULL;
    Factory factory = (Factory)GetProcAddress(library, "CreateInterface");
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

int main(int argc, char **argv)
{
    if (argc != 5) return 1;
    setvbuf(stdout, NULL, _IONBF, 0);
    IVAudio *a = openDecoder("original.dll"), *b = openDecoder("candidate.dll");
    if (!a || !b) { printf("factory failure %lu\n", GetLastError()); return 2; }
    int failed = 0;
    for (int i = 1; i <= 2; ++i)
    {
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

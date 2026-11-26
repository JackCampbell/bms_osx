// The loader test stages this dylib in bin/ with the lib prefix.
#include <string.h>

extern "C" __attribute__((visibility("default")))
void *CreateInterface(const char *name, int *status)
{
    static int value = 362890;
    const bool matches = strcmp(name, "CoreFixture001") == 0;
    if (status)
        *status = matches ? 0 : 1;
    return matches ? &value : nullptr;
}

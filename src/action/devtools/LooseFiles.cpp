// settings.ini's LooseFileDir=<folder>: files read from that folder instead of the disc's archives, for playing data
// the archives do not have - a level bundle recovered from an earlier build, say (docs/prerelease-cached-filesys.md,
// "Playing an older level"). A file is taken from the folder when one there has the archive file's name; every other
// file still comes from the archives. Unset (the default), nothing is looked for.

#include "LooseFiles.h"

#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include "../../common/linux/win32Calls.h"
#endif

#include "../memory.h"

static char g_dir[240];
static bool g_read;

static const char *Dir(void) {
    if (!g_read) {
        GetPrivateProfileStringA("Settings", "LooseFileDir", "", g_dir, sizeof(g_dir), ".\\settings.ini");
        g_read = true;
        if (g_dir[0] != '\0')
            printf("[loose] files in %s are read instead of the archives' copies\n", g_dir);
    }
    return g_dir;
}

void *LooseFiles_Load(const char *name, MallocFlags allocType, int *sizeOut) {
    const char *dir = Dir();
    if (dir[0] == '\0')
        return NULL;

    char path[512];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        return NULL;

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    void *data = Mem_Malloc((size_t)size, allocType, 0);
    size_t got = fread(data, 1, (size_t)size, file);
    fclose(file);
    if (got != (size_t)size) {
        printf("[loose] short read of %s: %u of %ld bytes\n", path, (unsigned)got, size);
        Mem_Free(&data);
        return NULL;
    }
    printf("[loose] %s read from %s (%ld bytes)\n", name, path, size);

    if (sizeOut != NULL)
        *sizeOut = (int)size;
    return data;
}

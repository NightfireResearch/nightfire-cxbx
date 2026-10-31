// settings.ini's LooseFileDir=<folder>: files read from that folder instead of the disc's archives, for playing data
// the archives do not have - a level bundle recovered from an earlier build, say (docs/prerelease-cached-filesys.md,
// "Playing an older level"). A file is taken from the folder when one there has the archive file's name; every other
// file still comes from the archives. Unset (the default), nothing is looked for.
//
// LooseFileWeapons=older: the level bundles in that folder number their weapons as the earlier build's do, and their
// Drone, Pickup and Shooter placements are renumbered to this build's weapons as they are loaded.

#include "LooseFiles.h"

#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include "../../common/linux/win32Calls.h"
#endif

#include "../memory.h"
#include "../engine/parsemap.h"
#include "../game/obj/Pickup.h"

static char g_dir[240];
static bool g_olderWeapons;
static bool g_read;

static void ReadSettings(void) {
    if (g_read)
        return;
    g_read = true;
    GetPrivateProfileStringA("Settings", "LooseFileDir", "", g_dir, sizeof(g_dir), ".\\settings.ini");
    char weapons[16] = "";
    GetPrivateProfileStringA("Settings", "LooseFileWeapons", "", weapons, sizeof(weapons), ".\\settings.ini");
    g_olderWeapons = _stricmp(weapons, "older") == 0;
    if (g_dir[0] != '\0')
        printf("[loose] files in %s are read instead of the archives' copies%s\n", g_dir,
               g_olderWeapons ? ", level bundles' weapons renumbered from the earlier build's" : "");
}

// ---------------------------------------------------------------------------------------------------------------
// The earlier build's weapon numbers (weapon_data indices) and this build's: each pickup model both builds' bundles
// place, and the drones placed in both, give a pair. Numbers not here are the same in both.
// ---------------------------------------------------------------------------------------------------------------

static const struct { uint first, last, now; } kOlderWeapons[] = {
    {17, 20, 18},
    {21, 43, 24},
    {52, 52, 53},
    {53, 53, 54},
    {54, 54, 52},
    {55, 56, 58},
    {66, 66, 17},
    {69, 69, 71},
    {79, 79, 82},
    {107, 107, 110},
};

static uint NowWeapon(uint older) {
    for (size_t i = 0; i < sizeof(kOlderWeapons) / sizeof(kOlderWeapons[0]); i++) {
        if (older >= kOlderWeapons[i].first && older <= kOlderWeapons[i].last)
            return kOlderWeapons[i].now + (older - kOlderWeapons[i].first);
    }
    return older;
}

// The placement keys holding a weapon number
enum {
    DRONE_KEY_WEAPON = 9,
    DRONE_KEY_DRAW_WEAPON = 10,
    PICKUP_KEY_KIND = 0,
    PICKUP_KEY_ITEM = 1,     // a key's number for PICKUP_KIND_KEY
    SHOOTER_KEY_WEAPON = 1,
};

static PLACEMENT_KEY *FindKey(TARGET_PLACEMENT *placement, uint key) {
    PLACEMENT_KEY *keys = (PLACEMENT_KEY *)(placement + 1);
    for (uint i = 0; i < placement->keyCount; i++) {
        if (keys[i].key == key)
            return &keys[i];
    }
    return NULL;
}

static int Renumber(TARGET_PLACEMENT *placement, uint key) {
    PLACEMENT_KEY *pair = FindKey(placement, key);
    if (pair == NULL || NowWeapon(pair->value) == pair->value)
        return 0;
    pair->value = NowWeapon(pair->value);
    return 1;
}

// A graphics pack or map file's placement blocks
enum {
    BLOCK_MAP_DATA = 0x1a,
    BLOCK_END = 0x1d,
};

static int RenumberPack(uchar *pack, uint size) {
    if (size < 8 || *(uint *)pack != 0)   // the pack format's version
        return 0;
    int changed = 0;
    uint at = 4;
    while (at + 4 <= size) {
        uint word = *(uint *)(pack + at);
        uint type = word >> 24, blockSize = word & 0xffffff;
        if (blockSize < 4 || at + blockSize > size || type == BLOCK_END)
            break;
        if (type == BLOCK_MAP_DATA) {
            uchar *p = pack + at + 4, *end = pack + at + blockSize;
            while (p + sizeof(TARGET_PLACEMENT) <= end) {
                TARGET_PLACEMENT *placement = (TARGET_PLACEMENT *)p;
                if ((placement->placementType & 0xa000) == 0) {   // created as an object
                    switch (placement->placementType & 0xff) {
                    case Place_Drone:
                        changed += Renumber(placement, DRONE_KEY_WEAPON);
                        changed += Renumber(placement, DRONE_KEY_DRAW_WEAPON);
                        break;
                    case Place_Pickup: {
                        PLACEMENT_KEY *kind = FindKey(placement, PICKUP_KEY_KIND);
                        if (kind == NULL || kind->value != PICKUP_KIND_KEY)
                            changed += Renumber(placement, PICKUP_KEY_ITEM);
                        break;
                    }
                    case Place_Shooter:
                        changed += Renumber(placement, SHOOTER_KEY_WEAPON);
                        break;
                    }
                }
                p += sizeof(TARGET_PLACEMENT) + placement->keyCount * sizeof(PLACEMENT_KEY);
            }
        }
        at += blockSize;
    }
    return changed;
}

namespace {
// A bundle's header and directory: the entries' sizes, types and names, then their data in the same order
struct BundleHeader {
    uint dirSize;
    uint fileCount;
    uint unknown[6];
};
}

static void RenumberBundle(uchar *bundle, uint size) {
    BundleHeader *header = (BundleHeader *)bundle;
    if (size < sizeof(BundleHeader) || sizeof(BundleHeader) + header->dirSize > size)
        return;
    uchar *entry = bundle + sizeof(BundleHeader);
    uchar *dirEnd = entry + header->dirSize;
    uint data = sizeof(BundleHeader) + header->dirSize;
    int changed = 0;
    for (uint i = 0; i < header->fileCount && entry + 5 < dirEnd; i++) {
        uint length;
        memcpy(&length, entry, 4);   // entries are not aligned
        uint type = entry[4];
        const char *name = (const char *)entry + 5;
        entry += 5 + strlen(name) + 1;
        if (data + length > size)
            break;
        if (type <= 2 && name[0] == '0' && name[1] == '1')   // graphics packs and map files
            changed += RenumberPack(bundle + data, length);
        data += length;
    }
    printf("[loose] %d weapon numbers renumbered from the earlier build's\n", changed);
}

void *LooseFiles_Load(const char *name, MallocFlags allocType, int *sizeOut) {
    ReadSettings();
    if (g_dir[0] == '\0')
        return NULL;

    char path[512];
    snprintf(path, sizeof(path), "%s/%s", g_dir, name);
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

    if (g_olderWeapons && strncmp(name, "07", 2) == 0)   // a level bundle
        RenumberBundle((uchar *)data, (uint)size);

    if (sizeOut != NULL)
        *sizeOut = (int)size;
    return data;
}

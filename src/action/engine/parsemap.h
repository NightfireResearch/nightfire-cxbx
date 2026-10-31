#ifndef PARSEMAP_H_
#define PARSEMAP_H_

#include "../actionhelpers.h"
#include "../../driving/platform/Ptr32.h"

typedef enum {
    Place_Drone	                = 15,
    Place_Breakable	            = 32,
    Place_Ripples               = 33,
    Place_Ladder                = 34,
    Place_PlayerNewStartPos     = 36,
    Place_MPSpawnPoint          = 37,
    Place_MPObject              = 38,
    Place_GunTurret             = 39,
    Place_Sensor                = 40,
    Place_Switch                = 41,
    Place_SkyObject             = 42,
    Place_LeafGen               = 43,
    Place_Lightning             = 44,
    Place_AddNewStartPos2       = 45,
    Place_Lock                  = 46,
    Place_Copter                = 47,
    Place_Monitor               = 48,
    Place_FuseBox               = 49,
    Place_RainBox               = 50,
    Place_Hint                  = 51,
    Place_GunImp                = 52,
    Place_PCQWorm               = 53,
    Place_Sub                   = 54,
    Place_MiniSub               = 55,
    Place_SpaceLaser            = 56,
    Place_SpaceMissile          = 57,
    Place_Grapple               = 58,
    Place_DynamicObject         = 59,
    Place_Wire                  = 62,
    Place_CreepWall             = 63,
    Place_InverterTrigger       = 65,
    Place_Apocalypse            = 74,
    Place_Light                 = 78,
    Place_Rotor                 = 113,
    Place_Shooter               = 210,
    Place_Cloud                 = 212,
    Place_OneSided              = 213,
    Place_RigidBody             = 216,
    Place_ScriptPlayer          = 217,
    Place_Car                   = 218,
    Place_Door                  = 219,
    Place_Trigger               = 220,
    Place_Searchlight           = 222,
    Place_Env                   = 223,
    Place_Creature              = 224,
    Place_Destroy               = 225,
    Place_SS                    = 226,
    Place_Flicker               = 227,
    Place_Hurt                  = 228,
    Place_DroneCoverCorner      = 229,
    Place_DroneCoverLow         = 230,
    Place_ThirdCam              = 231,
    Place_TriggerLoadLevel      = 232,
    Place_DroneAIPoint          = 233,
    Place_TriggerTouchOnce      = 234,
    Place_TriggerTouch          = 235,
    Place_TriggerMultiplexIn    = 236,
    Place_TriggerMultiplexSIn   = 237,
    Place_TriggerMultiplexOut   = 238,
    Place_TriggerMultiplexOrIn  = 239,
    Place_Pickup                = 240,
    Place_DroneSpawner          = 241,
    Place_Emitter               = 242,
    Place_EnvTree               = 243,
    Place_TriggerMoviePlayer    = 244,
    Place_DroneAIVolume1        = 245,
    Place_DroneAIVolume2        = 248,
    Place_SoundTrigger          = 249,
    Place_ThirdIcon             = 250,
    Place_MusicTrigger          = 251,
    Place_Corona                = 252,
    Place_CamSubject            = 253,
    Place_Mine                  = 254,
    Place_Force_U32             = 0x7FFFFFFF
} ObjectPlacementType;

#pragma pack(push, 1)
// A placement record of a map file's placement block, its key pairs after it
typedef struct TARGET_PLACEMENT {
    ushort entityNum;
    char undef[2];
    HASHCODE glistHashcode;
    ObjectPlacementType placementType;
    _VECTOR pos;
    _VECTOR rot;
    quaternion_tag quat;
    _VECTOR scale;                  // 0x34
    ushort splinePoints;            // 0x40 - with a spline: the level_tag's
    ushort splineLength;            // 0x42
    ushort spline;                  // 0x44 - the map's path
    char _unknown46[2];
    uint keyCount;                  // 0x48 - the key pairs (PLACEMENT_KEY) after it
} TARGET_PLACEMENT;

typedef struct PLACEMENT_KEY {
    uint key;
    uint value;
} PLACEMENT_KEY;

static_assert(sizeof(TARGET_PLACEMENT) == 0x4c, "TARGET_PLACEMENT is 0x4c bytes");

static_assert(offsetof(TARGET_PLACEMENT, placementType) == 0x8, "Bad offset of placementType");
static_assert(offsetof(TARGET_PLACEMENT, pos) == 0xc, "Bad offset of pos");

// A block's header word, split (CurrentBH, DynamicBH)
typedef struct block_header_tag {
    uint size;
    uint identifier;
} block_header_tag;
extern block_header_tag DynamicBH;   // parsemap.cpp

// An object's placement keys as the create functions take them (0xb0 bytes): the placement's path and the values
// of its key pairs by key number. Each object's own placement struct names its keys.
struct level_tag {
    PlacementHeader header;     // 0x00
    uint keys[33];              // 0x2c
};
#pragma pack(pop)
static_assert(sizeof(level_tag) == 0xb0, "level_tag is 0xb0 bytes");

bool parsemap_parsemap(uint hashcode, bool secondPass);
void parseentityfixup_entity(cel_tag *cel, uint *flags, level_tag *keys);
bool parsemap_parsenextblock(char mainMap);
bool parsemap_handle_block_id(char mainMap);
void parsemap_block_map_header(void);
void parsemap_block_hashlist(void);
void parsemap_block_LOD(void);
void parsemap_block_palette_header(void);
void parsemap_block_palette_data_psx(void);
void parsemap_block_texture_data_Xbox(void);
void parsemap_block_portal_data(void);
void parsemap_block_map_data_static(void);
void parsemap_block_map_data_dynamic(block_header_tag *bh, uchar *block, uchar doCreation);
void parsemap_reset_to_block_memory_discard(void);
void parseentity_transform_bounding_box(cel_tag *cel);
void parsemap_block_entity_params(void);
void parsemap_block_Coll_Data_New(void);
void parsemap_create_dynamic_objects(TARGET_PLACEMENT* placement, level_tag* lvl, ObjectPlacementType type,
                                     celglist_tag* celglist, void* spline, void* next, char doCreation);

#endif // PARSEMAP_H_
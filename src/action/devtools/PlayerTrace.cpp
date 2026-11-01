#include "PlayerTrace.h"

#include "../actionhelpers.h"
#include "../game.h"
#include "../game/obj/Player.h"
#include "../engine/Collide.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------------------------
// A line a frame about player 1's collision capsule, for studying how it moves and what pushes it. On with
// settings.ini's PlayerTrace=on:
//
//   [ptrace] f=<frame> s=<substate> w=<weapon> wait=<animWait> root=<rootHeight> crouch=<headCrouchOffset>
//            pos=x,y,z cap=<top y>..<bottom y> r=<radius> push=x,y,z found=<bits> flags=<anim contact flags>
//
// and, for each hit in the frame's list, "[ptrace]   hit cel|obj <type> n=x,y,z d=<dist>". The capsule is as
// Player_Collision set it for the frame and the push is what the geometry gave it (Collide_Update clears both).
// ---------------------------------------------------------------------------------------------------------------

static bool TraceOn(void) {
    static int on = -1;
    if (on < 0) {
        char v[16] = "";
        GetPrivateProfileStringA("Settings", "PlayerTrace", "", v, sizeof(v), ".\\settings.ini");
        on = _stricmp(v, "on") == 0 || strcmp(v, "1") == 0;
    }
    return on != 0;
}

void PlayerTrace_Tick(void) {
    static unsigned frame = 0;
    if (!TraceOn())
        return;
    frame++;
    obj_tag *player = glb_players[0];
    if (player == NULL || player->extraObjectData == NULL || player->animState == NULL)
        return;
    BLData *bl = (BLData *)player->extraObjectData;
    HITTEST_tag *test = &bl->hitTest;
    printf("[ptrace] f=%u s=%d w=%d wait=%d root=%.4f crouch=%.4f pos=%.4f,%.4f,%.4f cap=%.4f..%.4f r=%.3f "
           "push=%.4f,%.4f,%.4f found=%x flags=%x\n",
           frame, (short)player->subState, player->animState->currentWeaponId, bl->animWait,
           player->animState->animObj.rootHeight, bl->headCrouchOffset, player->position.x, player->position.y,
           player->position.z, test->rayStart.y, test->rayEnd.y, test->radius, test->push.x, test->push.y,
           test->push.z, test->found, player->animState->animFlags);
    for (HITDATA_tag *hit = player->hitList; hit != NULL; hit = hit->next) {
        if (hit->hitObj != NULL)
            printf("[ptrace]   hit obj %d n=%.3f,%.3f,%.3f d=%.4f\n", (uchar)hit->hitObj->objectType,
                   hit->surfaceNormal.normal.x, hit->surfaceNormal.normal.y, hit->surfaceNormal.normal.z, hit->dist);
        else
            printf("[ptrace]   hit cel n=%.3f,%.3f,%.3f d=%.4f\n", hit->surfaceNormal.normal.x,
                   hit->surfaceNormal.normal.y, hit->surfaceNormal.normal.z, hit->dist);
    }
}

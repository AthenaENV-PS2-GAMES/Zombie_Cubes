#include "cutscene.h"
#include "map_runtime.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

static const ZCCutsceneBeat house_boss_beats[] = {
    {1.0f, 2.2f, 493.f, 2808.f, 3, "!", ""},
    {2.5f, 7.5f, 508.f, 2542.f, 2, "", ""},
    {7.6f, 10.5f, 490.f, 2520.f, 0, "A giant", "Zombie Cube?!"},
};

static const ZCCutsceneBeat house_gen_door_beats[] = {
    {0.8f, 3.0f, 2478.f, 1280.f, 0, "Hello?", ""},
    {3.1f, 5.4f, 2478.f, 1280.f, 0, "Is anyone", "in there?"},
    {5.5f, 7.8f, 2414.f, 1344.f, 0, "Yeah... But", "I got bit by"},
    {7.9f, 10.2f, 2414.f, 1344.f, 0, "a son of", "a square."},
    {10.3f, 12.6f, 2414.f, 1344.f, 0, "It's over for me,", "but you can make it."},
    {12.7f, 15.0f, 2414.f, 1344.f, 0, "There's a generator", "in here. Code is"},
    {15.1f, 17.5f, 2414.f, 1344.f, 0, "It's.. on the...", "signs..."},
};

static const ZCCutsceneBeat house_gen_inside_beats[] = {
    {0.6f, 2.6f, 2414.f, 1344.f, 0, "You did it...", ""},
    {2.7f, 5.0f, 2414.f, 1344.f, 0, "The generator", "needs gas."},
    {5.1f, 7.6f, 2414.f, 1344.f, 0, "Turn it on, then", "check bookshelf..."},
    {7.7f, 10.2f, 2414.f, 1344.f, 0, "The blue book", "without a label..."},
    {10.3f, 12.6f, 2414.f, 1344.f, 0, "Oh no! I'm", "transforming!"},
    {12.7f, 14.8f, 2414.f, 1344.f, 0, "RUN!!!", ""},
};

static const ZCCutsceneBeat lab_boss_beats[] = {
    {0.8f, 3.0f, 3152.f, 1638.f, 0, "Hey! It's", "you again!"},
    {3.1f, 4.2f, 3125.f, 1682.f, 3, "!", ""},
    {4.5f, 7.2f, 3152.f, 1840.f, 1, "INTRUDER", "ALERT!!"},
    {7.3f, 10.0f, 3152.f, 1840.f, 1, "TERMINATE", "EVERY-"},
    {10.1f, 12.8f, 3152.f, 1840.f, 1, "THING THAT", "MOVES!"},
};

static const ZCCutsceneBeat casino_boss_beats[] = {
    {0.8f, 3.2f, 800.f, 3168.f, 0, "Isn't that...?", ""},
    {3.4f, 6.2f, 800.f, 3009.f, 0, "It is! The robot", "from before!"},
    {6.4f, 9.2f, 800.f, 3009.f, 0, "Something seems", "different."},
    {9.4f, 11.8f, 800.f, 3009.f, 0, "Uh-oh...", ""},
};

void zc_cutscene_reset(ZCCutsceneState *cs, int map_id) {
    if (!cs) return;
    memset(cs, 0, sizeof *cs);
    cs->map_id = map_id;
}

static int overlaps(float px, float py, float rx, float ry, float rw, float rh) {
    return px + 32.f > rx && px < rx + rw && py + 32.f > ry && py < ry + rh;
}

static void start_scene(ZCCutsceneState *cs, int scene_id, float duration, float cx, float cy, int use_cam) {
    cs->active = 1;
    cs->scene_id = scene_id;
    cs->watched_mask |= (1u << scene_id);
    cs->time = 0.f;
    cs->duration = duration;
    cs->bar_progress = 0.f;
    cs->cam_x = cx;
    cs->cam_y = cy;
    cs->use_cam = use_cam;
    cs->shake_amp = 0.f;
}

int zc_cutscene_check_triggers(ZCCutsceneState *cs, int map_id, float px, float py, int floor) {
    if (!cs || cs->active) return 0;
    cs->map_id = map_id;
    if (map_id == ZC_MAP_HOUSE) {
        /* House Cracked Wall ambient dialog */
        if (!(cs->hint_shown_mask & 1u) && overlaps(px, py, 1632.f, 992.f, 160.f, 128.f)) {
            cs->hint_shown_mask |= 1u;
            cs->hint_line1 = "Looks like I could";
            cs->hint_line2 = "blow this wall up!";
            cs->hint_timer = 4.0f;
        }
        /* Cutscene 0: 2nd floor BigZombieCube intro */
        if (floor == 2 && !(cs->watched_mask & (1u << 0)) && overlaps(px, py, 272.f, 2784.f, 64.f, 64.f)) {
            start_scene(cs, 0, 11.0f, 495.f, 2520.f, 1);
            return 1;
        }
        /* Cutscene 1: Generator door dialog */
        if (!(cs->watched_mask & (1u << 1)) && overlaps(px, py, 2448.f, 1232.f, 64.f, 48.f)) {
            start_scene(cs, 1, 18.0f, 2461.f, 1310.f, 1);
            return 1;
        }
        /* Cutscene 2: Inside generator room */
        if (!(cs->watched_mask & (1u << 2)) && overlaps(px, py, 2448.f, 1290.f, 64.f, 48.f)) {
            start_scene(cs, 2, 15.2f, 2464.f, 1312.f, 1);
            return 1;
        }
    } else if (map_id == ZC_MAP_LAB) {
        if (!(cs->watched_mask & (1u << 1)) && overlaps(px, py, 3088.f, 1520.f, 96.f, 64.f)) {
            start_scene(cs, 1, 13.5f, 3120.f, 1780.f, 1);
            return 1;
        }
    } else if (map_id == ZC_MAP_CASINO) {
        if (!(cs->watched_mask & (1u << 0)) && overlaps(px, py, 752.f, 3440.f, 160.f, 80.f)) {
            start_scene(cs, 0, 12.2f, 768.f, 3040.f, 1);
            return 1;
        }
    }
    return 0;
}

void zc_cutscene_step(ZCCutsceneState *cs, float dt, int skip_pressed) {
    if (!cs) return;
    if (cs->hint_timer > 0.f) {
        cs->hint_timer -= dt;
        if (cs->hint_timer < 0.f) cs->hint_timer = 0.f;
    }
    if (!cs->active) return;
    if (skip_pressed && cs->time > 0.4f) {
        cs->active = 0;
        cs->bar_progress = 0.f;
        cs->shake_amp = 0.f;
        return;
    }
    cs->time += dt;
    cs->bar_progress += dt * 2.5f;
    if (cs->bar_progress > 1.f) cs->bar_progress = 1.f;
    /* Camera shake during House Boss roar */
    if (cs->map_id == ZC_MAP_HOUSE && cs->scene_id == 0 && cs->time >= 7.5f && cs->time <= 10.5f) {
        cs->shake_amp = 4.0f;
    } else {
        cs->shake_amp = 0.f;
    }
    if (cs->time >= cs->duration) {
        cs->active = 0;
        cs->bar_progress = 0.f;
        cs->shake_amp = 0.f;
    }
}

const ZCCutsceneBeat *zc_cutscene_current_beat(const ZCCutsceneState *cs) {
    if (!cs || !cs->active) return NULL;
    const ZCCutsceneBeat *arr = NULL;
    int count = 0;
    if (cs->map_id == ZC_MAP_HOUSE) {
        if (cs->scene_id == 0) { arr = house_boss_beats; count = (int)(sizeof(house_boss_beats)/sizeof(house_boss_beats[0])); }
        else if (cs->scene_id == 1) { arr = house_gen_door_beats; count = (int)(sizeof(house_gen_door_beats)/sizeof(house_gen_door_beats[0])); }
        else if (cs->scene_id == 2) { arr = house_gen_inside_beats; count = (int)(sizeof(house_gen_inside_beats)/sizeof(house_gen_inside_beats[0])); }
    } else if (cs->map_id == ZC_MAP_LAB && cs->scene_id == 1) {
        arr = lab_boss_beats; count = (int)(sizeof(lab_boss_beats)/sizeof(lab_boss_beats[0]));
    } else if (cs->map_id == ZC_MAP_CASINO && cs->scene_id == 0) {
        arr = casino_boss_beats; count = (int)(sizeof(casino_boss_beats)/sizeof(casino_boss_beats[0]));
    }
    for (int i = 0; i < count; i++) {
        if (cs->time >= arr[i].start_t && cs->time <= arr[i].end_t) return &arr[i];
    }
    return NULL;
}

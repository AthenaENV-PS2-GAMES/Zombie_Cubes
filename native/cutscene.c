#include "cutscene.h"
#include "map_runtime.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

/* Exact beats & coordinates from Cutscenes.java & CutsceneObject.java */
static const ZCCutsceneBeat house_boss_beats[] = {
    {3.75f, 4.60f, 493.f, 2808.f, 3, ZC_CS_SPEAKER_ZOMBIE, "!", ""},
    {6.90f, 13.0f, 508.f, 2542.f, 2, ZC_CS_SPEAKER_ZOMBIE, "", ""},
};

/* House Cutscene 1: Generator door dialog (Player at 2461,1248; Bob at 2400,1312) */
static const ZCCutsceneBeat house_gen_door_beats[] = {
    {1.0f,  3.8f,  2478.f, 1280.f, 0, ZC_CS_SPEAKER_PLAYER, "Hello?", ""},
    {4.0f,  6.8f,  2478.f, 1280.f, 0, ZC_CS_SPEAKER_PLAYER, "Is anyone", "in there?"},
    {7.0f,  9.8f,  2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB,    "Yeah... But", "I got bit by"},
    {10.0f, 12.8f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB,    "a son of", "a square."},
    {13.0f, 15.8f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB,    "It's over", "for me, but"},
    {16.0f, 18.8f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB,    "you can still", "make it."},
    {19.0f, 21.8f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB,    "There's a", "generator in"},
    {22.0f, 24.8f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB,    "here. The code", "for the door is"},
    {25.0f, 27.8f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB,    "It's..It's..", "on the..."},
    {28.0f, 30.8f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB,    "signs...", ""},
};

/* House Cutscene 2: Inside generator room (Bob transforms into Zombie Cube "Bob") */
static const ZCCutsceneBeat house_gen_inside_beats[] = {
    {1.6f,  4.4f,  2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB, "You did it...", ""},
    {4.6f,  7.4f,  2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB, "The generator", "needs gas."},
    {7.6f,  10.4f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB, "After you", "have turned"},
    {10.6f, 13.4f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB, "it on. Go to", "the bookshelf.."},
    {13.6f, 16.4f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB, "The.. blue book", "without a label..."},
    {16.6f, 19.4f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB, "Right side...", "pull out..."},
    {19.6f, 22.4f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB, "Oh no! I'm", "transforming!"},
    {22.6f, 25.4f, 2414.f, 1344.f, 0, ZC_CS_SPEAKER_BOB, "RUN!!!", ""},
};

/* Lab Cutscene 1: Robot Boss intro (Player at 3120,1606..1767; Robot at 3120,1856) */
static const ZCCutsceneBeat lab_boss_beats[] = {
    {1.8f,  4.2f,  3152.f, 1638.f, 0, ZC_CS_SPEAKER_PLAYER, "Hey! It's", "you again!"},
    {4.5f,  5.4f,  3125.f, 1682.f, 3, ZC_CS_SPEAKER_ZOMBIE, "!", ""},
    {9.2f,  12.0f, 3152.f, 1840.f, 1, ZC_CS_SPEAKER_ROBOT,  "INTRUDER", "ALERT!!"},
    {12.2f, 15.0f, 3152.f, 1840.f, 1, ZC_CS_SPEAKER_ROBOT,  "TERMINATE", "EVERY-"},
    {15.2f, 18.0f, 3152.f, 1840.f, 1, ZC_CS_SPEAKER_ROBOT,  "THING THAT", "MOVES!"},
};

/* Casino Cutscene 0: Robot Boss rematch (Player at 768,3136 -> 768,2977) */
static const ZCCutsceneBeat casino_boss_beats[] = {
    {2.5f,  5.5f,  800.f, 3168.f, 0, ZC_CS_SPEAKER_PLAYER, "Isn't that...?", ""},
    {9.5f,  12.8f, 800.f, 3009.f, 0, ZC_CS_SPEAKER_PLAYER, "It is! The robot", "from before!"},
    {13.5f, 16.8f, 800.f, 3009.f, 0, ZC_CS_SPEAKER_PLAYER, "Something seems", "different."},
    {21.5f, 24.5f, 800.f, 3009.f, 0, ZC_CS_SPEAKER_PLAYER, "Uh-oh...", ""},
};

static float lerpf(float a, float b, float t) {
    if (t <= 0.f) return a;
    if (t >= 1.f) return b;
    return a + (b - a) * t;
}

void zc_cutscene_reset(ZCCutsceneState *cs, int map_id) {
    if (!cs) return;
    memset(cs, 0, sizeof *cs);
    cs->map_id = map_id;
}

static int overlaps(float px, float py, float rx, float ry, float rw, float rh) {
    return px + 32.f > rx && px < rx + rw && py + 32.f > ry && py < ry + rh;
}

static void start_scene(ZCCutsceneState *cs, int scene_id, float duration, float cx, float cy, int use_cam, float px, float py) {
    cs->active = 1;
    cs->scene_id = scene_id;
    cs->watched_mask |= (1u << scene_id);
    cs->fired_events = 0;
    cs->time = 0.f;
    cs->duration = duration;
    cs->bar_progress = 0.f;
    cs->cam_x = cx;
    cs->cam_y = cy;
    cs->use_cam = use_cam;
    cs->shake_amp = 0.f;
    cs->move_player = 1;
    cs->player_x = px;
    cs->player_y = py;
    cs->bob_transforming = 0;
    cs->show_small_zombie = 0;
    cs->show_big_boss_actor = 0;
    cs->show_robot_actor = 0;
    cs->robot_actor_on = 0;
}

int zc_cutscene_check_triggers(ZCCutsceneState *cs, int map_id, float px, float py, int floor) {
    if (!cs || cs->active) return 0;
    cs->map_id = map_id;
    if (map_id == ZC_MAP_HOUSE) {
        /* House Cracked Wall ambient dialog */
        if (!(cs->hint_shown_mask & 1u) && overlaps(px, py, 1632.f, 992.f, 160.f, 128.f)) {
            cs->hint_shown_mask |= 1u;
            cs->hint_line1 = "Hmmm... That cracked wall...";
            cs->hint_line2 = "Maybe I could blow it up!";
            cs->hint_timer = 4.5f;
        }
        /* Cutscene 0: 2nd floor BigZombieCube intro (Cutscenes.java: 288, 2800, 32, 32) */
        if (floor == 2 && !(cs->watched_mask & (1u << 0)) && overlaps(px, py, 272.f, 2784.f, 64.f, 64.f)) {
            start_scene(cs, 0, 16.5f, 256.f, 2784.f, 1, 224.f, 2816.f);
            cs->show_small_zombie = 1;
            cs->small_zombie_x = 500.f;
            cs->small_zombie_y = 2790.f;
            cs->show_big_boss_actor = 1;
            cs->big_boss_x = 460.f;
            cs->big_boss_y = 2432.f;
            return 1;
        }
        /* Cutscene 1: Generator door dialog (Cutscenes.java: 2464, 1248, 32, 32) */
        if (!(cs->watched_mask & (1u << 1)) && overlaps(px, py, 2448.f, 1232.f, 64.f, 48.f)) {
            start_scene(cs, 1, 31.2f, 2461.f, 1248.f, 1, px, py);
            return 1;
        }
        /* Cutscene 2: Inside generator room - Bob transforms! (Cutscenes.java: 2464, 1290, 32, 32) */
        if (!(cs->watched_mask & (1u << 2)) && overlaps(px, py, 2448.f, 1290.f, 64.f, 48.f)) {
            start_scene(cs, 2, 26.2f, 2464.f, 1312.f, 1, px, py);
            return 1;
        }
    } else if (map_id == ZC_MAP_LAB) {
        if (!(cs->watched_mask & (1u << 1)) && overlaps(px, py, 3088.f, 1520.f, 96.f, 64.f)) {
            start_scene(cs, 1, 22.0f, 3120.f, 1606.f, 1, px, py);
            cs->show_small_zombie = 1;
            cs->small_zombie_x = 3132.f;
            cs->small_zombie_y = 1664.f;
            cs->show_robot_actor = 1;
            cs->robot_actor_on = 0;
            cs->robot_actor_x = 3120.f;
            cs->robot_actor_y = 1856.f;
            return 1;
        }
    } else if (map_id == ZC_MAP_CASINO) {
        if (!(cs->watched_mask & (1u << 0)) && overlaps(px, py, 752.f, 3440.f, 160.f, 80.f)) {
            start_scene(cs, 0, 25.0f, 768.f, 3136.f, 1, px, py);
            cs->show_robot_actor = 1;
            cs->robot_actor_on = 0;
            cs->robot_actor_x = 768.f;
            cs->robot_actor_y = 3040.f;
            return 1;
        }
    }
    return 0;
}

static uint32_t fire_once(ZCCutsceneState *cs, uint32_t bit) {
    if (cs->fired_events & bit) return 0;
    cs->fired_events |= bit;
    return bit;
}

static uint32_t finish_scene(ZCCutsceneState *cs) {
    uint32_t ev = 0;
    if (cs->map_id == ZC_MAP_HOUSE) {
        if (cs->scene_id == 0) {
            /* Ensure player ends INSIDE the boss arena (490, 2684) with door locked */
            cs->player_x = 490.f;
            cs->player_y = 2684.f;
            cs->move_player = 1;
            ev |= fire_once(cs, ZC_CS_EV_CLEAR_ENEMIES);
            ev |= fire_once(cs, ZC_CS_EV_LOCK_HOUSE_BOSS);
            ev |= fire_once(cs, ZC_CS_EV_SPAWN_HOUSE_BOSS);
        } else if (cs->scene_id == 1) {
            cs->player_x = 2461.f;
            cs->player_y = 1248.f;
            cs->move_player = 1;
        } else if (cs->scene_id == 2) {
            /* Bob finishes transforming into Zombie Cube "Bob" and chases player */
            cs->bob_transforming = 0;
            cs->bob_tile_removed = 1;
            cs->player_x = 2464.4f;
            cs->player_y = 1232.f;
            cs->move_player = 1;
            ev |= fire_once(cs, ZC_CS_EV_HIDE_BOB_TILE);
            ev |= fire_once(cs, ZC_CS_EV_SPAWN_BOB_ZOMBIE);
        }
    } else if (cs->map_id == ZC_MAP_LAB && cs->scene_id == 1) {
        cs->player_x = 3120.f;
        cs->player_y = 1567.f;
        cs->move_player = 1;
        ev |= fire_once(cs, ZC_CS_EV_CLEAR_ENEMIES);
        ev |= fire_once(cs, ZC_CS_EV_SPAWN_LAB_BOSS);
    } else if (cs->map_id == ZC_MAP_CASINO && cs->scene_id == 0) {
        cs->player_x = 768.f;
        cs->player_y = 2977.f;
        cs->move_player = 1;
        ev |= fire_once(cs, ZC_CS_EV_CLEAR_ENEMIES);
        ev |= fire_once(cs, ZC_CS_EV_SPAWN_CASINO_BOSS);
    }
    cs->active = 0;
    cs->bar_progress = 0.f;
    cs->shake_amp = 0.f;
    cs->show_small_zombie = 0;
    cs->show_big_boss_actor = 0;
    cs->show_robot_actor = 0;
    return ev;
}

uint32_t zc_cutscene_step(ZCCutsceneState *cs, float dt, int skip_pressed) {
    if (!cs) return 0;
    if (cs->hint_timer > 0.f) {
        cs->hint_timer -= dt;
        if (cs->hint_timer < 0.f) cs->hint_timer = 0.f;
    }
    if (!cs->active) {
        cs->move_player = 0;
        return 0;
    }
    if (skip_pressed && cs->time > 0.4f) {
        return finish_scene(cs);
    }
    uint32_t ev = 0;
    cs->time += dt;
    cs->bar_progress += dt * 2.5f;
    if (cs->bar_progress > 1.f) cs->bar_progress = 1.f;
    float t = cs->time;

    if (cs->map_id == ZC_MAP_HOUSE) {
        if (cs->scene_id == 0) {
            ev |= fire_once(cs, ZC_CS_EV_CLEAR_ENEMIES);
            /* Scripted player walk into the boss arena (Cutscenes.java lines 143-155) */
            if (t < 0.6f) {
                cs->player_x = lerpf(224.f, 256.f, t / 0.6f);
                cs->player_y = lerpf(2816.f, 2784.f, t / 0.6f);
            } else if (t < 3.6f) {
                cs->player_x = lerpf(256.f, 416.f, (t - 0.6f) / 3.0f);
                cs->player_y = 2784.f;
            } else if (t < 5.5f) {
                cs->player_x = 416.f;
                cs->player_y = 2784.f;
            } else if (t < 6.0f) {
                cs->player_x = lerpf(416.f, 490.f, (t - 5.5f) / 0.5f);
                cs->player_y = 2784.f;
            } else if (t < 6.8f) {
                cs->player_x = 490.f;
                cs->player_y = lerpf(2784.f, 2684.f, (t - 6.0f) / 0.8f);
            } else {
                cs->player_x = 490.f;
                cs->player_y = 2684.f;
                ev |= fire_once(cs, ZC_CS_EV_LOCK_HOUSE_BOSS);
                ev |= fire_once(cs, ZC_CS_EV_DOOR_CLOSE_SFX);
            }
            /* Small zombie runs down to BigZombieCube and then flees */
            if (t < 5.0f) {
                cs->small_zombie_x = 500.f;
                cs->small_zombie_y = 2790.f;
            } else if (t < 6.4f) {
                cs->small_zombie_x = 500.f;
                cs->small_zombie_y = lerpf(2790.f, 2522.f, (t - 5.0f) / 1.4f);
            } else if (t < 13.5f) {
                cs->small_zombie_x = 500.f;
                cs->small_zombie_y = 2522.f;
            } else if (t < 14.2f) {
                cs->small_zombie_x = lerpf(500.f, 575.f, (t - 13.5f) / 0.7f);
                cs->small_zombie_y = 2522.f;
            } else {
                cs->small_zombie_x = 575.f;
                cs->small_zombie_y = lerpf(2522.f, 2190.f, (t - 14.2f) / 2.0f);
            }
            /* Camera follows player then pans down to BigZombieCube */
            if (t < 6.4f) {
                cs->cam_x = cs->player_x;
                cs->cam_y = cs->player_y;
            } else if (t < 8.4f) {
                cs->cam_x = lerpf(490.f, 495.5f, (t - 6.4f) / 2.0f);
                cs->cam_y = lerpf(2684.f, 2500.f, (t - 6.4f) / 2.0f);
            } else {
                cs->cam_x = 495.5f;
                cs->cam_y = 2500.f;
            }
            if (t >= 13.0f) {
                ev |= fire_once(cs, ZC_CS_EV_ZOMBIE_MOAN_SFX);
                cs->shake_amp = (t <= 15.8f) ? 4.0f : 0.f;
            }
        } else if (cs->scene_id == 1) {
            /* House Cutscene 1: Player stands at (2461, 1248), camera pans slightly up to show both Player & Bob */
            cs->player_x = lerpf(cs->player_x, 2461.f, dt * 8.f);
            cs->player_y = lerpf(cs->player_y, 1248.f, dt * 8.f);
            if (t < 1.0f) {
                cs->cam_x = 2461.f;
                cs->cam_y = 1248.f;
            } else if (t < 3.0f) {
                cs->cam_x = 2461.f;
                cs->cam_y = lerpf(1248.f, 1310.f, (t - 1.0f) / 2.0f);
            } else {
                cs->cam_x = 2461.f;
                cs->cam_y = 1310.f;
            }
        } else if (cs->scene_id == 2) {
            /* House Cutscene 2: Player walks to (2464.4, 1312), Bob talks, transforms at t=19.6, Player backs off at t=23.5 */
            if (t < 1.5f) {
                cs->player_x = lerpf(cs->player_x, 2464.4f, dt * 6.f);
                cs->player_y = lerpf(cs->player_y, 1312.f, dt * 6.f);
            } else if (t >= 23.5f) {
                cs->player_x = 2464.4f;
                cs->player_y = lerpf(1312.f, 1232.f, (t - 23.5f) / 2.2f);
            } else {
                cs->player_x = 2464.4f;
                cs->player_y = 1312.f;
            }
            cs->cam_x = 2440.f;
            cs->cam_y = 1312.f;
            if (t >= 19.6f && !cs->bob_tile_removed) {
                cs->bob_transforming = 1;
                cs->bob_tile_removed = 1;
                ev |= fire_once(cs, ZC_CS_EV_HIDE_BOB_TILE);
            }
        }
    } else if (cs->map_id == ZC_MAP_LAB && cs->scene_id == 1) {
        ev |= fire_once(cs, ZC_CS_EV_CLEAR_ENEMIES);
        if (t < 2.0f) {
            cs->player_x = lerpf(cs->player_x, 3120.f, dt * 5.f);
            cs->player_y = lerpf(cs->player_y, 1606.f, dt * 5.f);
        } else if (t >= 5.8f && t < 8.5f) {
            cs->player_x = 3120.f;
            cs->player_y = lerpf(1606.f, 1767.f, (t - 5.8f) / 2.7f);
        } else if (t >= 18.8f) {
            cs->player_x = 3120.f;
            cs->player_y = lerpf(1767.f, 1567.f, (t - 18.8f) / 2.5f);
        }
        if (t >= 5.4f && t < 7.5f) {
            cs->small_zombie_y = lerpf(1664.f, 1824.f, (t - 5.4f) / 2.1f);
        } else if (t >= 18.2f) {
            cs->small_zombie_x = 3172.f;
            cs->small_zombie_y = lerpf(1824.f, 1424.f, (t - 18.2f) / 2.0f);
        }
        if (t >= 9.0f) {
            cs->robot_actor_on = 1;
            ev |= fire_once(cs, ZC_CS_EV_ROBOT_BOOT_SFX);
        }
        cs->cam_x = 3120.f;
        cs->cam_y = (t < 7.5f) ? cs->player_y : (t < 18.8f ? 1802.f : cs->player_y);
    } else if (cs->map_id == ZC_MAP_CASINO && cs->scene_id == 0) {
        ev |= fire_once(cs, ZC_CS_EV_CLEAR_ENEMIES);
        if (t < 3.0f) {
            cs->player_x = lerpf(cs->player_x, 768.f, dt * 4.f);
            cs->player_y = lerpf(cs->player_y, 3136.f, dt * 2.f);
        } else if (t >= 6.0f && t < 9.5f) {
            cs->player_x = 768.f;
            cs->player_y = lerpf(3136.f, 2977.f, (t - 6.0f) / 3.5f);
        } else if (t >= 9.5f) {
            cs->player_x = 768.f;
            cs->player_y = 2977.f;
        }
        if (t >= 17.5f) {
            cs->robot_actor_on = 1;
            ev |= fire_once(cs, ZC_CS_EV_ROBOT_BOOT_SFX);
            cs->robot_actor_x = lerpf(768.f, 672.f, (t - 17.5f) / 2.0f);
        }
        cs->cam_x = 768.f;
        cs->cam_y = 3040.f;
    }

    if (cs->time >= cs->duration) {
        ev |= finish_scene(cs);
    }
    return ev;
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

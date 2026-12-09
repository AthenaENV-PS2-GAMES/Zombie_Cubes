#ifndef ZC_CAMPAIGN_MAPS_H
#define ZC_CAMPAIGN_MAPS_H
#include "weapons.h"
#include <stdint.h>

#define ZC_MAX_DOORS 20
#define ZC_MAX_STAIRS 14
#define ZC_MAX_BOXES 8
#define ZC_MAX_KEYS 4
#define ZC_MAX_CRATES 14
#define ZC_MAX_SPAWNS 20

typedef struct { float x, y; int sideways, cost, key_bit; } ZCMapDoor;
typedef struct { float x, y, dx, dy; int from_floor, to_floor; } ZCMapStair;
typedef struct { float x, y; } ZCMapPos;
typedef struct { float x, y; int weapon_id, random_box; } ZCMapCrateDef;
typedef struct { float x, y; int floor; } ZCMapSpawn;

typedef struct {
    int door_count;
    ZCMapDoor doors[ZC_MAX_DOORS];
    int stair_count;
    ZCMapStair stairs[ZC_MAX_STAIRS];
    int box_count;
    ZCMapPos boxes[ZC_MAX_BOXES];
    int key_count;
    ZCMapPos keys[ZC_MAX_KEYS];
    int crate_count;
    ZCMapCrateDef crates[ZC_MAX_CRATES];
    int spawn_count;
    ZCMapSpawn spawns[ZC_MAX_SPAWNS];
    ZCMapPos suit_up, up_a_grade, generator, power_booster, trap_booster, ammo_booster;
    int has_generator, power_starts_on;
    float boss_trig_x, boss_trig_y, boss_trig_w, boss_trig_h;
    float boss_spawn_x, boss_spawn_y;
    int boss_kind; /* 1=BigZombieCube, 2=ZombieAssKicker3000 */
    int boss_hp[3]; /* easy, normal, hard */
    float boss_speed;
} ZCMapDef;

const ZCMapDef *zc_campaign_map_def(int map_id);

/* Map-specific runtime state for Lab, Plane, Casino */
typedef struct {
    uint32_t open_doors;
    uint32_t picked_keys;
    uint32_t keys_held;
    /* Lab */
    uint32_t picked_fuses;
    int fuses_held;
    int teleporter_active; /* bitmask 0..3 */
    float teleporter_cooldown;
    int blackboard_solved;
    /* Plane */
    int flappy_beat;
    int plane_going_down;
    float plane_timer; /* counts down from 300s */
    int autopilot_done;
    /* Casino */
    int elevator_open;
    int elevator_cursor;
    /* Plane Flappy Circle minigame */
    int flappy_active;
    float flappy_y, flappy_vy, flappy_wall_x, flappy_gap_y;
    int flappy_score;
    /* Plane Note */
    int note_open;
} ZCCampaignState;

void zc_campaign_reset(ZCCampaignState *st, int map_id);

#endif

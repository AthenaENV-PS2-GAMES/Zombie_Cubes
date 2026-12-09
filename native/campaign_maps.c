#include "campaign_maps.h"
#include "map_runtime.h"
#include <string.h>

static const ZCMapDef map_defs[ZC_MAP_COUNT] = {
    /* 0: House (kept for metadata parity; House uses native/house_objects.c) */
    {
        .door_count = 0, .stair_count = 0, .box_count = 4,
        .boxes = {{608,896},{1440,544},{2400,1344},{1792,1088}},
        .suit_up = {1408,1408}, .up_a_grade = {480,2812}, .generator = {2496,1344},
        .power_booster = {928,1248}, .trap_booster = {1216,832}, .ammo_booster = {1856,1408},
        .has_generator = 1, .power_starts_on = 0,
        .boss_trig_x = 288, .boss_trig_y = 2800, .boss_trig_w = 32, .boss_trig_h = 32,
        .boss_spawn_x = 460, .boss_spawn_y = 2432, .boss_kind = 1, .boss_hp = {300,400,500}, .boss_speed = 1.5f
    },
    /* 1: Laboratory (150x75) - World.java lines 302-351 & Laboratory.tmx */
    {
        .door_count = 14,
        .doors = {
            {960,704,0,500,0},{800,608,0,1000,0},{768,512,0,750,0},{480,608,0,1250,0},
            {704,896,0,5000,1},{1120,992,0,5000,1},{2208,1568,0,1000,0},{2304,1568,0,750,0},
            {2400,1728,0,5000,2},{2464,1568,0,750,0},{3488,352,0,750,0},{3936,352,0,1000,0},
            {544,1952,1,1000,0},{768,1920,1,750,0}
        },
        .stair_count = 12,
        .stairs = {
            {864,928,2240,670,1,0},{2240,704,864,960,0,1},
            {2048,480,992,864,0,1},{1024,864,2088,480,1,0},
            {2240,288,2400,1760,0,-1},{2400,1792,2240,320,-1,0},
            {2432,480,3120,1440,0,-1},{3120,1408,2384,480,-1,0},
            {3120,1952,3328,544,-1,-2},{3296,544,3120,1920,-2,-1},
            {1120,1088,1056,2048,1,2},{1088,2048,1120,1056,2,1}
        },
        .box_count = 4,
        .boxes = {{2016,1344},{1024,384},{2560,1440},{416,1024}},
        .key_count = 3,
        .keys = {{672,832},{2400,1664},{2464,1440}},
        .crate_count = 12,
        .crates = {
            {576,1184,ZC_WEP_SHOTGUN,0},{480,864,ZC_WEP_UZI,0},{928,480,ZC_WEP_MACHINE_GUN,0},
            {1056,1792,ZC_WEP_BURST_GUN,0},{2496,1696,ZC_WEP_BOW,0},{2080,640,ZC_WEP_REVOLVER,0},
            {2016,1536,ZC_WEP_PISTOL,0},{992,672,ZC_WEP_RIFLE,0},{2368,320,ZC_WEP_CAL50,0},
            {640,480,ZC_WEP_PISTOL,1},{2080,320,ZC_WEP_LIGHT_MACHINE_GUN,0},{3712,672,ZC_WEP_SAWED_OFF,0}
        },
        .spawn_count = 14,
        .spawns = {
            {32,1120,1},{1472,1408,1},{1472,640,1},{640,128,1},{32,672,1},
            {1632,2176,-1},{3296,2176,-1},{3680,2176,-1},{1632,1088,-1},
            {2912,32,-2},{3712,32,-2},{2912,896,-2},{32,2272,2},{768,1536,2}
        },
        .suit_up = {704,1984}, .up_a_grade = {2368,636}, .generator = {2304,672},
        .power_booster = {4064,672}, .trap_booster = {544,672}, .ammo_booster = {960,2048},
        .has_generator = 0, .power_starts_on = 0,
        .boss_trig_x = 3104, .boss_trig_y = 1536, .boss_trig_w = 64, .boss_trig_h = 32,
        .boss_spawn_x = 3120, .boss_spawn_y = 1856, .boss_kind = 2, .boss_hp = {400,500,600}, .boss_speed = 1.5f
    },
    /* 2: Plane (77x200) - World.java lines 373-405 & Plane.tmx */
    {
        .door_count = 10,
        .doors = {
            {480,512,0,1000,0},{736,512,0,750,0},{608,1344,0,1250,0},{512,2048,0,1000,0},
            {736,1536,0,750,0},{1824,928,0,5000,1},{1984,1024,0,5000,2},{1856,1248,0,1000,0},
            {1888,2400,1,500,0},{1696,2720,0,5000,4}
        },
        .stair_count = 9,
        .stairs = {
            {820,992,2048,1216,1,0},{608,480,1696,992,1,0},{1664,1024,608,448,0,1},
            {416,1184,1696,2144,1,0},{1664,2176,448,1216,0,1},{800,1376,2016,2400,1,0},
            {2048,2432,800,1408,0,1},{416,2368,1696,2752,1,0},{1664,2784,448,2368,0,1}
        },
        .box_count = 7,
        .boxes = {{800,416},{800,1184},{800,1504},{416,2432},{1952,1824},{1664,2656},{1856,1024}},
        .key_count = 3,
        .keys = {{1984,960},{1952,2720},{1856,704}},
        .crate_count = 12,
        .crates = {
            {1888,768,ZC_WEP_MACHINE_GUN,0},{1664,576,ZC_WEP_SHOTGUN,0},{1664,1216,ZC_WEP_UZI,0},
            {1920,1312,ZC_WEP_SHOTGUN,0},{1856,1760,ZC_WEP_BURST_GUN,0},{2016,1952,ZC_WEP_PISTOL,1},
            {2016,2784,ZC_WEP_BAZOOKA,0},{1888,2784,ZC_WEP_CAL50,0},{544,1504,ZC_WEP_RIFLE,0},
            {640,2144,ZC_WEP_REVOLVER,0},{1664,2400,ZC_WEP_LIGHT_MACHINE_GUN,0},{1696,928,ZC_WEP_SAWED_OFF,0}
        },
        .spawn_count = 10,
        .spawns = {
            {608,160,1},{448,1120,1},{736,1088,1},{1696,864,0},{2048,864,0},
            {1792,1312,0},{1952,2272,0},{448,2240,1},{768,2272,1},{1792,2784,0}
        },
        .suit_up = {1664,2592}, .up_a_grade = {736,2428}, .generator = {0,0},
        .power_booster = {416,1504}, .trap_booster = {416,480}, .ammo_booster = {1824,2592},
        .has_generator = 0, .power_starts_on = 1,
        .boss_trig_x = 0, .boss_trig_y = 0, .boss_trig_w = 0, .boss_trig_h = 0,
        .boss_spawn_x = 0, .boss_spawn_y = 0, .boss_kind = 0, .boss_hp = {0,0,0}, .boss_speed = 0
    },
    /* 3: Casino (115x117) - World.java lines 406-452 & Casino.tmx */
    {
        .door_count = 19,
        .doors = {
            {640,640,0,1000,0},{1856,320,1,750,0},{1728,416,0,500,0},{3072,288,1,750,0},
            {2880,864,0,5000,1},{416,2112,0,1250,0},{416,1888,0,1000,0},{544,1760,0,750,0},
            {736,1824,1,750,0},{736,1664,0,500,0},{1664,1728,0,900,0},{1760,1888,1,750,0},
            {1856,1728,0,500,0},{1920,1952,1,650,0},{2016,1728,0,500,0},{2112,2048,1,1000,0},
            {2240,2016,0,5000,2},{2240,1568,0,1250,0},{2368,1568,0,750,0}
        },
        .stair_count = 12,
        .stairs = {
            {864,736,2048,704,1,2},{2080,736,832,704,2,1},
            {2080,224,3264,256,2,3},{3296,224,2048,256,3,2},
            {3200,960,768,2176,3,4},{736,2208,3232,928,4,3},
            {2944,960,448,2176,3,4},{480,2208,2912,928,4,3},
            {480,1472,1984,1504,4,5},{1952,1472,480,1504,5,4},
            {736,1472,2240,1504,4,5},{2208,1472,736,1504,5,4}
        },
        .box_count = 5,
        .boxes = {{416,352},{1632,224},{3296,384},{512,1856},{1632,1472}},
        .key_count = 2,
        .keys = {{2368,1504},{2368,2176}},
        .crate_count = 12,
        .crates = {
            {736,608,ZC_WEP_REVOLVER,0},{544,832,ZC_WEP_PISTOL,0},{1664,384,ZC_WEP_SHOTGUN,0},
            {2880,320,ZC_WEP_MACHINE_GUN,0},{2944,832,ZC_WEP_PISTOL,1},{3264,960,ZC_WEP_BAZOOKA,0},
            {640,1536,ZC_WEP_BOW,0},{672,1856,ZC_WEP_BURST_GUN,0},{800,2208,ZC_WEP_RIFLE,0},
            {800,3328,ZC_WEP_CAL50,0},{2304,1984,ZC_WEP_SAWED_OFF,0},{3136,320,ZC_WEP_LIGHT_MACHINE_GUN,0}
        },
        .spawn_count = 16,
        .spawns = {
            {32,96,1},{1216,96,1},{32,1184,1},{1216,1184,1},
            {1280,32,2},{2432,32,2},{1280,1184,2},{2432,1184,2},
            {2496,32,3},{3648,32,3},{32,1248,4},{1216,1248,4},
            {32,2432,4},{1280,1248,5},{2752,1248,5},{1280,2432,5}
        },
        .suit_up = {2848,960}, .up_a_grade = {1728,2204}, .generator = {3168,832},
        .power_booster = {2368,2208}, .trap_booster = {2016,384}, .ammo_booster = {448,960},
        .has_generator = 1, .power_starts_on = 0,
        .boss_trig_x = 768, .boss_trig_y = 3456, .boss_trig_w = 128, .boss_trig_h = 64,
        .boss_spawn_x = 672, .boss_spawn_y = 3040, .boss_kind = 2, .boss_hp = {500,800,1000}, .boss_speed = 2.5f
    }
};

const ZCMapDef *zc_campaign_map_def(int map_id) {
    if (map_id < 0 || map_id >= ZC_MAP_COUNT) map_id = 0;
    return &map_defs[map_id];
}

void zc_campaign_reset(ZCCampaignState *st, int map_id) {
    if (!st) return;
    memset(st, 0, sizeof *st);
    if (map_id == ZC_MAP_LAB) st->teleporter_active = 1; /* Teleporter 1 starts active */
    st->plane_timer = 300.0f;
}

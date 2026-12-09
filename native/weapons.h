#ifndef ZC_WEAPONS_H
#define ZC_WEAPONS_H
#include <stdint.h>

typedef enum {
    ZC_WEP_PISTOL = 0,
    ZC_WEP_RIFLE = 1,
    ZC_WEP_UZI = 2,
    ZC_WEP_MACHINE_GUN = 3,
    ZC_WEP_SHOTGUN = 4,
    ZC_WEP_BAZOOKA = 5,
    ZC_WEP_REVOLVER = 6,
    ZC_WEP_BURST_GUN = 7,
    ZC_WEP_CAL50 = 8,
    ZC_WEP_BOW = 9,
    ZC_WEP_LASER_GUN = 10,
    ZC_WEP_LIGHT_MACHINE_GUN = 11,
    ZC_WEP_SAWED_OFF = 12,
    ZC_WEP_COUNT = 13
} ZCWeaponId;

typedef enum {
    ZC_BULLET_NORMAL = 0,
    ZC_BULLET_LASER = 1,
    ZC_BULLET_BLUE_LASER = 2,
    ZC_BULLET_ARROW = 3,
    ZC_BULLET_ROCKET = 4,
    ZC_BULLET_RICOCHET = 5,
    ZC_BULLET_GOLDEN = 6,
    ZC_BULLET_RED = 7,
    ZC_BULLET_GREY = 8
} ZCBulletType;

typedef enum {
    ZC_WSND_PISTOL = 0,
    ZC_WSND_RIFLE = 1,
    ZC_WSND_MACHINE_GUN = 2,
    ZC_WSND_SHOTGUN = 3,
    ZC_WSND_BAZOOKA = 4,
    ZC_WSND_BOW = 5,
    ZC_WSND_CAL50 = 6,
    ZC_WSND_LASER = 7,
    ZC_WSND_COUNT = 8
} ZCWeaponSoundId;

typedef struct {
    const char *name;
    float damage, up_damage;
    float speed, up_speed;
    float reload_time;
    float fire_delay, up_fire_delay;
    int magazine, up_magazine;
    int max_reserve, up_max_reserve, mag_level_bonus;
    int pellets, up_pellets;
    int pierce, up_pierce;
    int bullet_type, up_bullet_type;
    int crate_cost, ammo_cost, upgrade_cost;
    int use_pistol_hands;
    int pistol_hand_sprite;
    int use_accuracy;
    float max_accuracy;
    int semi_auto;
    int shot_sound;
    int wide_icon;
    float icon_scale, icon_ox, icon_oy;
} ZCWeaponSpec;

typedef struct {
    int32_t id;
    int32_t upgraded;
    int32_t magazine;
    int32_t reserve;
    int32_t max_reserve;
} ZCWeaponSlot;

typedef struct {
    ZCWeaponSlot slots[2];
    int32_t active;
    int32_t count;
    int32_t burst_active, burst_fired;
    float burst_timer, burst_aim_x, burst_aim_y;
    float accuracy;
    int32_t bow_drawing;
    float bow_bar;
    int32_t semi_locked;
    float dry_timer;
    uint32_t shot_serial, dry_serial;
    int32_t last_shot_sound;
} ZCWeaponInventory;

#define ZC_HOUSE_CRATE_COUNT 10

typedef struct {
    float x, y;
    int32_t weapon_id;
    int32_t random_box;
    int32_t rolled_weapon_id;
    float just_bought_timer;
    float icon_y;
    int32_t point_failed;
    float point_failed_timer;
    float floating_y;
    int32_t in_range;
} ZCWeaponCrate;

const ZCWeaponSpec *zc_weapon_spec(int id);
void zc_weapon_inv_reset(ZCWeaponInventory *inv);
void zc_weapon_equip(ZCWeaponInventory *inv, int id, int upgraded, int mag_level);
void zc_weapon_switch(ZCWeaponInventory *inv);
int zc_weapon_upgrade_cost(int id);
int zc_weapon_upgrade_slot(ZCWeaponInventory *inv, int slot, int *points, int mag_level);
void zc_weapon_muzzle_offset(int id, float aim_x, float aim_y, float *ox, float *oy);
int zc_weapon_aim_dir(float aim_x, float aim_y);
void zc_house_crates_init(ZCWeaponCrate crates[ZC_HOUSE_CRATE_COUNT]);
int zc_weapon_crate_in_range(const ZCWeaponCrate *c, float px, float py);
int zc_weapon_crate_buy(ZCWeaponCrate *c, ZCWeaponInventory *inv, int *points, float game_time, uint32_t rng_val, int mag_level);

#endif

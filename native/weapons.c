#include "weapons.h"
#include <math.h>
#include <string.h>

/* Exact parameters recovered from Weapon.java, WeaponCrate.java and NewUpgradeWeapon.java */
static const ZCWeaponSpec specs[ZC_WEP_COUNT] = {
    /* 0: Pistol */
    {"Pistol", 1.0f, 1.75f, 20.0f, 20.0f, 1.5f, 0.25f, 0.4f, 15, 30, 285, 350, 50, 1, 1, 1, 1,
     ZC_BULLET_NORMAL, ZC_BULLET_NORMAL, 500, 250, 4000, 1, 1, 0, 0.0f, 0, ZC_WSND_PISTOL, 0, 1.0f, 0.0f, -6.0f},
    /* 1: Rifle */
    {"Rifle", 5.0f, 7.5f, 22.0f, 22.0f, 1.85f, 1.0f, 0.9f, 10, 12, 90, 188, 10, 1, 1, 3, 5,
     ZC_BULLET_NORMAL, ZC_BULLET_RED, 1000, 500, 5000, 0, 0, 0, 0.0f, 0, ZC_WSND_RIFLE, 1, 0.75f, -16.0f, -8.0f},
    /* 2: Uzi */
    {"Uzi", 0.5f, 1.5f, 24.0f, 24.0f, 1.6f, 0.075f, 0.075f, 30, 50, 350, 550, 50, 1, 1, 1, 1,
     ZC_BULLET_NORMAL, ZC_BULLET_GOLDEN, 750, 300, 5000, 1, 1, 1, 25.0f, 0, ZC_WSND_PISTOL, 0, 0.9f, 0.0f, -8.0f},
    /* 3: Machine Gun */
    {"Machine Gun", 1.0f, 3.0f, 23.0f, 30.0f, 2.0f, 0.1f, 0.1f, 30, 60, 270, 440, 30, 1, 1, 1, 1,
     ZC_BULLET_NORMAL, ZC_BULLET_LASER, 1500, 750, 5000, 0, 0, 0, 0.0f, 0, ZC_WSND_MACHINE_GUN, 1, 0.75f, -16.0f, -12.0f},
    /* 4: Shotgun */
    {"Shotgun", 1.0f, 2.0f, 20.0f, 20.0f, 1.5f, 0.75f, 0.75f, 6, 10, 64, 128, 25, 8, 8, 1, 1,
     ZC_BULLET_NORMAL, ZC_BULLET_NORMAL, 1650, 800, 3500, 0, 0, 0, 0.0f, 0, ZC_WSND_SHOTGUN, 1, 0.75f, -16.0f, -10.0f},
    /* 5: Bazooka */
    {"Bazooka", 20.0f, 20.0f, 15.0f, 15.0f, 1.5f, 0.5f, 0.5f, 1, 1, 24, 9, 5, 1, 1, 1, 1,
     ZC_BULLET_ROCKET, ZC_BULLET_ROCKET, 1250, 600, 5000, 0, 0, 0, 0.0f, 0, ZC_WSND_BAZOOKA, 1, 0.65f, -16.0f, -16.0f},
    /* 6: Revolver */
    {"Revolver", 2.5f, 6.0f, 12.0f, 8.0f, 1.25f, 0.05f, 0.05f, 6, 12, 128, 288, 32, 1, 1, 1, 1,
     ZC_BULLET_NORMAL, ZC_BULLET_RICOCHET, 1400, 700, 4000, 0, 1, 0, 0.0f, 1, ZC_WSND_RIFLE, 0, 0.75f, 0.0f, -4.0f},
    /* 7: Burst Gun */
    {"Burst Gun", 2.0f, 2.0f, 20.0f, 20.0f, 2.0f, 0.75f, 0.75f, 25, 50, 225, 350, 25, 1, 1, 1, 1,
     ZC_BULLET_NORMAL, ZC_BULLET_NORMAL, 1500, 750, 6000, 0, 0, 0, 0.0f, 0, ZC_WSND_MACHINE_GUN, 1, 0.6f, -16.0f, -12.0f},
    /* 8: 50. Cal */
    {"50. Cal", 7.0f, 12.0f, 23.0f, 23.0f, 1.75f, 0.28f, 0.28f, 7, 14, 64, 236, 28, 1, 1, 1, 1,
     ZC_BULLET_NORMAL, ZC_BULLET_GREY, 1500, 750, 5000, 1, 1, 1, 40.0f, 0, ZC_WSND_CAL50, 1, 0.5f, -12.0f, -14.0f},
    /* 9: Bow */
    {"Bow", 10.0f, 10.0f, 5.0f, 5.0f, 1.5f, 0.25f, 0.25f, 1, 1, 70, 100, 20, 1, 1, 1, 1,
     ZC_BULLET_ARROW, ZC_BULLET_ROCKET, 1200, 600, 4000, 0, 0, 0, 0.0f, 0, ZC_WSND_BOW, 0, 0.5f, 0.0f, -6.0f},
    /* 10: Laser Gun */
    {"Laser Gun", 3.0f, 5.0f, 23.0f, 23.0f, 2.0f, 0.1f, 0.1f, 50, 75, 250, 425, 50, 1, 1, 1, 1,
     ZC_BULLET_LASER, ZC_BULLET_BLUE_LASER, 3000, 1500, 6000, 0, 0, 0, 0.0f, 0, ZC_WSND_LASER, 1, 0.75f, -16.0f, -9.0f},
    /* 11: Light Machine Gun */
    {"Light Machine Gun", 0.75f, 1.0f, 18.0f, 18.0f, 3.0f, 0.15f, 0.15f, 80, 120, 320, 680, 30, 1, 2, 1, 1,
     ZC_BULLET_NORMAL, ZC_BULLET_NORMAL, 1750, 800, 5000, 0, 0, 1, 20.0f, 0, ZC_WSND_MACHINE_GUN, 1, 0.75f, -16.0f, -9.0f},
    /* 12: Sawed Off */
    {"Sawed Off", 0.75f, 1.5f, 23.0f, 23.0f, 1.0f, 0.1f, 0.1f, 2, 4, 98, 196, 25, 8, 8, 1, 1,
     ZC_BULLET_NORMAL, ZC_BULLET_NORMAL, 1500, 750, 3500, 0, 0, 0, 0.0f, 1, ZC_WSND_SHOTGUN, 1, 0.75f, -16.0f, -9.0f},
};

const ZCWeaponSpec *zc_weapon_spec(int id) {
    if (id < 0 || id >= ZC_WEP_COUNT) return &specs[0];
    return &specs[id];
}

void zc_weapon_inv_reset(ZCWeaponInventory *inv) {
    memset(inv, 0, sizeof *inv);
    inv->count = 1;
    inv->active = 0;
    zc_weapon_equip(inv, ZC_WEP_PISTOL, 0, 0);
}

void zc_weapon_equip(ZCWeaponInventory *inv, int id, int upgraded, int mag_level) {
    if (!inv) return;
    if (id < 0 || id >= ZC_WEP_COUNT) id = ZC_WEP_PISTOL;
    const ZCWeaponSpec *s = &specs[id];
    ZCWeaponSlot *slot = &inv->slots[inv->active];
    slot->id = id;
    slot->upgraded = upgraded ? 1 : 0;
    slot->magazine = slot->upgraded ? s->up_magazine : s->magazine;
    int base_max = slot->upgraded ? s->up_max_reserve : s->max_reserve;
    slot->max_reserve = (id == ZC_WEP_BAZOOKA && slot->upgraded) ? 9 : base_max + mag_level * s->mag_level_bonus;
    slot->reserve = slot->max_reserve;
    inv->burst_active = 0;
    inv->burst_fired = 0;
    inv->bow_drawing = 0;
    inv->bow_bar = 0.0f;
    inv->accuracy = 0.0f;
    inv->semi_locked = 0;
}

void zc_weapon_switch(ZCWeaponInventory *inv) {
    if (!inv || inv->count < 2) return;
    inv->active = 1 - inv->active;
    inv->burst_active = 0;
    inv->burst_fired = 0;
    inv->bow_drawing = 0;
    inv->bow_bar = 0.0f;
    inv->accuracy = 0.0f;
    inv->semi_locked = 0;
}

int zc_weapon_upgrade_cost(int id) {
    return zc_weapon_spec(id)->upgrade_cost;
}

int zc_weapon_upgrade_slot(ZCWeaponInventory *inv, int slot_idx, int *points, int mag_level) {
    if (!inv || !points || slot_idx < 0 || slot_idx >= inv->count) return 0;
    ZCWeaponSlot *slot = &inv->slots[slot_idx];
    int cost = zc_weapon_upgrade_cost(slot->id);
    if (*points < cost) return 0;
    *points -= cost;
    int prev_active = inv->active;
    inv->active = slot_idx;
    zc_weapon_equip(inv, slot->id, 1, mag_level);
    inv->active = prev_active;
    return 1;
}

int zc_weapon_aim_dir(float aim_x, float aim_y) {
    if (aim_y > 0.3f && aim_x > 0.3f) return 2;
    if (aim_y > 0.3f && aim_x < -0.3f) return 8;
    if (aim_y < -0.3f && aim_x > 0.3f) return 4;
    if (aim_y < -0.3f && aim_x < -0.3f) return 6;
    if (aim_y > 0.3f) return 1;
    if (aim_y < -0.3f) return 5;
    if (aim_x < -0.3f) return 7;
    if (aim_x > 0.3f) return 3;
    return 1;
}

void zc_weapon_muzzle_offset(int id, float aim_x, float aim_y, float *ox, float *oy) {
    const ZCWeaponSpec *s = zc_weapon_spec(id);
    if (s->use_pistol_hands) {
        *ox = 0.0f;
        *oy = 0.0f;
        return;
    }
    int dir = zc_weapon_aim_dir(aim_x, aim_y);
    static const int dx[9] = {0, 12, 9, 6, -17, -12, -17, -12, 17};
    static const int dy[9] = {0, -2, -17, -12, -5, 0, 5, 12, 4};
    *ox = (float)dx[dir];
    *oy = (float)dy[dir];
}

/* House.tmx Objects layer (TMX Y converted to LibGDX Y-up: 2880 - y_tmx) */
void zc_house_crates_init(ZCWeaponCrate crates[ZC_HOUSE_CRATE_COUNT]) {
    static const struct { float x, y; int id, rnd; } def[ZC_HOUSE_CRATE_COUNT] = {
        {800.0f,  896.0f,  ZC_WEP_UZI,         0},
        {1312.0f, 800.0f,  ZC_WEP_MACHINE_GUN, 0},
        {2528.0f, 1248.0f, ZC_WEP_BOW,         0},
        {1408.0f, 1248.0f, ZC_WEP_SHOTGUN,     0},
        {960.0f,  1152.0f, ZC_WEP_BURST_GUN,   0},
        {1536.0f, 1248.0f, ZC_WEP_RIFLE,       0},
        {2016.0f, 1376.0f, ZC_WEP_CAL50,       0},
        {352.0f,  2816.0f, ZC_WEP_BAZOOKA,     0},
        {1312.0f, 704.0f,  ZC_WEP_PISTOL,      1}, /* Random Box */
        {1152.0f, 1472.0f, ZC_WEP_SAWED_OFF,   0},
    };
    memset(crates, 0, sizeof(ZCWeaponCrate) * ZC_HOUSE_CRATE_COUNT);
    for (int i = 0; i < ZC_HOUSE_CRATE_COUNT; i++) {
        crates[i].x = def[i].x;
        crates[i].y = def[i].y;
        crates[i].weapon_id = def[i].id;
        crates[i].random_box = def[i].rnd;
        crates[i].rolled_weapon_id = def[i].id;
        crates[i].just_bought_timer = -10.0f;
    }
}

int zc_weapon_crate_in_range(const ZCWeaponCrate *c, float px, float py) {
    if (!c) return 0;
    /* WeaponCrate.java: weaponCreateRectRange.set(x, y - 32, 64, 72) */
    return px < c->x + 64.0f && px + 32.0f > c->x &&
           py < c->y - 32.0f + 72.0f && py + 32.0f > c->y - 32.0f;
}

int zc_weapon_crate_buy(ZCWeaponCrate *c, ZCWeaponInventory *inv, int *points, float game_time, uint32_t rng_val, int mag_level) {
    if (!c || !inv || !points) return 0;
    if (game_time - c->just_bought_timer <= 3.0f) return 0;
    ZCWeaponSlot *cur = &inv->slots[inv->active];
    int same = (!c->random_box && c->weapon_id == cur->id);
    const ZCWeaponSpec *s = zc_weapon_spec(c->weapon_id);
    int cost = c->random_box ? 1250 : (same ? s->ammo_cost : s->crate_cost);
    if (*points < cost) {
        c->point_failed = 1;
        c->point_failed_timer = game_time;
        return -1; /* insufficient points -> play buzz */
    }
    *points -= cost;
    if (same) {
        /* buyAmmo: refills weapon keeping its upgrade state? WeaponCrate.java lines 224-225 calls setWeapon(weaponInside) preserving weaponUpgraded! */
        zc_weapon_equip(inv, c->weapon_id, cur->upgraded, mag_level);
    } else {
        int target_id = c->random_box ? (int)(rng_val % ZC_WEP_COUNT) : c->weapon_id;
        if (c->random_box) c->rolled_weapon_id = target_id;
        if (inv->count == 1) {
            inv->count = 2;
            inv->active = 1;
        }
        zc_weapon_equip(inv, target_id, 0, mag_level);
    }
    c->just_bought_timer = game_time;
    c->icon_y = 0.0f;
    c->point_failed = 0;
    return 1;
}

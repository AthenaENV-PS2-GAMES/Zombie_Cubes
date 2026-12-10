#include "profile.h"
#include <stdlib.h>
#include <string.h>
#ifndef ZC_HOST_PROFILE_ONLY
#include <athena/memcard.h>
#include "save.h"
#endif

#define PROFILE_MAGIC 0x5a435052u
#define PROFILE_VERSION 3u
#define PROFILE_PATH "/ZOMBIECUBES/profile.bin"

/* All 47 original achievements from Achievements.java & achievementSpriteSheet.png.
 * Indices 0..13 preserve compatibility with existing host profile tests. */
const ZCAchievementDef zc_achievements[ZC_ACHIEVEMENT_COUNT] = {
    /* 0  */ {"Only The Beginning", "Kill your first Zombie Cube", 0, 32},
    /* 1  */ {"Warmed up", "Reach wave 5", 160, 32},
    /* 2  */ {"Level 10 Reached", "Reach wave 10", 32, 64},
    /* 3  */ {"Level 25 Reached", "Reach wave 25", 64, 64},
    /* 4  */ {"House Map Completed", "Defeat the House boss", 192, 32},
    /* 5  */ {"Lab Map Completed", "Defeat the Laboratory boss", 224, 32},
    /* 6  */ {"Plane Map Completed", "Save the Plane", 0, 64},
    /* 7  */ {"Casino Completed!", "Defeat the Casino boss", 128, 160},
    /* 8  */ {"This is gonna hurt", "Upgrade a weapon / max Weapon", 160, 96},
    /* 9  */ {"Medical Degree Achieved", "All 3 Boosters / max HealthKit", 224, 96},
    /* 10 */ {"MacGyver would be proud", "Discover all 4 traps", 0, 128},
    /* 11 */ {"Down you go!", "Kill 100 Zombie Cubes", 32, 32},
    /* 12 */ {"Why do you even try?", "Kill 1,000 Zombie Cubes", 64, 32},
    /* 13 */ {"Zombie Cube Destroyer", "Kill 10,000 Zombie Cubes", 96, 32},
    /* 14 */ {"Okay, now it's ridiculous...", "Kill 100,000 Zombie Cubes", 128, 32},
    /* 15 */ {"Halfway there", "Reach wave 50", 96, 64},
    /* 16 */ {"Didn't think this was possible", "Reach wave 100", 128, 64},
    /* 17 */ {"Cubelock Holmes", "Move the secret bookshelf", 160, 64},
    /* 18 */ {"Binary Expert 110110", "Solve the Lab blackboard", 192, 64},
    /* 19 */ {"Never again...", "Beat Flappy Circle in Plane", 224, 64},
    /* 20 */ {"Consolation Prize", "Die on wave 1", 0, 96},
    /* 21 */ {"Reached Player Level 10", "Reach Rank 10", 32, 96},
    /* 22 */ {"OVER 9000...eh, 24", "Reach Rank 25", 64, 96},
    /* 23 */ {"Only 50 more!", "Reach Rank 50", 96, 96},
    /* 24 */ {"Pew pew!", "Find the Lab laser secret", 128, 96},
    /* 25 */ {"Luckiest person still alive", "Max out Luck upgrade", 192, 96},
    /* 26 */ {"Bow Master", "Get 50 kills with Bow", 32, 128},
    /* 27 */ {"Rifle Master", "Get 50 kills with Rifle", 64, 128},
    /* 28 */ {"Machine Gun Master", "Get 50 kills with Machine Gun", 96, 128},
    /* 29 */ {"Uzi Master", "Get 50 kills with Uzi", 128, 128},
    /* 30 */ {"Shotgun Master", "Get 50 kills with Shotgun", 160, 128},
    /* 31 */ {"Bazooka Master", "Get 50 kills with Bazooka", 192, 128},
    /* 32 */ {"Bug Abuser", "Discover a secret edge case", 224, 128},
    /* 33 */ {"Point Collector", "Earn 10,000 total points", 0, 160},
    /* 34 */ {"Point Collector 2", "Earn 100,000 total points", 32, 160},
    /* 35 */ {"Millionaire", "Earn 1,000,000 total points", 64, 160},
    /* 36 */ {"Revolver Master!", "Get 50 kills with Revolver", 96, 160},
    /* 37 */ {"I'm sorry, my friend...", "Defeat a turned friend", 160, 160},
    /* 38 */ {"Reached Player Level 75!", "Reach Rank 75", 192, 160},
    /* 39 */ {"No life status achieved!", "Reach Rank 100", 224, 160},
    /* 40 */ {"Too easy for me!", "Reach wave 10 on Hard", 0, 192},
    /* 41 */ {"Still too easy for me!", "Reach wave 25 on Hard", 32, 192},
    /* 42 */ {"I'm kinda a game dev now!", "Play a 2P split-screen match", 64, 192},
    /* 43 */ {"Burst Gun Master!", "Get 50 kills with Burst Gun", 96, 192},
    /* 44 */ {"50. Cal Master!", "Get 50 kills with 50. Cal", 128, 192},
    /* 45 */ {"Light Machine Gun Master!", "Get 50 kills with LMG", 160, 192},
    /* 46 */ {"Sawed Off Master!", "Get 50 kills with Sawed Off", 192, 192},
};

static const char *skin_names[ZC_SKIN_COUNT] = {
    "Original", "Robot", "Blue", "Zombie Cube", "Eyes", "Googly Eyes", "Smiley",
    "Orange", "White", "Very First", "Lenny", "Mini Gusta", "Zebra", "Mini Cubes",
    "Light Bulb", "Transparent", "Inverted", "Old Times", "Wrong Way", "Clock",
    "Cheese", "Pizza", "Cookie", "Cake", "Hat", "Old", "Santa", "Bonus"
};

static const int skin_costs[ZC_SKIN_COUNT] = {
    0, 10000, 1000, 10000, 1750, 2000, 2500,
    1000, 1000, 1000, 10000, 7500, 2500, 1500,
    3000, 10000, 3500, 5000, 5000, 4000,
    10000, 10000, 10000, 10000, 10000, 5000, 10000, 5000
};

#ifndef ZC_HOST_PROFILE_ONLY
static uint32_t profile_hash(const ZCProfile *p) {
    const unsigned char *b = (const unsigned char *)p + 16;
    size_t n = sizeof(*p) - 16;
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}
#endif

const char *zc_skin_name(int id) {
    if (id < 0 || id >= ZC_SKIN_COUNT) return skin_names[0];
    return skin_names[id];
}

int zc_skin_cost(int id) {
    if (id < 0 || id >= ZC_SKIN_COUNT) return 0;
    return skin_costs[id];
}

int zc_profile_unlock_achievement(ZCProfile *p, int idx) {
    if (!p || idx < 0 || idx >= ZC_ACHIEVEMENT_COUNT) return 0;
    uint64_t bit = 1ull << idx;
    if (p->achievements & bit) return 0;
    p->achievements |= bit;
    return 1;
}

int zc_profile_achievement_count(const ZCProfile *p) {
    if (!p) return 0;
    int n = 0;
    for (int i = 0; i < ZC_ACHIEVEMENT_COUNT; i++)
        if (p->achievements & (1ull << i)) n++;
    return n;
}

int zc_profile_buy_skin(ZCProfile *p, int id) {
    if (!p || id < 0 || id >= ZC_SKIN_COUNT) return 0;
    if (p->unlocked_skins & (1u << id)) {
        p->selected_skin = id;
        return 1;
    }
    int cost = zc_skin_cost(id);
    if (p->zc_points < cost) return 0;
    p->zc_points -= cost;
    p->unlocked_skins |= (1u << id);
    p->selected_skin = id;
    return 1;
}

int zc_profile_spend_skill(ZCProfile *p, int stat) {
    if (!p || p->skill_points <= 0) return 0;
    int32_t *target = NULL;
    if (stat == 0) target = &p->skill_damage;
    else if (stat == 1) target = &p->skill_point_gain;
    else if (stat == 2) target = &p->skill_speed;
    else if (stat == 3) target = &p->skill_luck;
    else return 0;
    if (*target >= ZC_SKILL_MAX) return 0;
    (*target)++;
    p->skill_points--;
    if (p->skill_luck >= ZC_SKILL_MAX) zc_profile_unlock_achievement(p, 25);
    return 1;
}

int zc_profile_perm_upgrade_cost(int level) {
    if (level < 0) level = 0;
    return 1000 * (level + 1);
}

int zc_profile_buy_perm_upgrade(ZCProfile *p, int kind) {
    if (!p) return 0;
    int32_t *target = NULL;
    if (kind == 0) target = &p->perm_weapon;
    else if (kind == 1) target = &p->perm_luck;
    else if (kind == 2) target = &p->perm_health;
    else return 0;
    if (*target >= ZC_PERM_UPGRADE_MAX) return 0;
    int cost = zc_profile_perm_upgrade_cost(*target);
    if (p->zc_points < cost) return 0;
    p->zc_points -= cost;
    (*target)++;
    if (kind == 0 && *target >= ZC_PERM_UPGRADE_MAX) zc_profile_unlock_achievement(p, 8);
    if (kind == 1 && *target >= ZC_PERM_UPGRADE_MAX) zc_profile_unlock_achievement(p, 25);
    if (kind == 2 && *target >= ZC_PERM_UPGRADE_MAX) zc_profile_unlock_achievement(p, 9);
    return 1;
}

void zc_profile_defaults(ZCProfile *p) {
    if (!p) return;
    memset(p, 0, sizeof *p);
    p->magic = PROFILE_MAGIC;
    p->version = PROFILE_VERSION;
    p->size = sizeof *p;
    p->sfx_volume = 100;
    p->music_volume = 45;
    p->rank = 1;
    p->unlocked_skins = 1u; /* Original skin unlocked */
    p->selected_skin_p2 = 0;
}

void zc_profile_record_match(ZCProfile *p, int map_id, int difficulty, int wave, int kills, int points, int boss_defeated, uint32_t discovered, int weapon_upgraded, int all_boosters) {
    if (!p) return;
    int old_rank = p->rank > 0 ? p->rank : 1;
    if (difficulty == 0 && wave > p->best_wave_easy) p->best_wave_easy = wave;
    if (difficulty == 1 && wave > p->best_wave_normal) p->best_wave_normal = wave;
    if (difficulty == 2 && wave > p->best_wave_hard) p->best_wave_hard = wave;
    if (kills > 0) p->total_kills += kills;
    if (points > 0) {
        p->total_points += points;
        p->zc_points += points;
    }
    p->total_games++;
    p->xp += wave * 100 + kills * 10 + (boss_defeated ? 1000 : 0);
    p->rank = 1 + p->xp / 1000;
    if (p->rank > old_rank) p->skill_points += (p->rank - old_rank);
    p->discovered_traps |= discovered;
    if (boss_defeated && map_id >= 0 && map_id < 4) p->boss_defeated_maps |= (1u << map_id);

    /* Evaluate all milestone achievements */
    if (p->total_kills >= 1) zc_profile_unlock_achievement(p, 0);
    if (wave >= 5) zc_profile_unlock_achievement(p, 1);
    if (wave >= 10) zc_profile_unlock_achievement(p, 2);
    if (wave >= 25) zc_profile_unlock_achievement(p, 3);
    if (p->boss_defeated_maps & 1u) zc_profile_unlock_achievement(p, 4);
    if (p->boss_defeated_maps & 2u) zc_profile_unlock_achievement(p, 5);
    if (p->boss_defeated_maps & 4u) zc_profile_unlock_achievement(p, 6);
    if (p->boss_defeated_maps & 8u) zc_profile_unlock_achievement(p, 7);
    if (weapon_upgraded) zc_profile_unlock_achievement(p, 8);
    if (all_boosters) zc_profile_unlock_achievement(p, 9);
    if (p->discovered_traps == 15u) zc_profile_unlock_achievement(p, 10);
    if (p->total_kills >= 100) zc_profile_unlock_achievement(p, 11);
    if (p->total_kills >= 1000) zc_profile_unlock_achievement(p, 12);
    if (p->total_kills >= 10000) zc_profile_unlock_achievement(p, 13);
    if (p->total_kills >= 100000) zc_profile_unlock_achievement(p, 14);
    if (wave >= 50) zc_profile_unlock_achievement(p, 15);
    if (wave >= 100) zc_profile_unlock_achievement(p, 16);
    if (wave == 1 && !boss_defeated) zc_profile_unlock_achievement(p, 20);
    if (p->rank >= 10) zc_profile_unlock_achievement(p, 21);
    if (p->rank >= 25) zc_profile_unlock_achievement(p, 22);
    if (p->rank >= 50) zc_profile_unlock_achievement(p, 23);
    if (p->total_points >= 10000) zc_profile_unlock_achievement(p, 33);
    if (p->total_points >= 100000) zc_profile_unlock_achievement(p, 34);
    if (p->total_points >= 1000000) zc_profile_unlock_achievement(p, 35);
    if (p->rank >= 75) zc_profile_unlock_achievement(p, 38);
    if (p->rank >= 100) zc_profile_unlock_achievement(p, 39);
    if (difficulty == 2 && wave >= 10) zc_profile_unlock_achievement(p, 40);
    if (difficulty == 2 && wave >= 25) zc_profile_unlock_achievement(p, 41);
}

#ifndef ZC_HOST_PROFILE_ONLY
int zc_profile_save(const ZCProfile *p) {
    if (!p) return -1;
    int rc = zc_save_prepare_dir();
    if (rc < 0) return rc;
    ZCProfile copy = *p;
    copy.magic = PROFILE_MAGIC;
    copy.version = PROFILE_VERSION;
    copy.size = sizeof copy;
    copy.checksum = profile_hash(&copy);
    AthenaMemcardWriteOptions opt = {.create_dirs = true, .atomic = true};
    rc = athena_memcard_write_file(0, PROFILE_PATH, &copy, sizeof copy, &opt);
    return rc < 0 ? rc : 0;
}

int zc_profile_load(ZCProfile *p) {
    if (!p) return -1;
    int rc = athena_memcard_prepare();
    if (rc < 0) return rc;
    void *data = NULL;
    size_t n = 0;
    rc = athena_memcard_read_file(0, PROFILE_PATH, &data, &n, NULL, NULL);
    if (rc < 0) return rc;
    if (n != sizeof(ZCProfile)) { free(data); return ATHENA_MEMCARD_ERR_IO; }
    ZCProfile tmp;
    memcpy(&tmp, data, sizeof tmp);
    free(data);
    if (tmp.magic != PROFILE_MAGIC || tmp.version != PROFILE_VERSION || tmp.size != sizeof tmp || tmp.checksum != profile_hash(&tmp))
        return ATHENA_MEMCARD_ERR_IO;
    if (tmp.sfx_volume < 0 || tmp.sfx_volume > 100) tmp.sfx_volume = 100;
    if (tmp.music_volume < 0 || tmp.music_volume > 100) tmp.music_volume = 45;
    tmp.unlocked_skins |= 1u;
    *p = tmp;
    /* Auto-repair missing PS2 Browser icon.sys/icons on legacy saves */
    zc_save_prepare_dir();
    return 0;
}
#endif

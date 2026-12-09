#ifndef ZC_PROFILE_H
#define ZC_PROFILE_H
#include <stdint.h>

#define ZC_ACHIEVEMENT_COUNT 47
#define ZC_SKIN_COUNT 28
#define ZC_SKILL_MAX 10
#define ZC_PERM_UPGRADE_MAX 5

typedef struct {
    const char *name;
    const char *desc;
    int u, v;
} ZCAchievementDef;

typedef struct {
    uint32_t magic, version, size, checksum;
    int32_t best_wave_easy, best_wave_normal, best_wave_hard;
    int32_t total_kills, total_games, total_points, xp, rank;
    int32_t sfx_volume, music_volume; /* 0..100 */
    int32_t selected_skin; /* 0..27 */
    int32_t selected_skin_p2; /* 0..27 */
    uint32_t discovered_traps;
    uint32_t boss_defeated_maps; /* bit 0=House, 1=Lab, 2=Plane, 3=Casino */
    uint64_t achievements; /* 47 original achievements */
    uint32_t unlocked_skins; /* bitmask 0..27, bit 0 always unlocked */
    int32_t zc_points; /* spendable Zombie Cube Points */
    int32_t skill_points; /* unspent level-up skill points */
    int32_t skill_damage, skill_point_gain, skill_speed, skill_luck; /* 0..10 */
    int32_t perm_weapon, perm_luck, perm_health; /* 0..5 permanent upgrades */
    uint32_t weapon_kills[13];
} ZCProfile;

extern const ZCAchievementDef zc_achievements[ZC_ACHIEVEMENT_COUNT];

void zc_profile_defaults(ZCProfile *p);
void zc_profile_record_match(ZCProfile *p, int map_id, int difficulty, int wave, int kills, int points, int boss_defeated, uint32_t discovered, int weapon_upgraded, int all_boosters);
int zc_profile_unlock_achievement(ZCProfile *p, int idx);
int zc_profile_achievement_count(const ZCProfile *p);
const char *zc_skin_name(int id);
int zc_skin_cost(int id);
int zc_profile_buy_skin(ZCProfile *p, int id);
int zc_profile_spend_skill(ZCProfile *p, int stat);
int zc_profile_perm_upgrade_cost(int level);
int zc_profile_buy_perm_upgrade(ZCProfile *p, int kind);
int zc_profile_save(const ZCProfile *p);
int zc_profile_load(ZCProfile *p);

#endif

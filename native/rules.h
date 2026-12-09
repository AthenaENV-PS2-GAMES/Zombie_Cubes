#ifndef ZC_RULES_H
#define ZC_RULES_H
/* Static APK rules: Level, Spawn, Enemy, ZombieCubeEnemy. */
typedef enum { ZC_EASY, ZC_NORMAL, ZC_HARD } ZCDifficulty;
typedef struct { int count,enemy_hp; float interval; } ZCWaveRules;
int zc_wave_rules(int round,ZCDifficulty difficulty,ZCWaveRules *out);
float zc_enemy_initial_hp(int type,int base_hp);
float zc_enemy_speed(int type,float hp,float maximum,int round,int boss,
                     int random_five,float oil);
int zc_spawn_type(int round,int roll100,int roll7);
#endif

#ifndef ZC_GAME_H
#define ZC_GAME_H
#include <stdint.h>
#include "enemy.h"
#include "house_objects.h"
#include "powerups.h"
#include "weapons.h"
#define ZC_BULLETS 64
/* World coordinates follow LibGDX (Y upwards); rendering alone flips Y. */
typedef struct {
    float x,y,dx,dy,travel;
    int active;
    float hit_x,hit_y;
    int hit_active;
    uint32_t order;
    float smoke_time;
    int smoke;
    float damage;
    int pass_through,passed_count,bullet_type,ricochet_bounces;
    int exploding,from_upgraded_bazooka;
    float explode_time,aim_angle;
    uint32_t hit_enemies[5];
} ZCBullet;
typedef struct {
    float x,y,aim_x,aim_y,time,shot_timer,reload_timer,hit_timer;
    int hp,magazine,reserve,points,reloading,floor;
    int *wallet; /* Co-op: shared team wallet (P1's points) for P2..P4; NULL = own points. Transient, never serialized. */
    float stairs_timer;
    uint32_t bullet_serial;
    ZCBullet bullets[ZC_BULLETS];
    ZCHouseObjects objects;
    ZCPowerState power;
    ZCWeaponInventory weapons;
    int32_t bookshelf_moved,boosters;
} ZCGame;
#define ZC_WALLET(g) ((g)->wallet?(g)->wallet:&(g)->points)
typedef struct { float move_x,move_y,aim_x,aim_y; int fire,reload,action,switch_weapon; } ZCInput;
void zc_game_sync_weapon(ZCGame *g);
void zc_game_equip_weapon(ZCGame *g,int id,int upgraded);
void zc_game_switch_weapon(ZCGame *g);
void zc_game_add_points(ZCGame *game,int points);
void zc_game_collect_power(ZCGame *game,int id);
int zc_game_damage(ZCGame *game,int damage);
ZCEnemyHit zc_game_bullet_hit(ZCGame *game,ZCEnemy *enemy,ZCBullet *bullet,int random_five);
void zc_game_reset(ZCGame *g);
void zc_game_advance_menu_time(ZCGame *game,float delta);
void zc_game_step(ZCGame *g,ZCInput in);
void zc_game_player_step(ZCGame *g,ZCInput in);
int zc_game_bullet_order(ZCGame *game,int indices[ZC_BULLETS]);
void zc_game_bullet_step(ZCGame *game,ZCBullet *bullet);
int zc_game_bullet_smoke_frame(ZCBullet *bullet,float delta);
int zc_game_trap_cell(const ZCGame *game,int x,int y,int ground_x,int ground_y);
int zc_nav_passable(int x,int y,void *context);
int zc_game_blocked(const ZCGame *game,float x,float y,int bullet);
int zc_blocked(float x,float y,int bullet);
#endif

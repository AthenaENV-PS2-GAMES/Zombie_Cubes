#ifndef ZC_WORLD_H
#define ZC_WORLD_H
#include "game.h"
#include "rules.h"
#include "crafting.h"
#include "campaign_maps.h"
#include "robot_boss.h"
typedef struct ZCWorldEnemy {ZCEnemy enemy;float death_time,nail_until,oil;uint32_t id;int is_boss;char name[16];struct ZCWorldEnemy *next;} ZCWorldEnemy;
typedef struct ZCSlime {float x,y,time,size;int grown;struct ZCSlime *next;} ZCSlime;
typedef struct ZCDrop {float x,y,born,animation,blink;int id;struct ZCDrop *next;} ZCDrop;
typedef struct ZCBarrel {float x,y,animation,created_time;int exploding,created;struct ZCBarrel *next;} ZCBarrel;
typedef struct ZCFloorTrap {float x,y,duration,timer,animation,created_time;int kind,created,destroyed;struct ZCFloorTrap *next;} ZCFloorTrap;
typedef struct {float x,y,born,pip,blink,animation,created_time;int32_t floor,phase,exploding,created;} ZCMineState;
typedef struct ZCMine {ZCMineState state;struct ZCMine *next;} ZCMine;
typedef struct {int32_t level[4],power;float generator_timer,machine_time;} ZCTrapUpgrades;
enum {ZC_SOUND_BITE=1,ZC_SOUND_EXPLOSION=2,ZC_SOUND_BULLET_HIT=3,ZC_SOUND_MINE_BEEP=4,ZC_SOUND_POWER_ON=5,ZC_SOUND_BUY=6,ZC_SOUND_BUZZ=7,ZC_SOUND_ROBOT_BOOT=8,ZC_SOUND_ROBOT_LASER=9,ZC_SOUND_TELEPORT=10,ZC_SOUND_DOOR=11};
typedef void (*ZCWorldSound)(void *context,int effect,float volume);
typedef void (*ZCWorldDamage)(void *context,float x,float y,float damage,float width,float height);
typedef struct {
    void (*bullet_hit)(void *context,float x,float y);void *bullet_hit_context;
    void (*player_death)(void *context,int explosive);void *player_death_context;
    void (*player_hit)(void *context);void *player_hit_context;
    void (*extra_hit)(void *context,int index);void *extra_hit_context;                /* co-op players 2..4 (index 0..2) */
    void (*extra_death)(void *context,int index,int explosive);void *extra_death_context;
    ZCWorldDamage damage;void *damage_context; /* Transient visual adapter. */
    ZCWorldSound sound;void *sound_context; /* Runtime adapter, never serialized. */
    ZCTrapUpgrades upgrades;
    int map_id,crate_count;
    ZCWeaponCrate crates[ZC_MAX_CRATES];
    ZCCampaignState campaign;
    ZCRobotBoss robot;
    ZCMine *mines;
    ZCFloorTrap *floor_traps[2];
    ZCCrafting crafting;
    ZCBarrel *barrels;
    ZCPathfinder *finder;ZCWorldEnemy *enemies;ZCSlime *slimes;ZCDrop *drops;
    ZCDifficulty difficulty;ZCWaveRules wave;
    int round,left,failed;float spawn_timer;uint32_t rng,pickups,pickup_serial[8],enemy_serial;int last_pickup;
    int boss_spawned,boss_mode,boss_defeated,map_completed,bookshelf_pending,kills,bob_killed;
    ZCGame *p1;ZCGame *extra_players;int extra_player_count; /* Transient multiplayer targets, never serialized. */
} ZCWorld;
int zc_world_init(ZCWorld *world,ZCDifficulty difficulty,uint32_t seed);
void zc_world_destroy(ZCWorld *world);
int zc_trap_upgrade_cost(const ZCWorld *world,int id);
int zc_world_generator_in_range(const ZCGame *game);
int zc_world_upgrade_in_range(const ZCGame *game);
int zc_world_start_generator(ZCWorld *world,ZCGame *game);
int zc_world_buy_trap_upgrade(ZCWorld *world,ZCGame *game,int id);
int zc_world_buy_weapon_upgrade(ZCWorld *world,ZCGame *game,int slot);
int zc_world_add_mine(ZCWorld *world,const ZCGame *game,float x,float y,int floor,int loaded);
int zc_world_mine_placeable(const ZCWorld *world,const ZCGame *game,float x,float y);
int zc_world_place_mine(ZCWorld *world,ZCGame *game,float x,float y);
void zc_world_tick_mines(ZCWorld *world,ZCGame *game);
typedef void (*ZCMineDraw)(void *context,const ZCMineState *mine,int kind,int frame);
void zc_world_render_mines(ZCWorld *world,float delta,ZCMineDraw draw,void *context);
int zc_world_add_floor_trap(ZCWorld *world,int kind,float x,float y,int loaded);
int zc_world_floor_trap_placeable(const ZCWorld *world,const ZCGame *game,float x,float y);
int zc_world_place_floor_trap(ZCWorld *world,ZCGame *game,int kind,float x,float y);
typedef void (*ZCFloorTrapDraw)(void *context,const ZCFloorTrap *trap,int layer,int frame);
void zc_world_render_floor_traps(ZCWorld *world,const ZCGame *game,float delta,ZCFloorTrapDraw draw,void *context);
int zc_world_barrel_placeable(const ZCWorld *world,const ZCGame *game,float x,float y);
int zc_world_place_barrel(ZCWorld *world,ZCGame *game,float x,float y);
int zc_world_add_barrel(ZCWorld *world,float x,float y,int loaded);
typedef void (*ZCBarrelDraw)(void *context,const ZCBarrel *barrel,int kind,int frame);
void zc_world_render_barrels(ZCWorld *world,float delta,ZCBarrelDraw draw,void *context);
void zc_world_explode_barrel(ZCWorld *world,ZCGame *game,ZCBarrel *barrel);
int zc_world_add_drop(ZCWorld *world,int id,float x,float y,float time);
int zc_world_add(ZCWorld *world,int type,int hp,float x,float y);
int zc_world_add_named(ZCWorld *world,int type,int hp,float x,float y,int floor,const char *name);
int zc_world_add_boss(ZCWorld *world,float x,float y,int hp);
void zc_world_clear_enemies(ZCWorld *world);
void zc_world_step(ZCWorld *world,ZCGame *game,ZCInput input);
int zc_world_step_extra_player(ZCWorld *world,ZCGame *p1,ZCGame *gp,ZCInput input);
void zc_world_hit(ZCWorld *world,ZCGame *game,ZCWorldEnemy *enemy,float damage);
#endif

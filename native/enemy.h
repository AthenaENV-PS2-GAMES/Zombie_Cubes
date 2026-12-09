#ifndef ZC_ENEMY_H
#define ZC_ENEMY_H
#include "path.h"
typedef struct {
    float x,y,hp,max_hp,speed,ai_timer;
    int type,popped,dead,round,rotation,floor,route_floor,sprite_phase;
    float stairs_timer;
} ZCEnemyState;
typedef struct {
    ZCEnemyState state;
    int path_count,path_cursor,width,height;
    uint32_t *path;
} ZCEnemy;
typedef struct {int points,slime,explode,split,split_base_hp;} ZCEnemyHit;
typedef struct {float marker_x,marker_y,icon_x,icon_y;int below;} ZCEnemyWarning;
int zc_enemy_warning(const ZCEnemyState *enemy,float player_y,ZCEnemyWarning *warning);
int zc_enemy_sprite_index(const ZCEnemyState *enemy);
typedef int (*ZCEnemyBlocked)(float x,float y,void *context);
int zc_enemy_create(ZCEnemy *enemy,int type,int base_hp,int round,float x,float y,
                    int width,int height,int random_five);
int zc_enemy_restore(ZCEnemy *enemy,const ZCEnemyState *state,int width,int height);
void zc_enemy_destroy(ZCEnemy *enemy);
/* Returns 1 on player contact; the player owns its 1-second protection timer. */
int zc_enemy_step_floor_goal(ZCEnemy *enemy,ZCPathfinder *finder,float time,float player_x,float player_y,int player_floor,int can_move,float goal_x,float goal_y,int goal_floor,int lure,ZCPathPassable pass,ZCEnemyBlocked blocked,void *context);
int zc_enemy_step_floor_motion(ZCEnemy *enemy,ZCPathfinder *finder,float time,float player_x,float player_y,int player_floor,int can_move,ZCPathPassable pass,ZCEnemyBlocked blocked,void *context);
int zc_enemy_step_floor(ZCEnemy *enemy,ZCPathfinder *finder,float time,float player_x,float player_y,int player_floor,ZCPathPassable pass,ZCEnemyBlocked blocked,void *context);
int zc_enemy_step(ZCEnemy *enemy,ZCPathfinder *finder,float time,float player_x,
                   float player_y,ZCPathPassable pass,ZCEnemyBlocked blocked,void *context);
ZCEnemyHit zc_enemy_hit(ZCEnemy *enemy,float damage,int random_five);
#endif

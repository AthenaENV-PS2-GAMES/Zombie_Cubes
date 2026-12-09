#include "enemy.h"
#include "rules.h"
#include "house_stairs.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
int zc_enemy_create(ZCEnemy *e,int type,int hp,int round,float x,float y,
                    int width,int height,int random_five)
{
    if(!e||type<0||type>7||hp<1||round<1||width<1||height<1||width>40000/height)return 0;
    memset(e,0,sizeof *e);e->path=malloc((size_t)width*height*sizeof *e->path);
    if(!e->path)return 0;
    e->state.floor=1;e->state.type=type;e->state.round=round;e->width=width;e->height=height;e->state.x=x;e->state.y=y;
    e->state.hp=e->state.max_hp=zc_enemy_initial_hp(type,hp);
    e->state.speed=zc_enemy_speed(type,e->state.hp,e->state.max_hp,round,0,random_five,0);return 1;
}
void zc_enemy_destroy(ZCEnemy *e){if(e){free(e->path);e->path=NULL;}}
static float sign(float v){return v>0?1.f:v<0?-1.f:0;}
static int collision(float x,float y,int size,ZCEnemyBlocked blocked,void *ctx)
{
    const float offsets[3]={1,size*.5f,size-1.f};
    for(int i=0;i<3;i++){
        if(blocked(x+offsets[i],y+1,ctx)||blocked(x+offsets[i],y+size-1,ctx)||
           blocked(x+1,y+offsets[i],ctx)||blocked(x+size-1,y+offsets[i],ctx))return 1;
    }
    return 0;
}
int zc_enemy_step_floor_goal(ZCEnemy *e,ZCPathfinder *finder,float time,float px,float py,int player_floor,int can_move,float gx,float gy,int goal_floor,int lure,
                   ZCPathPassable pass,ZCEnemyBlocked blocked,void *ctx)
{
    (void)player_floor;
    if(!e||e->state.dead||!e->path||!finder||!pass||!blocked)return 0;
    int other_floor=e->state.floor!=goal_floor;
    float goal_x=other_floor?(e->state.floor==1?1120:224):gx;
    float goal_y=other_floor?(e->state.floor==1?992:2816):gy;
    if((other_floor&&e->state.route_floor!=goal_floor)||(!other_floor&&time-e->state.ai_timer>.3f)){
        int n=zc_path_find(finder,(int)(e->state.x+(other_floor?0:16))/32,(int)(e->state.y+(other_floor?0:16))/32,
                          (int)(goal_x+(other_floor?0:16))/32,(int)(goal_y+(other_floor?0:16))/32,pass,ctx,e->path,e->width*e->height);
        e->path_count=n>0?n:0;e->path_cursor=e->path_count-1;if(other_floor)e->state.route_floor=goal_floor;else e->state.ai_timer=time;
    }
    float tx=gx,ty=gy;
    if(e->path_cursor>=0&&e->path_count){
        uint32_t cell=e->path[e->path_cursor];tx=(cell%e->width)*32;ty=(cell/e->width)*32;
    }
    float dx=sign(tx-e->state.x)*e->state.speed,dy=sign(ty-e->state.y)*e->state.speed;
    if(e->path_count){
        if(fabsf(tx-e->state.x)<fabsf(dx))dx=tx-e->state.x;
        if(fabsf(ty-e->state.y)<fabsf(dy))dy=ty-e->state.y;
    }
    int size=e->state.type==4?16:32;
    if(can_move&&!collision(e->state.x+dx,e->state.y,size,blocked,ctx))e->state.x+=dx;
    if(can_move&&!collision(e->state.x,e->state.y+dy,size,blocked,ctx))e->state.y+=dy;
    if(e->path_cursor>0&&e->state.x==tx&&e->state.y==ty)e->path_cursor--;
    int contact=time-e->state.stairs_timer>=.8f&&e->state.x<px+32&&e->state.x+size>px&&e->state.y<py+32&&e->state.y+size>py;
    if(zc_house_stairs(&e->state.x,&e->state.y,&e->state.floor,&e->state.stairs_timer,time,size,1,lure?0:goal_floor)){e->state.route_floor=0;e->path_count=0;e->path_cursor=-1;}
    return contact;
}
int zc_enemy_step_floor_motion(ZCEnemy *e,ZCPathfinder *finder,float time,float px,float py,int player_floor,int can_move,ZCPathPassable pass,ZCEnemyBlocked blocked,void *ctx){
 return zc_enemy_step_floor_goal(e,finder,time,px,py,player_floor,can_move,px,py,player_floor,0,pass,blocked,ctx);
}
ZCEnemyHit zc_enemy_hit(ZCEnemy *e,float damage,int random_five)
{
    ZCEnemyHit hit={0};if(!e||e->state.dead||!isfinite(damage)||damage<=0)return hit;
    if(e->state.type==2&&!e->state.popped){e->state.popped=1;hit.slime=1;}
    e->state.hp-=damage;
    float percent=e->state.hp/e->state.max_hp*100;
    if(percent>=0&&percent<=100)e->state.sprite_phase=percent>=80?0:percent>=60?1:percent>=30?2:3;
    hit.points=e->state.type==7?20:10;
    e->state.speed=zc_enemy_speed(e->state.type,e->state.hp,e->state.max_hp,e->state.round,0,random_five,0);
    if(e->state.hp<=0){
        e->state.dead=1;hit.points+=e->state.type==7?150:75;
        hit.explode=e->state.type==1;hit.split=e->state.type==3?4:0;hit.split_base_hp=e->state.round/4+1;
    }
    return hit;
}

int zc_enemy_restore(ZCEnemy *e,const ZCEnemyState *state,int width,int height)
{
    if(!e||!state||!isfinite(state->x)||!isfinite(state->y)||
       !isfinite(state->hp)||!isfinite(state->max_hp)||!isfinite(state->speed)||
       !isfinite(state->ai_timer)||!isfinite(state->stairs_timer)||state->stairs_timer<0||state->floor<1||state->floor>2||state->route_floor<0||state->route_floor>2||state->max_hp<=0||state->speed<.05f||
       state->sprite_phase<0||state->sprite_phase>3||state->rotation<0||state->rotation>3||state->type<0||state->type>7||state->round<1||
       (state->popped!=0&&state->popped!=1)||(state->dead!=0&&state->dead!=1))return 0;
    ZCEnemy replacement;
    if(!zc_enemy_create(&replacement,state->type,1,state->round,state->x,state->y,width,height,0))return 0;
    replacement.state=*state;
    /* Rebuild cache on the next tick. Never persist process pointers. */
    replacement.state.ai_timer=-1;
    *e=replacement;
    return 1;
}

int zc_enemy_step(ZCEnemy *e,ZCPathfinder *f,float time,float x,float y,ZCPathPassable pass,ZCEnemyBlocked blocked,void *ctx){return zc_enemy_step_floor(e,f,time,x,y,e?e->state.floor:1,pass,blocked,ctx);}

int zc_enemy_step_floor(ZCEnemy *e,ZCPathfinder *f,float time,float x,float y,int floor,ZCPathPassable pass,ZCEnemyBlocked blocked,void *ctx){return zc_enemy_step_floor_motion(e,f,time,x,y,floor,1,pass,blocked,ctx);}

int zc_enemy_sprite_index(const ZCEnemyState *e){
 int type=e->type==2&&e->popped?0:e->type;
 return type*4+e->sprite_phase;
}
int zc_enemy_warning(const ZCEnemyState *e,float player_y,ZCEnemyWarning *w){
 if(!e||!w)return 0;
 float distance=player_y-e->y;
 if(distance>=200&&distance<=300){
  *w=(ZCEnemyWarning){e->x-16,player_y-175,e->x-1,player_y-148,1};return 1;
 }
 if(distance>=-300&&distance<=-175){
  *w=(ZCEnemyWarning){e->x-16,player_y+111,e->x,player_y+117,0};return 1;
 }
 return 0;
}

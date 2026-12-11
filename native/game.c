#include "game.h"
#include "map.h"
#include "map_runtime.h"
#include "placement_cells.h"
#include <math.h>
#include <string.h>

#define ZC_PI 3.14159265358979323846f

/* APK Player.move() uses pixels per tick, independent of delta. The PS2
 * adapter runs the same step at 60 Hz, with wall-clock weapon timers. */
int zc_blocked(float x,float y,int bullet){
    int mw=zc_map_width(),mh=zc_map_height();
    if(x<0||y<0||x>=mw*32||y>=mh*32)return 1;
    int tx=(int)x/32,ty=(int)y/32;
    return bullet?zc_map_bullet_solid(tx,ty):zc_map_solid(tx,ty);
}
static uint32_t game_tile_state(const ZCGame *g){
    return zc_house_tile_state(&g->objects)|(g->bookshelf_moved?(1u<<12):0u);
}
int zc_nav_passable(int x,int y,void *context){
    const ZCGame *g=context;
    int mw=zc_map_width(),mh=zc_map_height();
    if(x<0||y<0||x>=mw||y>=mh)return 0;
    unsigned flags;
    if(zc_map_id()==ZC_MAP_HOUSE&&g&&zc_house_changed_tile(game_tile_state(g),x,y,NULL,&flags))return !(flags&1)||(flags&4);
    return !zc_map_solid(x,y)||zc_map_climbable(x,y);
}
int zc_game_blocked(const ZCGame *g,float x,float y,int bullet){
    int mw=zc_map_width(),mh=zc_map_height();
    if(x<0||y<0||x>=mw*32||y>=mh*32)return 1;
    unsigned flags;
    if(zc_map_id()==ZC_MAP_HOUSE&&g&&zc_house_changed_tile(game_tile_state(g),(int)x/32,(int)y/32,NULL,&flags))return (flags&(bullet?2:1))!=0;
    return zc_blocked(x,y,bullet);
}
static int body_blocked(const ZCGame *g,float x,float y){
    /* Player boundingTolerance=3, 32x32 rectangle; test edge midpoints too. */
    return zc_game_blocked(g,x+3,y+3,0)||zc_game_blocked(g,x+29,y+3,0)||
        zc_game_blocked(g,x+3,y+29,0)||zc_game_blocked(g,x+29,y+29,0)||
        zc_game_blocked(g,x+16,y+3,0)||zc_game_blocked(g,x+16,y+29,0)||
        zc_game_blocked(g,x+3,y+16,0)||zc_game_blocked(g,x+29,y+16,0);
}
void zc_game_sync_weapon(ZCGame *g){
    if(!g)return;
    if(g->weapons.count<=0){zc_weapon_inv_reset(&g->weapons);}
    ZCWeaponSlot *slot=&g->weapons.slots[g->weapons.active];
    g->magazine=slot->magazine;
    g->reserve=slot->reserve;
}
void zc_game_equip_weapon(ZCGame *g,int id,int upgraded){
    if(!g)return;
    if(g->weapons.count<=0)zc_weapon_inv_reset(&g->weapons);
    zc_weapon_equip(&g->weapons,id,upgraded,0);
    g->reloading=0;g->reload_timer=0;
    zc_game_sync_weapon(g);
}
void zc_game_switch_weapon(ZCGame *g){
    if(!g||g->weapons.count<2)return;
    g->weapons.slots[g->weapons.active].magazine=g->magazine;
    g->weapons.slots[g->weapons.active].reserve=g->reserve;
    zc_weapon_switch(&g->weapons);
    g->reloading=0;g->reload_timer=0;
    zc_game_sync_weapon(g);
}
void zc_game_reset(ZCGame *g){
    memset(g,0,sizeof *g);zc_map_spawn(zc_map_id(),&g->x,&g->y);g->aim_y=-1;
    g->floor=1;g->hp=3;g->shot_timer=1;
    zc_weapon_inv_reset(&g->weapons);
    zc_game_sync_weapon(g);
}
static uint32_t spread_rand(ZCGame *g,uint32_t bound){
    if(bound<=1)return 0;
    uint32_t x=g->bullet_serial*2654435761u^(uint32_t)(g->time*1000.f)^0x9e3779b9u;
    x^=x<<13;x^=x>>17;x^=x<<5;
    return x%bound;
}
static void spawn_projectile(ZCGame *g,float aim_x,float aim_y,float vx,float vy,float damage,int pierce,int btype,int up_bazooka){
    float ox=0,oy=0;
    zc_weapon_muzzle_offset(g->weapons.slots[g->weapons.active].id,aim_x,aim_y,&ox,&oy);
    for(int i=0;i<ZC_BULLETS;i++)if(!g->bullets[i].active&&!g->bullets[i].smoke&&!g->bullets[i].exploding){
        ZCBullet *b=&g->bullets[i];
        memset(b,0,sizeof *b);
        b->x=g->x+ox+16.f;b->y=g->y+oy+16.f;
        b->dx=vx;b->dy=vy;b->active=1;b->order=++g->bullet_serial;
        b->damage=damage;b->pass_through=pierce>0?pierce:1;b->bullet_type=btype;
        b->from_upgraded_bazooka=up_bazooka;
        b->aim_angle=atan2f(vy,vx)*(180.f/ZC_PI);
        return;
    }
}
static void fire_weapon_shot(ZCGame *g,const ZCWeaponSpec *s,const ZCWeaponSlot *slot,float ax,float ay,int moving){
    float dmg=slot->upgraded?s->up_damage:s->damage;
    float spd=slot->upgraded?s->up_speed:s->speed;
    int pierce=slot->upgraded?s->up_pierce:s->pierce;
    int btype=slot->upgraded?s->up_bullet_type:s->bullet_type;
    int pellets=slot->upgraded?s->up_pellets:s->pellets;
    int up_baz=(slot->id==ZC_WEP_BAZOOKA&&slot->upgraded);
    float base_deg=atan2f(ay,ax)*(180.f/ZC_PI);

    if(slot->id==ZC_WEP_SHOTGUN||slot->id==ZC_WEP_SAWED_OFF){
        float spread=-20.0f;
        for(int i=0;i<pellets;i++){
            float rad=(base_deg+spread)*(ZC_PI/180.f);
            spawn_projectile(g,ax,ay,cosf(rad)*spd,sinf(rad)*spd,dmg,pierce,btype,0);
            spread+=5.0f;
        }
        return;
    }
    if(slot->id==ZC_WEP_BURST_GUN||(slot->id==ZC_WEP_PISTOL&&slot->upgraded)){
        if(!g->weapons.burst_active){
            g->weapons.burst_active=1;g->weapons.burst_fired=0;
            g->weapons.burst_timer=g->time;g->weapons.burst_aim_x=ax;g->weapons.burst_aim_y=ay;
        }
        return;
    }
    if(s->use_accuracy){
        for(int i=0;i<pellets;i++){
            float ang=base_deg;
            if(g->weapons.accuracy>0.f){
                uint32_t lim=(uint32_t)g->weapons.accuracy+1u;
                float rx=(float)spread_rand(g,lim),ry=(float)spread_rand(g,lim);
                int sign=spread_rand(g,2)?-1:1;
                float radx=(ang+sign*rx)*(ZC_PI/180.f),rady=(ang+sign*ry)*(ZC_PI/180.f);
                spawn_projectile(g,ax,ay,cosf(radx)*spd,sinf(rady)*spd,dmg,pierce,btype,0);
            }else{
                spawn_projectile(g,ax,ay,ax*spd,ay*spd,dmg,pierce,btype,0);
            }
        }
        g->weapons.accuracy+=10.f;
        float cap=moving?s->max_accuracy:s->max_accuracy*0.6f;
        if(g->weapons.accuracy>cap)g->weapons.accuracy=cap;
        return;
    }
    for(int i=0;i<pellets;i++){
        spawn_projectile(g,ax,ay,ax*spd,ay*spd,dmg,pierce,btype,up_baz);
    }
}
void zc_game_player_step(ZCGame *g,ZCInput in){
    const float dt=1.0f/60.0f;g->time+=dt;g->shot_timer+=dt;
    if(g->hp<=0)return;
    if(g->weapons.count<=0)zc_weapon_inv_reset(&g->weapons);
    /* Keep active slot synced with any direct test mutations to g->magazine/reserve */
    ZCWeaponSlot *slot=&g->weapons.slots[g->weapons.active];
    slot->magazine=g->magazine;
    slot->reserve=g->reserve;
    if(in.switch_weapon&&g->weapons.count>=2){
        zc_game_switch_weapon(g);
        slot=&g->weapons.slots[g->weapons.active];
    }
    const ZCWeaponSpec *s=zc_weapon_spec(slot->id);
    float fire_delay=slot->upgraded?s->up_fire_delay:s->fire_delay;
    int mag_size=slot->upgraded?s->up_magazine:s->magazine;
    int pellets=slot->upgraded?s->up_pellets:s->pellets;
    float reload_div=(float)(zc_power_active(&g->power,3)?g->power.speed_level+2:1);

    if(s->use_accuracy&&g->weapons.accuracy>0.f&&g->shot_timer>1.0f){
        g->weapons.accuracy-=dt*50.f;if(g->weapons.accuracy<0.f)g->weapons.accuracy=0.f;
    }
    if(g->reloading)g->reload_timer+=dt;
    int shooting=in.fire&&!g->reloading;
    float length=sqrtf(in.aim_x*in.aim_x+in.aim_y*in.aim_y);
    if(fabsf(in.aim_x)>.2f||fabsf(in.aim_y)>.2f){g->aim_x=in.aim_x/length;g->aim_y=in.aim_y/length;}
    else if(fabsf(in.move_x)>.2f||fabsf(in.move_y)>.2f){
        float mlen=sqrtf(in.move_x*in.move_x+in.move_y*in.move_y);
        g->aim_x=in.move_x/mlen;g->aim_y=in.move_y/mlen;
    }
    int moving=(fabsf(in.move_x)>0.01f||fabsf(in.move_y)>0.01f);

    /* Semi-auto unlock on release */
    if(s->semi_auto&&!in.fire)g->weapons.semi_locked=0;

    /* Bow release */
    if(slot->id==ZC_WEP_BOW&&g->weapons.bow_drawing&&!in.fire){
        g->weapons.bow_drawing=0;
        g->shot_timer=0;
        if(slot->magazine>0)slot->magazine--;
        if(slot->reserve>=1){slot->reserve--;slot->magazine=1;}
        float bar=g->weapons.bow_bar;if(bar<=0.f)bar=0.1f;
        int pierce=1;float bspd=5.f;
        if(bar>=0.9f){pierce=5;bspd=20.f;}
        else if(bar>=0.5f){pierce=3;bspd=15.f;}
        else if(bar>=0.25f){pierce=2;bspd=10.f;}
        int btype=(slot->upgraded&&bar>0.5f)?ZC_BULLET_ROCKET:ZC_BULLET_ARROW;
        float dmg=(slot->upgraded?s->up_damage:s->damage)*bar;
        spawn_projectile(g,g->aim_x,g->aim_y,g->aim_x*bspd,g->aim_y*bspd,dmg,pierce,btype,0);
        g->weapons.shot_serial++;g->weapons.last_shot_sound=ZC_WSND_BOW;
        g->weapons.bow_bar=0.f;
    }

    /* Trigger firing */
    if(shooting){
        if(slot->magazine>0){
            if(slot->id==ZC_WEP_BOW){
                if(!g->weapons.bow_drawing&&g->shot_timer>fire_delay){
                    g->weapons.bow_drawing=1;g->weapons.bow_bar=0.f;
                }
                if(g->weapons.bow_drawing){
                    g->weapons.bow_bar+=dt/(s->reload_time/reload_div);
                    if(g->weapons.bow_bar>1.f)g->weapons.bow_bar=1.f;
                }
            }else if(!g->weapons.semi_locked&&g->shot_timer>fire_delay){
                int is_burst=(slot->id==ZC_WEP_BURST_GUN||(slot->id==ZC_WEP_PISTOL&&slot->upgraded));
                if(!is_burst||!g->weapons.burst_active){
                    fire_weapon_shot(g,s,slot,g->aim_x,g->aim_y,moving);
                    g->weapons.shot_serial++;g->weapons.last_shot_sound=s->shot_sound;
                    g->shot_timer=0;
                    int consume=(slot->id==ZC_WEP_SHOTGUN||slot->id==ZC_WEP_SAWED_OFF)?1:pellets;
                    slot->magazine-=consume;if(slot->magazine<0)slot->magazine=0;
                    if(s->semi_auto)g->weapons.semi_locked=1;
                }
            }
        }else if(g->time-g->weapons.dry_timer>fire_delay){
            g->weapons.dry_serial++;
            g->weapons.dry_timer=g->time;
        }
    }

    /* 3-round burst continuation (Burst Gun & Upgraded Pistol) */
    if(g->weapons.burst_active){
        float ax=g->weapons.burst_aim_x,ay=g->weapons.burst_aim_y;
        float dmg=slot->upgraded?s->up_damage:s->damage;
        float spd=slot->upgraded?s->up_speed:s->speed;
        int pierce=slot->upgraded?s->up_pierce:s->pierce;
        int btype=slot->upgraded?s->up_bullet_type:s->bullet_type;
        float base_deg=atan2f(ay,ax)*(180.f/ZC_PI);
        int fire_now=0;
        if(g->weapons.burst_fired==0){
            g->weapons.burst_fired=1;fire_now=1;
        }else if(g->weapons.burst_fired==1&&g->time-g->weapons.burst_timer>0.1f){
            g->weapons.burst_fired=2;
            if(slot->magazine>0){slot->magazine--;fire_now=1;g->weapons.shot_serial++;g->weapons.last_shot_sound=s->shot_sound;}
        }else if(g->weapons.burst_fired==2&&g->time-g->weapons.burst_timer>0.2f){
            g->weapons.burst_fired=3;
            if(slot->magazine>0){slot->magazine--;fire_now=1;g->weapons.shot_serial++;g->weapons.last_shot_sound=s->shot_sound;}
            g->weapons.burst_active=0;g->weapons.burst_fired=0;
        }
        if(fire_now){
            g->shot_timer=0;
            spawn_projectile(g,ax,ay,ax*spd,ay*spd,dmg,pierce,btype,0);
            if(slot->upgraded&&slot->id==ZC_WEP_BURST_GUN){
                float r1=(base_deg+20.f)*(ZC_PI/180.f),r2=(base_deg-20.f)*(ZC_PI/180.f);
                spawn_projectile(g,ax,ay,cosf(r1)*spd,sinf(r1)*spd,dmg,pierce,btype,0);
                spawn_projectile(g,ax,ay,cosf(r2)*spd,sinf(r2)*spd,dmg,pierce,btype,0);
            }
        }
    }

    if(in.reload&&!g->reloading&&slot->id!=ZC_WEP_BOW&&slot->magazine<mag_size&&slot->reserve>0){g->reloading=1;g->reload_timer=0;}
    if(g->reloading&&g->reload_timer>s->reload_time/reload_div){
        int amount=mag_size-slot->magazine;if(amount>slot->reserve)amount=slot->reserve;
        /* Weapon.reload explicitly leaves Pistol.totalBullets unchanged. */
        slot->magazine+=amount;
        if(slot->id!=ZC_WEP_PISTOL)slot->reserve-=amount;
        g->reloading=0;
    }
    g->magazine=slot->magazine;
    g->reserve=slot->reserve;

    float speed=(shooting?1.f:2.5f)+(zc_power_active(&g->power,3)?g->power.speed_level/4+1:0);
    float nx=g->x+in.move_x*speed,ny=g->y+in.move_y*speed;
    if(!body_blocked(g,nx,g->y))g->x=nx;
    if(!body_blocked(g,g->x,ny))g->y=ny;
}
static unsigned bullet_cell(const ZCGame *g,int x,int y){
    /* A missing TMX cell is empty in Bullet.checkWallCollision. */
    int mw=zc_map_width(),mh=zc_map_height();
    if(x<0||y<0||x>=mw||y>=mh)return 0;
    unsigned flags;if(zc_map_id()==ZC_MAP_HOUSE&&zc_house_changed_tile(game_tile_state(g),x,y,NULL,&flags))return flags;
    return zc_map_solid(x,y)|(zc_map_bullet_solid(x,y)<<1)|(zc_map_climbable(x,y)<<2);
}
int zc_game_bullet_order(ZCGame *g,int indices[ZC_BULLETS]){
    int count=0;
    for(int i=0;i<ZC_BULLETS;i++){
        ZCBullet *b=&g->bullets[i];b->hit_active=0;if(!b->active&&!b->smoke&&!b->exploding)continue;
        int at=count;while(at>0&&((b->order-g->bullets[indices[at-1]].order)&0x80000000u)){indices[at]=indices[at-1];at--;}
        indices[at]=i;count++;
    }
    return count;
}
void zc_game_bullet_step(ZCGame *g,ZCBullet *b){
    b->hit_active=0;if(!b->active&&!b->smoke)return;
    float x=b->x-16,y=b->y-16,dx=b->dx,dy=b->dy;
    b->hit_x=x+11;b->hit_y=y+11;b->hit_active=1;
    /* Upgraded 50. Cal (GreyBullet) passes straight through walls! */
    if(b->bullet_type==ZC_BULLET_GREY){
        x+=dx;y+=dy;
        b->x=x+16;b->y=y+16;b->travel+=sqrtf(dx*dx+dy*dy);
        if(sqrtf((x-g->x)*(x-g->x)+(y-g->y)*(y-g->y))>1000){b->active=0;b->smoke=0;}
        return;
    }
    float tol=(b->bullet_type==ZC_BULLET_RICOCHET)?0.f:4.f;
    x+=dx;unsigned flags=0;
    if(dx<0)flags=bullet_cell(g,(int)((x+18+tol)/32),(int)((y+7)/32));
    else if(dx>0)flags=bullet_cell(g,(int)((x+14-tol)/32),(int)((y+23)/32));
    int collision_x=(flags&1)!=0;
    if(flags&2){
        if(b->bullet_type==ZC_BULLET_RICOCHET&&b->ricochet_bounces<8){
            if(dx>0)x-=dx;else{x+=15.f;b->dy=-b->dy;dy=b->dy;}
            b->dx=-b->dx;dx=b->dx;b->ricochet_bounces++;
        }else if(b->bullet_type==ZC_BULLET_ROCKET){
            b->active=0;b->smoke=0;b->exploding=1;b->hit_active=0;b->dx=b->dy=0;
        }else{
            b->active=0;b->smoke=1;b->hit_active=0;b->dx=b->dy=0;
        }
    }else{
        y+=dy;flags=0;
        if(dy<0)flags=bullet_cell(g,(int)((x+14)/32),(int)((y+10+tol)/32));
        else if(dy>0&&!collision_x)flags=bullet_cell(g,(int)((x+14-tol)/32),(int)((y+23)/32));
        if(flags&2){
            if(b->bullet_type==ZC_BULLET_RICOCHET&&b->ricochet_bounces<8){
                b->dy=-b->dy;dy=b->dy;b->ricochet_bounces++;
            }else if(b->bullet_type==ZC_BULLET_ROCKET){
                b->active=0;b->smoke=0;b->exploding=1;b->hit_active=0;b->dx=b->dy=0;
            }else{
                b->active=0;b->smoke=1;b->hit_active=0;b->dx=b->dy=0;
            }
        }
    }
    b->x=x+16;b->y=y+16;b->travel+=sqrtf(dx*dx+dy*dy);
    /* Range removal leaves the pre-move rectangle for this final hit check,
     * as Controller still examines tempBullet after Bullet.tick removes it. */
    if(sqrtf((x-g->x)*(x-g->x)+(y-g->y)*(y-g->y))>1000){b->active=0;b->smoke=0;}
}
int zc_game_bullet_smoke_frame(ZCBullet *b,float delta){
    if(!b->smoke)return -1;
    if(!isfinite(delta)||delta<0)delta=0;
    b->smoke_time+=delta;
    int frame=b->smoke_time>=1?4:(int)(b->smoke_time/.05f);
    if(frame>=4){b->smoke=0;b->hit_active=0;return 3;}
    return frame;
}
void zc_game_step(ZCGame *g,ZCInput in){
    zc_game_player_step(g,in);if(g->hp<=0)return;
    int indices[ZC_BULLETS],count=zc_game_bullet_order(g,indices);
    for(int i=0;i<count;i++)zc_game_bullet_step(g,&g->bullets[indices[i]]);
}

int zc_game_damage(ZCGame *g,int damage)
{
    if(!g||g->hp<=0||damage<=0||zc_power_active(&g->power,4)||g->time-g->hit_timer<=1.f)return 0;
    if(g->power.armor>0)g->power.armor--;else {g->hp-=damage;if(g->hp<0)g->hp=0;}g->hit_timer=g->time;return 1;
}
ZCEnemyHit zc_game_bullet_hit(ZCGame *g,ZCEnemy *e,ZCBullet *b,int random_five)
{
    ZCEnemyHit hit={0};
    if(!g||!e||!b||(!b->active&&!b->hit_active)||e->state.dead)return hit;
    int size=e->state.type==4?16:32;
    /* Bullet.rectEntity: source origin +11,14x14; our bullet uses center. */
    float x=b->hit_active?b->hit_x:b->x-5,y=b->hit_active?b->hit_y:b->y-5;
    if(x>=e->state.x+size||x+14<=e->state.x||y>=e->state.y+size||y+14<=e->state.y)return hit;
    float dmg=b->damage>0?b->damage:1.f;
    hit=zc_enemy_hit(e,dmg,random_five);zc_game_add_points(g,hit.points);b->active=0;b->smoke=0;b->hit_active=0;
    return hit;
}

void zc_game_advance_menu_time(ZCGame *g,float delta){
    if(!g||!isfinite(delta)||delta<0)return;
    g->time+=delta;g->shot_timer+=delta;
    if(g->reloading)g->reload_timer+=delta;
}

void zc_game_add_points(ZCGame *g,int points){
 int mult=zc_power_active(&g->power,2)?2:1;
 if(g->weapons.count>0&&g->weapons.slots[g->weapons.active].id==ZC_WEP_UZI&&g->weapons.slots[g->weapons.active].upgraded&&mult==1)mult=2;
 *ZC_WALLET(g)+=points*mult;
}
void zc_game_collect_power(ZCGame *g,int id){
 if(!zc_power_collect(&g->power,id,g->time))return;
 if(id==1&&g->hp>0&&g->hp<3)g->hp+=g->power.health_level+1;
 if(id==5){
  if(g->weapons.count<=0){int add=285-g->reserve;if(add>999)add=999;g->reserve+=add;}
  else{
   for(int s=0;s<g->weapons.count;s++){
    int add=g->weapons.slots[s].max_reserve-g->weapons.slots[s].reserve;
    if(add>0)g->weapons.slots[s].reserve+=add;
   }
   zc_game_sync_weapon(g);
  }
 }
}

int zc_game_trap_cell(const ZCGame *g,int x,int y,int gx,int gy){
 int mw=zc_map_width(),mh=zc_map_height();
 if(x<0||y<0||x>=mw||y>=mh)return 0;
 if(zc_map_id()!=ZC_MAP_HOUSE)return !zc_map_solid(x,y);
 unsigned flags;if(zc_house_changed_tile(game_tile_state(g),x,y,NULL,&flags))return !(flags&1);
 int at=(MH-1-y)*MW+x;if(placement_cells[at]&1)return !solid[at];
 if(gx<0||gy<0||gx>=MW||gy>=MH)return 0;
 return !!(placement_cells[(MH-1-gy)*MW+gx]&2);
}

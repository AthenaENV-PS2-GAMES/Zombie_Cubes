#include "world.h"
#include "house_stairs.h"
#include "map_runtime.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>
static uint32_t random_value(ZCWorld *w,uint32_t bound){
    uint32_t x;do{x=w->rng;x^=x<<13;x^=x>>17;x^=x<<5;w->rng=x;}while(x<((uint32_t)(0-bound)%bound));return x%bound;
}
static int blocked(float x,float y,void *unused){
    if(x<0||y<0)return 1;
    return !zc_nav_passable((int)x/32,(int)y/32,unused);
}
static int overlaps(float x,float y,float size,float a,float b,float other){return (x-a)*(x-a)+(y-b)*(y-b)<128.f*128&&x<a+other&&x+size>a&&y<b+other&&y+size>b;}
int zc_world_init(ZCWorld *w,ZCDifficulty difficulty,uint32_t seed){
    if(!w)return 0;
    int mw=zc_map_width(),mh=zc_map_height();
    memset(w,0,sizeof *w);w->finder=zc_path_create(mw,mh);if(!w->finder)return 0;
    w->map_id=zc_map_id();
    w->round=1;w->difficulty=difficulty;w->rng=seed?seed:1;
    zc_campaign_reset(&w->campaign,w->map_id);
    if(w->map_id==ZC_MAP_HOUSE){
        w->crate_count=ZC_HOUSE_CRATE_COUNT;
        zc_house_crates_init(w->crates);
    }else{
        const ZCMapDef *def=zc_campaign_map_def(w->map_id);
        w->upgrades.power=def->power_starts_on;
        w->crate_count=def->crate_count;
        for(int i=0;i<def->crate_count&&i<ZC_MAX_CRATES;i++){
            w->crates[i].x=def->crates[i].x;w->crates[i].y=def->crates[i].y;
            w->crates[i].weapon_id=def->crates[i].weapon_id;
            w->crates[i].random_box=def->crates[i].random_box;
            w->crates[i].rolled_weapon_id=def->crates[i].weapon_id;
            w->crates[i].just_bought_timer=-10.f;
        }
    }
    if(!zc_wave_rules(1,difficulty,&w->wave)){zc_world_destroy(w);return 0;}w->left=w->wave.count;return 1;
}
void zc_world_destroy(ZCWorld *w){
    if(!w)return;
    while(w->enemies){ZCWorldEnemy *n=w->enemies->next;zc_enemy_destroy(&w->enemies->enemy);free(w->enemies);w->enemies=n;}
    while(w->slimes){ZCSlime *n=w->slimes->next;free(w->slimes);w->slimes=n;}
    while(w->mines){ZCMine *next=w->mines->next;free(w->mines);w->mines=next;}
    for(int kind=0;kind<2;kind++)while(w->floor_traps[kind]){ZCFloorTrap *next=w->floor_traps[kind]->next;free(w->floor_traps[kind]);w->floor_traps[kind]=next;}
    while(w->barrels){ZCBarrel *next=w->barrels->next;free(w->barrels);w->barrels=next;}
    while(w->drops){ZCDrop *next=w->drops->next;free(w->drops);w->drops=next;}
    zc_path_destroy(w->finder);memset(w,0,sizeof *w);
}
int zc_world_add(ZCWorld *w,int type,int hp,float x,float y){
    ZCWorldEnemy *n=calloc(1,sizeof *n);if(!n){w->failed=1;return 0;}
    if(!zc_enemy_create(&n->enemy,type,hp,w->round,x,y,zc_map_width(),zc_map_height(),random_value(w,5))){free(n);w->failed=1;return 0;}
    n->id=++w->enemy_serial;
    n->enemy.state.rotation=(int)random_value(w,4);
    ZCWorldEnemy **tail=&w->enemies;while(*tail)tail=&(*tail)->next;*tail=n;return 1;
}
int zc_world_add_named(ZCWorld *w,int type,int hp,float x,float y,int floor,const char *name){
    if(!zc_world_add(w,type,hp,x,y))return 0;
    ZCWorldEnemy *last=w->enemies;while(last->next)last=last->next;
    last->enemy.state.floor=floor;
    if(name){strncpy(last->name,name,sizeof(last->name)-1);last->name[sizeof(last->name)-1]='\0';}
    return 1;
}
void zc_world_clear_enemies(ZCWorld *w){
    if(!w)return;
    while(w->enemies){ZCWorldEnemy *n=w->enemies->next;zc_enemy_destroy(&w->enemies->enemy);free(w->enemies);w->enemies=n;}
}
int zc_world_add_boss(ZCWorld *w,float x,float y,int hp){
    if(!zc_world_add(w,0,hp,x,y))return 0;
    ZCWorldEnemy *last=w->enemies;while(last->next)last=last->next;
    last->is_boss=1;last->enemy.state.floor=2;last->enemy.state.speed=1.5f;
    return 1;
}
static int extra_index(const ZCWorld *w,const ZCGame *g){
 if(w->extra_players)for(int i=0;i<w->extra_player_count;i++)if(&w->extra_players[i]==g)return i;
 return -1;
}
static int player_damage(ZCWorld *w,ZCGame *g,int explosive){
 int hit=zc_game_damage(g,1);
 int idx=extra_index(w,g);
 if(hit&&g->hp>0){
  if(idx<0){if(w->player_hit)w->player_hit(w->player_hit_context);}
  else if(w->extra_hit)w->extra_hit(w->extra_hit_context,idx);
 }
 if(hit&&g->hp<=0){
  if(idx<0){if(w->player_death)w->player_death(w->player_death_context,explosive);}
  else if(w->extra_death)w->extra_death(w->extra_death_context,idx,explosive);
  /* Spawn.spawnEnemyWithName uses addHp+4, one less than a wave spawn. */
  if(zc_world_add(w,0,w->wave.enemy_hp-1,g->x,g->y)){
   ZCWorldEnemy *last=w->enemies;while(last->next)last=last->next;
   last->enemy.state.floor=g->floor;
  }
 }
 return hit;
}
/* Explosions and hazards hurt every living player, not just the one that caused them. */
static void blast_players(ZCWorld *w,ZCGame *src,float x,float y){
 ZCGame *p1=w->p1?w->p1:src;
 if(p1->hp>0&&overlaps(x,y,128,p1->x,p1->y,32))player_damage(w,p1,1);
 for(int i=0;w->extra_players&&i<w->extra_player_count;i++){
  ZCGame *p=&w->extra_players[i];
  if(p!=p1&&p->hp>0&&overlaps(x,y,128,p->x,p->y,32))player_damage(w,p,1);
 }
}
/* Power-up "Time" (7) freezes the zombies of the whole team, whoever picked it up. */
static int time_frozen(const ZCWorld *w,const ZCGame *p1){
 if(zc_power_active(&p1->power,7))return 1;
 if(w->extra_players)for(int i=0;i<w->extra_player_count;i++)if(zc_power_active(&w->extra_players[i].power,7))return 1;
 return 0;
}
/* Every player keeps its own clock; world objects (crates, mines, traps, corpses) compare timestamps against
 * the clocks of different players, so a co-op player is re-based onto the team clock before each step. */
static void sync_clock(ZCGame *gp,float target){
 float shift=target-gp->time;
 if(shift>-1e-4f&&shift<1e-4f)return;
 gp->time+=shift;gp->hit_timer+=shift;gp->stairs_timer+=shift;
 gp->weapons.burst_timer+=shift;gp->weapons.dry_timer+=shift;
 for(int id=1;id<=7;id++)if(zc_power_active(&gp->power,id))gp->power.ends[id]+=shift;
}
void zc_world_hit(ZCWorld *w,ZCGame *g,ZCWorldEnemy *n,float damage){
    if(w->damage&&!n->enemy.state.dead&&isfinite(damage)&&damage>0){float size=n->enemy.state.type==4?16:32;w->damage(w->damage_context,n->enemy.state.x,n->enemy.state.y,damage,size,size);}
    int roll=random_value(w,5);ZCEnemyHit hit=zc_enemy_hit(&n->enemy,damage,roll);
    if(n->oil>0)n->enemy.state.speed=zc_enemy_speed(n->enemy.state.type,n->enemy.state.hp,n->enemy.state.max_hp,n->enemy.state.round,0,roll,n->oil);
    zc_game_add_points(g,hit.points);
    ZCEnemyState *e=&n->enemy.state;
    if(hit.slime){ZCSlime *s=calloc(1,sizeof *s);if(!s)w->failed=1;else{s->x=e->x;s->y=e->y;s->time=g->time;s->next=w->slimes;w->slimes=s;}}
    if(e->dead&&hit.points){n->death_time=g->time;w->kills++;}
    if(e->dead&&n->name[0]&&strcmp(n->name,"Bob")==0)w->bob_killed=1;
    if(e->dead&&n->is_boss&&w->boss_mode){
        w->boss_mode=0;w->boss_defeated=1;w->map_completed=1;
        g->objects.boss_door_locked=0;
        w->left=0;
    }
    if(hit.split)for(int i=0;i<4;i++){
        if(zc_world_add(w,4,hit.split_base_hp,e->x+(i==1||i==2?8:0),e->y+(i>=2?8:0))){ZCWorldEnemy *last=w->enemies;while(last->next)last=last->next;last->enemy.state.floor=e->floor;}
    }
    if(hit.explode){
        float dx=g->x-e->x,dy=g->y-e->y;
        float volume=.75f-sqrtf(dx*dx+dy*dy)/2000.f;
        if(volume<0)volume=0;
        if(w->sound)w->sound(w->sound_context,ZC_SOUND_EXPLOSION,volume);
        blast_players(w,g,e->x-46,e->y-16);
        for(ZCWorldEnemy *other=w->enemies;other;other=other->next){ZCEnemyState *o=&other->enemy.state;
            if(!o->dead&&overlaps(e->x-46,e->y-16,128,o->x,o->y,o->type==4?16:32))zc_world_hit(w,g,other,15);
        }
        if(w->map_id==ZC_MAP_HOUSE)zc_house_blast_wall(&g->objects,e->x,e->y);
        else zc_map_blast_cracked(e->x,e->y);
    }
}
int zc_world_add_barrel(ZCWorld *w,float x,float y,int loaded){
 if(!isfinite(x)||!isfinite(y))return 0;
 ZCBarrel *b=calloc(1,sizeof *b);if(!b){w->failed=1;return 0;}
 b->x=x;b->y=y;b->created=!loaded;
 ZCBarrel **tail=&w->barrels;while(*tail)tail=&(*tail)->next;*tail=b;return 1;
}
static int barrel_overlap(const ZCBarrel *b,float x,float y,float size){
 return !b->exploding&&(x-b->x)*(x-b->x)+(y-b->y-13)*(y-b->y-13)<128.f*128&&x<b->x+31&&x+size>b->x&&y<b->y+44&&y+size>b->y+13;
}
void zc_world_explode_barrel(ZCWorld *w,ZCGame *g,ZCBarrel *b){
 if(!b||b->exploding)return;
 /* Controller.explodeTempBarrel damages enemies before ExplosiveBarrel.explode
  * damages the player. Red-enemy explosions have the opposite ordering. */
 for(ZCWorldEnemy *n=w->enemies;n;n=n->next){ZCEnemyState *e=&n->enemy.state;
  if(!e->dead&&overlaps(b->x-46,b->y-16,128,e->x,e->y,e->type==4?16:32))zc_world_hit(w,g,n,20+w->upgrades.level[3]*2);
 }
 b->exploding=1;
 blast_players(w,g,b->x-46,b->y-16);
 if(w->map_id==ZC_MAP_HOUSE)zc_house_blast_wall(&g->objects,b->x,b->y);
 else zc_map_blast_cracked(b->x,b->y);
 if(w->sound)w->sound(w->sound_context,ZC_SOUND_EXPLOSION,.5f);
 for(ZCBarrel *other=w->barrels;other;other=other->next)
  if(other!=b&&barrel_overlap(other,b->x-46,b->y-16,128))zc_world_explode_barrel(w,g,other);
}
/* Doors are shared world objects: in co-op the price is paid from the buyer's wallet first, then teammates'. */
static ZCDoorResult team_door(ZCWorld *w,ZCGame *p1,ZCGame *buyer,int id){
    int n=(w->extra_players&&w->extra_player_count>0)?w->extra_player_count:0;
    if(n==0)return zc_house_door_action(&p1->objects,id,buyer->x,buyer->y,&buyer->points);
    int total=p1->points;for(int i=0;i<n;i++)total+=w->extra_players[i].points;
    int pool=total;ZCDoorResult r=zc_house_door_action(&p1->objects,id,buyer->x,buyer->y,&pool);
    int spent=total-pool;
    if(spent>0){
        ZCGame *order[5];int c=0;order[c++]=buyer;if(buyer!=p1)order[c++]=p1;
        for(int i=0;i<n;i++)if(&w->extra_players[i]!=buyer)order[c++]=&w->extra_players[i];
        for(int i=0;i<c&&spent>0;i++){int take=order[i]->points<spent?order[i]->points:spent;order[i]->points-=take;spent-=take;}
    }
    return r;
}
static int team_pay(ZCWorld *w,ZCGame *p1,ZCGame *buyer,int cost){
    int n=(w->extra_players&&w->extra_player_count>0)?w->extra_player_count:0;
    int total=p1->points;for(int i=0;i<n;i++)total+=w->extra_players[i].points;
    if(n==0)total=buyer->points;
    if(total<cost)return 0;
    if(n==0){buyer->points-=cost;return 1;}
    ZCGame *order[5];int c=0;order[c++]=buyer;if(buyer!=p1)order[c++]=p1;
    for(int i=0;i<n;i++)if(&w->extra_players[i]!=buyer)order[c++]=&w->extra_players[i];
    for(int i=0;i<c&&cost>0;i++){int take=order[i]->points<cost?order[i]->points:cost;order[i]->points-=take;cost-=take;}
    return 1;
}
/* SuitUpMachine, PowerUpBooster, TrapBooster, AmmoBooster: identical for every player. Returns the magazine level. */
static int machines_use(ZCWorld *w,const ZCMapDef *def,ZCGame *g){
    int mag_level=(g->boosters&4)?5:0;
    if(overlaps(def->suit_up.x-32,def->suit_up.y-8,96,g->x,g->y,32)&&g->y<def->suit_up.y+56&&g->y+32>def->suit_up.y-8){
        if(g->points>=2500&&g->power.armor!=2){g->points-=2500;zc_game_collect_power(g,6);if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUY,.3f);}
        else if(g->power.armor!=2&&w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
    }
    if(overlaps(def->power_booster.x-16,def->power_booster.y-8,64,g->x,g->y,32)){
        if(!(g->boosters&1)&&g->points>=5000){g->points-=5000;g->boosters|=1;g->power.time_level=6;g->power.health_level=1;g->power.speed_level=5;g->power.chance_level=5;if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUY,.3f);}
        else if(!(g->boosters&1)&&w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
    }
    if(overlaps(def->trap_booster.x-16,def->trap_booster.y-8,64,g->x,g->y,32)){
        if(!(g->boosters&2)&&g->points>=5000){g->points-=5000;g->boosters|=2;for(int i=0;i<4;i++)w->upgrades.level[i]=5;if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUY,.3f);}
        else if(!(g->boosters&2)&&w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
    }
    if(overlaps(def->ammo_booster.x-16,def->ammo_booster.y-8,64,g->x,g->y,32)){
        if(!(g->boosters&4)&&g->points>=5000){
            g->points-=5000;g->boosters|=4;mag_level=5;
            for(int s=0;s<g->weapons.count;s++){
                const ZCWeaponSpec *sp=zc_weapon_spec(g->weapons.slots[s].id);
                int base=g->weapons.slots[s].upgraded?sp->up_max_reserve:sp->max_reserve;
                if(!(g->weapons.slots[s].id==ZC_WEP_BAZOOKA&&g->weapons.slots[s].upgraded))
                    g->weapons.slots[s].max_reserve=base+5*sp->mag_level_bonus;
            }
            zc_game_collect_power(g,5);
            if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUY,.3f);
        }else if(!(g->boosters&4)&&w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
    }
    return mag_level;
}
/* Weapon crates are shared world objects: any player may buy from them with their own points. */
static void crates_buy(ZCWorld *w,ZCGame *g,int mag_level){
    for(int i=0;i<w->crate_count&&i<ZC_MAX_CRATES;i++){
        ZCWeaponCrate *c=&w->crates[i];
        if(!zc_weapon_crate_in_range(c,g->x,g->y))continue;
        int res=zc_weapon_crate_buy(c,&g->weapons,&g->points,g->time,random_value(w,ZC_WEP_COUNT),mag_level);
        if(res>0){g->reloading=0;g->reload_timer=0;zc_game_sync_weapon(g);if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUY,.3f);}
        else if(res<0&&w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
    }
}
static int crate_in_range_of_anyone(const ZCWorld *w,const ZCWeaponCrate *c,const ZCGame *p1){
    if(p1->hp>0&&zc_weapon_crate_in_range(c,p1->x,p1->y))return 1;
    for(int i=0;w->extra_players&&i<w->extra_player_count;i++){
        const ZCGame *p=&w->extra_players[i];
        if(p->hp>0&&zc_weapon_crate_in_range(c,p->x,p->y))return 1;
    }
    return 0;
}
static void step_bullets(ZCWorld *w,ZCGame *g){
    int indices[ZC_BULLETS],bullets=zc_game_bullet_order(g,indices);
    for(int i=0;i<bullets;i++){
        ZCBullet *b=&g->bullets[indices[i]];
        int was_exploding=b->exploding;
        zc_game_bullet_step(g,b);
        int trigger_rocket=(!was_exploding&&b->exploding);
        for(ZCWorldEnemy *n=w->enemies;n&&b->hit_active;n=n->next){ZCEnemyState *e=&n->enemy.state;
            float ex=n->is_boss?e->x+16:e->x,ey=n->is_boss?e->y+16:e->y,es=n->is_boss?69.f:(e->type==4?16.f:32.f);
            if(!e->dead&&overlaps(b->hit_x,b->hit_y,14,ex,ey,es)){
                if(b->bullet_type==ZC_BULLET_ROCKET){
                    b->active=0;b->smoke=0;b->hit_active=0;b->dx=b->dy=0;b->exploding=1;trigger_rocket=1;break;
                }
                int already=0;
                for(int k=0;k<b->passed_count&&k<5;k++)if(b->hit_enemies[k]==n->id){already=1;break;}
                if(already)continue;
                if(b->passed_count<5)b->hit_enemies[b->passed_count]=n->id;
                b->passed_count++;
                if(w->sound)w->sound(w->sound_context,ZC_SOUND_BULLET_HIT,.5f);
                if(w->bullet_hit)w->bullet_hit(w->bullet_hit_context,b->x-16,b->y-16);
                int max_pierce=b->pass_through>0?b->pass_through:1;
                if(b->passed_count>=max_pierce){b->active=0;b->smoke=0;}
                float dmg=b->damage>0?b->damage:1.f;
                zc_world_hit(w,g,n,dmg);
            }
        }
        if(w->robot.active&&!w->robot.dead&&b->hit_active&&overlaps(b->hit_x,b->hit_y,14,w->robot.x,w->robot.y,32)){
            float dmg=b->damage>0?b->damage:1.f;
            int pts=zc_robot_hit(&w->robot,dmg);
            zc_game_add_points(g,pts);
            if(w->damage)w->damage(w->damage_context,w->robot.x,w->robot.y,dmg,32,32);
            if(w->sound)w->sound(w->sound_context,ZC_SOUND_BULLET_HIT,.5f);
            if(w->robot.dead){w->boss_mode=0;w->boss_defeated=1;w->map_completed=1;w->left=0;}
            if(b->bullet_type==ZC_BULLET_ROCKET){b->active=0;b->smoke=0;b->exploding=1;trigger_rocket=1;}
            else{b->active=0;b->smoke=0;}
        }
        if(trigger_rocket){
            float rx=b->x-16.f,ry=b->y-16.f;
            float dx=g->x-rx,dy=g->y-ry;
            float vol=.75f-sqrtf(dx*dx+dy*dy)/2000.f;if(vol<0)vol=0;
            if(w->sound)w->sound(w->sound_context,ZC_SOUND_EXPLOSION,vol);
            blast_players(w,g,rx-46,ry-16);
            for(ZCWorldEnemy *other=w->enemies;other;other=other->next){ZCEnemyState *o=&other->enemy.state;
                if(!o->dead&&overlaps(rx-46,ry-16,128,o->x,o->y,o->type==4?16:32))zc_world_hit(w,g,other,15.f);
            }
            if(w->robot.active&&!w->robot.dead&&overlaps(rx-46,ry-16,128,w->robot.x,w->robot.y,32)){
                zc_game_add_points(g,zc_robot_hit(&w->robot,15.f));
                if(w->robot.dead){w->boss_mode=0;w->boss_defeated=1;w->map_completed=1;w->left=0;}
            }
            if(w->map_id==ZC_MAP_HOUSE)zc_house_blast_wall(&g->objects,rx,ry);
            else zc_map_blast_cracked(rx,ry);
            if(b->from_upgraded_bazooka)zc_world_add_mine(w,g,g->x,g->y,g->floor,0);
        }
        for(ZCBarrel *barrel=w->barrels;barrel&&b->hit_active;barrel=barrel->next)
            if(barrel_overlap(barrel,b->hit_x,b->hit_y,14)){b->active=0;b->smoke=0;zc_world_explode_barrel(w,g,barrel);}
        /* removeBullet does not clear tempBullet's rectangle during the enemy
         * loop. Removing it shifts the next list item past the forward index. */
        if(!b->active&&!b->smoke&&!b->exploding){b->hit_active=0;i++;}
    }
}
void zc_world_step(ZCWorld *w,ZCGame *g,ZCInput input){
    w->p1=g;
    const ZCMapDef *def=zc_campaign_map_def(w->map_id);
    if(w->map_id==ZC_MAP_HOUSE){
        zc_house_generate_code(&g->objects,w->rng^0xa73c91d5u);
        if(g->hp>0){
            int transition=zc_house_stairs(&g->x,&g->y,&g->floor,&g->stairs_timer,g->time,32,0,g->floor);
            if(transition){g->hit_timer=g->time;if(transition<0&&!w->boss_defeated)g->objects.boss_door_locked=1;for(ZCWorldEnemy *n=w->enemies;n;n=n->next)n->enemy.state.route_floor=0;}
        }
    }else if(g->hp>0&&g->time-g->stairs_timer>1.5f){
        for(int i=0;i<def->stair_count;i++){
            const ZCMapStair *st=&def->stairs[i];
            if(overlaps(st->x,st->y,32,g->x,g->y,32)){
                g->x=st->dx;g->y=st->dy;g->floor=st->to_floor;g->stairs_timer=g->time;g->hit_timer=g->time;
                for(ZCWorldEnemy *n=w->enemies;n;n=n->next)n->enemy.state.route_floor=0;
                break;
            }
        }
    }
    zc_game_player_step(g,input);if(w->failed)return;
    if(w->map_id==ZC_MAP_HOUSE){
        if(g->hp>0)zc_house_pick_keys(&g->objects,g->x,g->y);
    }else if(g->hp>0){
        /* Campaign map keys */
        for(int i=0;i<def->key_count;i++){
            uint32_t bit=1u<<i;
            if(!(w->campaign.picked_keys&bit)&&overlaps(def->keys[i].x,def->keys[i].y,32,g->x,g->y,32)){
                w->campaign.picked_keys|=bit;w->campaign.keys_held|=bit;
            }
        }
        /* Lab Fuses (3) & Teleporters (4) */
        if(w->map_id==ZC_MAP_LAB){
            static const float fuses[3][2]={{480,512},{864,1952},{2256,1504}};
            for(int i=0;i<3;i++){
                uint32_t bit=1u<<i;
                if(!(w->campaign.picked_fuses&bit)&&overlaps(fuses[i][0],fuses[i][1],32,g->x,g->y,32)){
                    w->campaign.picked_fuses|=bit;w->campaign.fuses_held++;
                }
            }
            static const float tps[4][3]={{416,384,1},{2176,1664,-1},{800,1952,2},{2224,464,0}};
            if(w->campaign.teleporter_cooldown>0){
                w->campaign.teleporter_cooldown-=1.f/60.f;
                if(w->campaign.teleporter_cooldown<=0)w->campaign.teleporter_active=15;
            }
            for(int i=0;i<4;i++){
                if((w->campaign.teleporter_active&(1<<i))&&overlaps(tps[i][0]+16,tps[i][1]+14,32,g->x,g->y,32)){
                    int dst=(!w->upgrades.power&&i==0)?1:(int)random_value(w,4);
                    if(dst==i)dst=(i+1)%4;
                    g->x=tps[dst][0]+16;g->y=tps[dst][1]+16;g->floor=(int)tps[dst][2];
                    w->campaign.teleporter_active=0;w->campaign.teleporter_cooldown=8.f;
                    if(w->sound)w->sound(w->sound_context,ZC_SOUND_TELEPORT,1.f);
                    break;
                }
            }
        }
        /* Plane crash countdown */
        if(w->map_id==ZC_MAP_PLANE&&w->campaign.plane_going_down&&!w->campaign.autopilot_done){
            w->campaign.plane_timer-=1.f/60.f;
            if(w->campaign.plane_timer<=0){w->campaign.plane_timer=0;g->hp=0;if(w->player_death)w->player_death(w->player_death_context,1);}
        }
    }
    if(g->hp>0&&input.action)for(int i=0;i<def->box_count&&i<8;i++){
        float x=def->boxes[i].x,y=def->boxes[i].y;
        if(!(w->crafting.opened&(1u<<i))&&overlaps(x-16,y-16,64,g->x,g->y,32)){
            int item=zc_crafting_material(random_value(w,7)+1);
            if(w->crafting.materials[item]<2147483647)w->crafting.materials[item]++;
            w->crafting.opened|=1u<<i;
            if(i<4){w->crafting.item[i]=item+1;w->crafting.rise[i]=0;w->crafting.timer[i]=g->time;}
            if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUY,.3f);
        }
    }
    if(w->map_id==ZC_MAP_HOUSE){
        if(g->hp>0&&input.action)for(int id=1;id<=9;id++)team_door(w,g,g,id);
    }else if(g->hp>0&&input.action){
        /* Campaign map doors */
        for(int i=0;i<def->door_count;i++){
            if(w->campaign.open_doors&(1u<<i))continue;
            const ZCMapDoor *d=&def->doors[i];
            if(!overlaps(d->x-12,d->y-12,56,g->x,g->y,32))continue;
            if(d->key_bit){
                if(w->campaign.keys_held&(uint32_t)d->key_bit){
                    w->campaign.keys_held&=~(uint32_t)d->key_bit;
                    w->campaign.open_doors|=1u<<i;
                    int tx=(int)d->x/32,ty=(int)d->y/32;
                    zc_map_clear_cell(tx,ty);if(d->sideways)zc_map_clear_cell(tx,ty+1);
                    if(w->sound)w->sound(w->sound_context,ZC_SOUND_DOOR,1.f);
                }else if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
            }else if(team_pay(w,g,g,d->cost)){
                w->campaign.open_doors|=1u<<i;
                int tx=(int)d->x/32,ty=(int)d->y/32;
                zc_map_clear_cell(tx,ty);if(d->sideways)zc_map_clear_cell(tx,ty+1);
                if(w->sound)w->sound(w->sound_context,ZC_SOUND_DOOR,1.f);
            }else if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
        }
        /* Lab FuseBox (2304,672) & Blackboard (3456,704) */
        if(w->map_id==ZC_MAP_LAB){
            if(!w->upgrades.power&&overlaps(2294,662,52,g->x,g->y,32)){
                if(w->campaign.fuses_held>=3){w->campaign.fuses_held=0;w->upgrades.power=1;w->campaign.teleporter_active=15;if(w->sound)w->sound(w->sound_context,ZC_SOUND_POWER_ON,1.f);}
                else if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
            }
            if(!w->campaign.blackboard_solved&&overlaps(3436,684,72,g->x,g->y,32)){
                w->campaign.blackboard_solved=1;if(w->sound)w->sound(w->sound_context,ZC_SOUND_POWER_ON,1.f);
            }
        }
        /* Plane TouchObjects: 0=Note (1920,2592), 1=Flappy (1984,2624), 2=AutoPilot (608,2560) */
        if(w->map_id==ZC_MAP_PLANE){
            if(overlaps(1904,2576,48,g->x,g->y,32))w->campaign.note_open=1;
            else if(!w->campaign.flappy_beat&&overlaps(1968,2608,48,g->x,g->y,32)){
                w->campaign.flappy_active=1;w->campaign.flappy_y=240;w->campaign.flappy_vy=0;w->campaign.flappy_wall_x=520;w->campaign.flappy_gap_y=200;w->campaign.flappy_score=0;
            }
            else if(w->campaign.plane_going_down&&!w->campaign.autopilot_done&&overlaps(592,2544,48,g->x,g->y,32)){
                w->campaign.autopilot_done=1;w->campaign.plane_going_down=0;w->map_completed=1;w->boss_defeated=1;zc_game_add_points(g,5000);
                if(w->sound)w->sound(w->sound_context,ZC_SOUND_POWER_ON,1.f);
            }
        }
        /* Casino Elevator TouchObjects (6) */
        if(w->map_id==ZC_MAP_CASINO){
            static const float elev[6][2]={{640,992},{1856,992},{3072,992},{608,2240},{2016,2240},{768,3488}};
            for(int i=0;i<6;i++)if(overlaps(elev[i][0]-16,elev[i][1]-16,48,g->x,g->y,32)){w->campaign.elevator_open=1;w->campaign.elevator_cursor=0;break;}
        }
    }
    if(g->hp>0&&input.action&&!g->objects.pending_door)zc_world_start_generator(w,g);
    int mag_level=(g->boosters&4)?5:0;
    if(g->hp>0&&input.action&&!g->objects.pending_door){
        mag_level=machines_use(w,def,g);
        if(w->map_id==ZC_MAP_HOUSE&&w->upgrades.power&&!g->bookshelf_moved&&overlaps(1302,1398,64,g->x,g->y,32)){
            w->bookshelf_pending=1;
        }
    }
    /* Boss Room trigger (House=BigZombieCube, Lab & Casino=ZombieAssKicker3000) */
    if(g->hp>0&&def->boss_kind&&!w->boss_spawned&&
       g->x>=def->boss_trig_x&&g->x<def->boss_trig_x+def->boss_trig_w&&
       g->y<def->boss_trig_y+def->boss_trig_h&&g->y+32>def->boss_trig_y){
        int di=w->difficulty==ZC_EASY?0:w->difficulty==ZC_HARD?2:1;
        int bhp=def->boss_hp[di];
        if(def->boss_kind==1&&g->floor==2){
            if(zc_world_add_boss(w,def->boss_spawn_x,def->boss_spawn_y,bhp)){
                w->boss_spawned=1;w->boss_mode=1;g->objects.boss_door_locked=1;
                /* Move player(s) inside the House boss arena matching CutsceneObject.java */
                if(g->y>2700.f){g->x=490.f;g->y=2684.f;}
                for(int pi=0;pi<w->extra_player_count&&w->extra_players;pi++){
                    w->extra_players[pi].floor=2;w->extra_players[pi].x=490.f+(float)((pi+1)*16);w->extra_players[pi].y=2684.f;
                    w->extra_players[pi].objects.boss_door_locked=1;
                }
            }
        }else if(def->boss_kind==2){
            zc_robot_spawn(&w->robot,def->boss_spawn_x,def->boss_spawn_y,bhp,def->boss_speed);
            w->boss_spawned=1;w->boss_mode=1;
        }
    }
    /* Tick Robot Boss (ZombieAssKicker3000) */
    if(w->robot.active){
        if(zc_robot_step(&w->robot,1.f/60.f,g->x,g->y,time_frozen(w,g)))player_damage(w,g,0);
        if(w->robot.boot_sound_trigger&&w->sound)w->sound(w->sound_context,ZC_SOUND_ROBOT_BOOT,.6f);
        if(w->robot.laser_sound_trigger&&w->sound)w->sound(w->sound_context,ZC_SOUND_ROBOT_LASER,.6f);
    }
    if(g->hp>0&&input.action&&!g->objects.pending_door)crates_buy(w,g,mag_level);
    for(int i=0;i<w->crate_count&&i<ZC_MAX_CRATES;i++){
        ZCWeaponCrate *c=&w->crates[i];
        c->in_range=crate_in_range_of_anyone(w,c,g);
        if(c->in_range){
            if(c->floating_y<=24.f)c->floating_y+=100.f/60.f;
            if(c->point_failed&&g->time-c->point_failed_timer>1.f)c->point_failed=0;
        }else{c->floating_y=0.f;}
        if(g->time-c->just_bought_timer<3.f&&c->icon_y<15.f)c->icon_y+=0.5f;
    }
    int count=0;
    for(ZCWorldEnemy *n=w->enemies;n;n=n->next){
        count++;
        /* Choose nearest living player (preferring same floor) in multiplayer */
        ZCGame *tgt=g;
        if(w->extra_players&&w->extra_player_count>0){
            ZCEnemyState *es=&n->enemy.state;
            int best_same=(tgt->hp>0&&tgt->floor==es->floor);
            float best_d2=(tgt->hp>0)?((tgt->x-es->x)*(tgt->x-es->x)+(tgt->y-es->y)*(tgt->y-es->y)):1e30f;
            for(int pi=0;pi<w->extra_player_count;pi++){
                ZCGame *ep=&w->extra_players[pi];
                if(ep->hp<=0)continue;
                int same=(ep->floor==es->floor);
                float d2=(ep->x-es->x)*(ep->x-es->x)+(ep->y-es->y)*(ep->y-es->y);
                if((same&&!best_same)||(same==best_same&&d2<best_d2)){tgt=ep;best_same=same;best_d2=d2;}
            }
        }
        if(!n->enemy.state.dead&&n->is_boss){
            ZCEnemyState *e=&n->enemy.state;
            if(w->map_id==ZC_MAP_HOUSE&&w->boss_mode){
                g->objects.boss_door_locked=1;
                if(g->hp>0&&g->floor==2&&g->y>=2700.f){g->x=490.f;g->y=2684.f;}
                for(int pi=0;pi<w->extra_player_count&&w->extra_players;pi++){
                    ZCGame *ep=&w->extra_players[pi];
                    ep->objects.boss_door_locked=1;
                    if(ep->hp>0&&ep->floor==2&&ep->y>=2700.f){ep->x=490.f+(float)((pi+1)*16);ep->y=2684.f;}
                }
            }
            if(!time_frozen(w,g)&&tgt->floor==e->floor){
                float dx=tgt->x-(e->x+32),dy=tgt->y-(e->y+32),len=sqrtf(dx*dx+dy*dy);
                if(len>1.f){
                    float spd=e->speed*(1.f-n->oil);if(spd<0.3f)spd=0.3f;
                    float nx=e->x+(dx/len)*spd,ny=e->y+(dy/len)*spd;
                    if(!blocked(nx+16,e->y+16,g)&&!blocked(nx+85,e->y+16,g)&&!blocked(nx+16,e->y+85,g)&&!blocked(nx+85,e->y+85,g))e->x=nx;
                    if(!blocked(e->x+16,ny+16,g)&&!blocked(e->x+85,ny+16,g)&&!blocked(e->x+16,ny+85,g)&&!blocked(e->x+85,ny+85,g))e->y=ny;
                }
            }
            if(e->x+16<g->x+32&&e->x+85>g->x&&e->y+16<g->y+32&&e->y+85>g->y&&player_damage(w,g,0)&&w->sound)w->sound(w->sound_context,ZC_SOUND_BITE,1.f);
            for(int pi=0;pi<w->extra_player_count&&w->extra_players;pi++){
                ZCGame *ep=&w->extra_players[pi];
                if(ep->hp>0&&ep->floor==e->floor&&e->x+16<ep->x+32&&e->x+85>ep->x&&e->y+16<ep->y+32&&e->y+85>ep->y&&zc_game_damage(ep,1)&&w->sound)w->sound(w->sound_context,ZC_SOUND_BITE,1.f);
            }
        }else if(!n->enemy.state.dead&&zc_enemy_step_floor_goal(&n->enemy,w->finder,g->time,tgt->x,tgt->y,tgt->floor,!time_frozen(w,g),w->mines?w->mines->state.x:tgt->x,w->mines?w->mines->state.y:tgt->y,w->mines?w->mines->state.floor:tgt->floor,w->mines!=NULL,zc_nav_passable,blocked,g)&&tgt==g&&player_damage(w,g,0)&&w->sound)w->sound(w->sound_context,ZC_SOUND_BITE,1.f);
        if(!n->enemy.state.dead){
            ZCEnemyState *e=&n->enemy.state;float size=e->type==4?16:32;
            for(int kind=0;kind<2;kind++)for(ZCFloorTrap *t=w->floor_traps[kind];t;t=t->next){
                if(t->duration>0&&overlaps(t->x,t->y,64,e->x,e->y,size)){
                    if(kind==0&&(n->nail_until==0||g->time>n->nail_until)){n->nail_until=g->time+5;zc_world_hit(w,g,n,8+w->upgrades.level[1]);t->duration-=10;if(t->duration<=0){t->timer=g->time;t->destroyed=1;}}
                    if(kind==1&&!e->dead&&n->oil==0){n->oil=.5f+.05f*w->upgrades.level[2];e->speed=zc_enemy_speed(e->type,e->hp,e->max_hp,e->round,0,random_value(w,5),n->oil);t->duration-=10;if(t->duration<=0){t->timer=g->time;t->destroyed=1;}}
                }
            }
        }
        if(!n->enemy.state.dead)for(ZCBarrel *b=w->barrels;b;b=b->next)
            if(barrel_overlap(b,n->enemy.state.x,n->enemy.state.y,n->enemy.state.type==4?16:32))zc_world_explode_barrel(w,g,b);
    }
    step_bullets(w,g);
    count=0;for(ZCWorldEnemy *n=w->enemies;n;n=n->next)count++;
    ZCWorldEnemy **link=&w->enemies;
    while(*link){ZCWorldEnemy *n=*link;if(n->enemy.state.dead&&g->time-n->death_time>(n->enemy.state.type==1?.825f:.455f)){if(zc_power_drop_roll(random_value(w,100)+1,g->power.chance_level,g->power.luck))zc_world_add_drop(w,random_value(w,7)+1,n->enemy.state.x,n->enemy.state.y,g->time);*link=n->next;zc_enemy_destroy(&n->enemy);free(n);count--;}else link=&n->next;}
    ZCDrop **drop=&w->drops;
    while(*drop){ZCDrop *d=*drop;
        if(overlaps(d->x,d->y,32,g->x,g->y,32)){zc_game_collect_power(g,d->id);w->pickups++;w->pickup_serial[d->id]++;w->last_pickup=d->id;*drop=d->next;free(d);continue;}
        if(g->time-d->born>30){*drop=d->next;free(d);continue;}
        drop=&d->next;
    }
    zc_power_expire(&g->power,g->time,g->reloading);
    ZCSlime **sl=&w->slimes;
    while(*sl){ZCSlime *s=*sl;
        if(!s->grown){s->size+=200.f/60;if(s->size>=64){s->size=64;s->grown=1;}}
        if(g->time-s->time>10)s->size-=200.f/60;
        if(s->grown&&s->size<=0){*sl=s->next;free(s);continue;}
        for(int pi=-1;pi<(w->extra_players?w->extra_player_count:0);pi++){
            ZCGame *pl=pi<0?g:&w->extra_players[pi];
            if(pl->hp>0&&overlaps(s->x+16-s->size/2,s->y+16-s->size/2,s->size+16,pl->x,pl->y,32))player_damage(w,pl,0);
        }
        sl=&s->next;
    }
    zc_world_tick_mines(w,g);
    count=0;for(ZCWorldEnemy *n=w->enemies;n;n=n->next)count++;
    if(!w->left&&!count){w->crafting.opened=0;w->round++;zc_wave_rules(w->round,w->difficulty,&w->wave);w->left=w->wave.count;w->spawn_timer=g->time;}
    if(w->left>0&&count<50&&g->time-w->spawn_timer>w->wave.interval){
        if(w->map_id==ZC_MAP_HOUSE){
            int spawn[7][2]={{900,256},{1856,704},{32,800}},spawns=3;
            uint32_t opened=g->objects.open_doors;
            if(opened&(1u<<3)){spawn[spawns][0]=1152;spawn[spawns++][1]=2784;}
            if(opened&(1u<<5)){spawn[spawns][0]=1664;spawn[spawns++][1]=1664;}
            if(opened&(1u<<7)){spawn[spawns][0]=256;spawn[spawns++][1]=1216;spawn[spawns][0]=2304;spawn[spawns++][1]=1664;}
            int i=random_value(w,spawns);
            int roll=random_value(w,100)+1,type=0;if(roll>=85||w->round%5==0)type=random_value(w,7)+1;
            if(zc_world_add(w,type,w->wave.enemy_hp,spawn[i][0],spawn[i][1])){ZCWorldEnemy *last=w->enemies;while(last->next)last=last->next;last->enemy.state.floor=spawn[i][1]==2784?2:1;w->left--;}
        }else if(def->spawn_count>0){
            /* Prefer spawns on the floor of any alive player so zombies actually reach them. */
            int cand[16],ncand=0;
            for(int s=0;s<def->spawn_count&&s<16;s++){
                int sf=def->spawns[s].floor;
                int match=(g->hp>0&&g->floor==sf);
                if(!match&&w->extra_players){
                    for(int pi=0;pi<w->extra_player_count;pi++)
                        if(w->extra_players[pi].hp>0&&w->extra_players[pi].floor==sf){match=1;break;}
                }
                if(match)cand[ncand++]=s;
            }
            int i=ncand>0?cand[random_value(w,(uint32_t)ncand)]:(int)random_value(w,(uint32_t)def->spawn_count);
            int roll=random_value(w,100)+1,type=0;if(roll>=85||w->round%5==0)type=random_value(w,7)+1;
            if(zc_world_add(w,type,w->wave.enemy_hp,def->spawns[i].x,def->spawns[i].y)){ZCWorldEnemy *last=w->enemies;while(last->next)last=last->next;last->enemy.state.floor=def->spawns[i].floor;w->left--;}
        }
        w->spawn_timer=g->time;
    }
}

int zc_world_add_drop(ZCWorld *w,int id,float x,float y,float time){
 if(id<1||id>7)return 0;
 ZCDrop *d=calloc(1,sizeof *d);if(!d){w->failed=1;return 0;}
 d->id=id;d->x=x;d->y=y;d->born=time;
 ZCDrop **tail=&w->drops;while(*tail)tail=&(*tail)->next;*tail=d;return 1;
}

void zc_world_render_barrels(ZCWorld *w,float dt,ZCBarrelDraw draw,void *context){
 if(!isfinite(dt)||dt<0)dt=0;
 ZCBarrel **link=&w->barrels;
 while(*link){ZCBarrel *b=*link;int remove=0;
  if(b->exploding){
   b->animation+=dt;int frame=(int)(b->animation/.075f);if(frame>10)frame=10;
   if(draw)draw(context,b,2,frame);
   remove=(int)(b->animation/.075f)>=11;
  }else if(draw)draw(context,b,1,0);
  if(b->created){
   b->created_time+=dt;int frame=(int)(b->created_time/.075f);if(frame>9)frame=9;
   if(frame<9&&draw)draw(context,b,3,frame);
   if((int)(b->created_time/.075f)>=10)b->created=0;
  }
  if(remove){*link=b->next;free(b);/* Forward-index removal in Controller.render. */
   if(*link)link=&(*link)->next;
  }else link=&b->next;
 }
}

static int rect_overlap(float x,float y,float width,float height,float a,float b,float w,float h){return x<a+w&&x+width>a&&y<b+h&&y+height>b;}
int zc_world_barrel_placeable(const ZCWorld *w,const ZCGame *g,float x,float y){
 if(!isfinite(x)||!isfinite(y)||x<0||y<0||x>3200||y>2880)return 0;
 if(rect_overlap(x,y,32,64,g->x,g->y,32,32))return 0;
 for(ZCWorldEnemy *n=w->enemies;n;n=n->next){const ZCEnemyState *e=&n->enemy.state;float size=e->type==4?16:32;
  if(!e->dead&&rect_overlap(x,y,32,64,e->x,e->y,size,size))return 0;
 }
 for(ZCBarrel *b=w->barrels;b;b=b->next)if(!b->exploding&&rect_overlap(x,y,32,64,b->x,b->y+13,31,31))return 0;
 for(int k=0;k<2;k++)for(ZCFloorTrap *t=w->floor_traps[k];t;t=t->next)if(rect_overlap(x,y,32,64,t->x,t->y,64,64))return 0;
 int tx=(int)(x/32),tx2=(int)(x/32+1),gy=(int)(y/32);
 return zc_game_trap_cell(g,tx,(int)((y+16)/32),tx,gy)&&zc_game_trap_cell(g,tx2,(int)((y+16)/32),tx2,gy)&&
 zc_game_trap_cell(g,tx,gy+1,tx,gy+1)&&zc_game_trap_cell(g,tx2,gy+1,tx2,gy+1)&&
 zc_game_trap_cell(g,tx,(int)((y-6)/32)+2,tx,gy+2)&&zc_game_trap_cell(g,tx2,(int)((y-6)/32)+2,tx2,gy+2);
}
int zc_world_place_barrel(ZCWorld *w,ZCGame *g,float x,float y){
 if(g->hp<=0||w->crafting.traps[2]<=0||!zc_world_barrel_placeable(w,g,x,y))return 0;
 if(!zc_world_add_barrel(w,x,y,0))return 0;
 w->crafting.traps[2]--;return 1;
}

int zc_world_add_floor_trap(ZCWorld *w,int kind,float x,float y,int loaded){
 if(kind<0||kind>1||!isfinite(x)||!isfinite(y))return 0;
 ZCFloorTrap *t=calloc(1,sizeof *t);if(!t){w->failed=1;return 0;}
 t->kind=kind;t->x=x;t->y=y;t->duration=!loaded&&w->upgrades.level[0]>0?120:100;t->created=!loaded;
 ZCFloorTrap **tail=&w->floor_traps[kind];while(*tail)tail=&(*tail)->next;*tail=t;return 1;
}
int zc_world_floor_trap_placeable(const ZCWorld *w,const ZCGame *g,float x,float y){
 if(!isfinite(x)||!isfinite(y)||x<0||y<0||x>3200||y>2880)return 0;
 for(ZCWorldEnemy *n=w->enemies;n;n=n->next){const ZCEnemyState *e=&n->enemy.state;float size=e->type==4?16:32;
  if(!e->dead&&rect_overlap(x,y,64,64,e->x,e->y,size,size))return 0;
 }
 for(ZCBarrel *b=w->barrels;b;b=b->next)if(!b->exploding&&rect_overlap(x,y,64,64,b->x,b->y+13,31,31))return 0;
 for(int k=0;k<2;k++)for(ZCFloorTrap *t=w->floor_traps[k];t;t=t->next)if(rect_overlap(x,y,64,64,t->x,t->y,64,64))return 0;
 int tx[3]={(int)((x+6)/32),(int)(x/32+1),(int)((x-6)/32+2)};
 int ty[3]={(int)((y+6)/32),(int)(y/32)+1,(int)((y-6)/32)+2};
 for(int j=0;j<3;j++)for(int i=0;i<3;i++)if(!zc_game_trap_cell(g,tx[i],ty[j],(int)(x/32)+i,(int)(y/32)+j))return 0;
 return 1;
}
int zc_world_place_floor_trap(ZCWorld *w,ZCGame *g,int kind,float x,float y){
 if(kind<0||kind>1||g->hp<=0||w->crafting.traps[kind]<=0||!zc_world_floor_trap_placeable(w,g,x,y))return 0;
 if(!zc_world_add_floor_trap(w,kind,x,y,0))return 0;
 w->crafting.traps[kind]--;return 1;
}
void zc_world_render_floor_traps(ZCWorld *w,const ZCGame *g,float dt,ZCFloorTrapDraw draw,void *context){
 if(!isfinite(dt)||dt<0)dt=0;
 for(int kind=0;kind<2;kind++){
  ZCFloorTrap **link=&w->floor_traps[kind];
  while(*link){ZCFloorTrap *t=*link;int broken=t->duration<=0,destroyed=t->destroyed;
   if(draw){if(kind==0)draw(context,t,0,t->duration>=75?0:t->duration>=50?1:t->duration>=25?2:!broken?3:4);
    else{if(!destroyed)draw(context,t,0,5);draw(context,t,0,broken?9:t->duration>=66?6:t->duration>=33?7:8);}}
   if(destroyed){t->animation=fminf(.75f,t->animation+dt);int frame=(int)(t->animation/.075f);if(frame<9&&draw)draw(context,t,2,frame);}
   if(t->created){t->created_time=fminf(.75f,t->created_time+dt);int frame=(int)(t->created_time/.075f);if(frame<9&&draw)draw(context,t,3,frame);if(frame>=10)t->created=0;}
   if(destroyed&&g->time-t->timer>10){*link=t->next;free(t);if(*link)link=&(*link)->next;}else link=&t->next;
  }
 }
}

int zc_world_add_mine(ZCWorld *w,const ZCGame *g,float x,float y,int floor,int loaded){
 if(!isfinite(x)||!isfinite(y)||floor<1||floor>2)return 0;
 ZCMine *m=calloc(1,sizeof *m);if(!m){w->failed=1;return 0;}
 m->state=(ZCMineState){.x=x,.y=y,.born=g->time,.pip=2.5f,.floor=floor,.created=!loaded};
 ZCMine **tail=&w->mines;while(*tail)tail=&(*tail)->next;*tail=m;return 1;
}
int zc_world_mine_placeable(const ZCWorld *w,const ZCGame *g,float x,float y){
 if(!isfinite(x)||!isfinite(y)||x<0||y<0||x>3200||y>2880)return 0;
 for(ZCWorldEnemy *n=w->enemies;n;n=n->next){const ZCEnemyState *e=&n->enemy.state;float size=e->type==4?16:32;if(!e->dead&&rect_overlap(x,y,32,64,e->x,e->y,size,size))return 0;}
 for(ZCBarrel *b=w->barrels;b;b=b->next)if(!b->exploding&&rect_overlap(x,y,32,64,b->x,b->y+13,31,31))return 0;
 for(int k=0;k<2;k++)for(ZCFloorTrap *t=w->floor_traps[k];t;t=t->next)if(rect_overlap(x,y,32,64,t->x,t->y,64,64))return 0;
 int tx=(int)(x/32),tx2=(int)(x/32+1),ty=(int)(y/32),ty0=(int)((y+6)/32);
 return zc_game_trap_cell(g,tx,ty0,tx,ty)&&zc_game_trap_cell(g,tx2,ty0,tx2,ty)&&zc_game_trap_cell(g,tx,ty+1,tx,ty+1)&&zc_game_trap_cell(g,tx2,ty+1,tx2,ty+1);
}
int zc_world_place_mine(ZCWorld *w,ZCGame *g,float x,float y){
 if(g->hp<=0||w->crafting.traps[3]<=0||!zc_world_mine_placeable(w,g,x,y))return 0;
 if(!zc_world_add_mine(w,g,x,y,g->floor,0))return 0;
 w->crafting.traps[3]--;return 1;
}
void zc_world_tick_mines(ZCWorld *w,ZCGame *g){
 for(ZCMine *node=w->mines;node;node=node->next){ZCMineState *m=&node->state;float elapsed=g->time-m->born;
  if(!m->exploding&&elapsed>=m->pip){
   m->phase=1;
   if(elapsed<14)m->blink=g->time;
   if(15-elapsed>=.2f&&w->sound){float dx=g->x-m->x,dy=g->y-m->y;float volume=.25f-sqrtf(dx*dx+dy*dy)/2000.f;w->sound(w->sound_context,ZC_SOUND_MINE_BEEP,fmaxf(0,volume));}
   m->pip=elapsed+(15-elapsed)/4;
  }
  if(15-elapsed<=1)m->phase=2;
  if(g->time-m->blink>.3f&&m->phase!=2)m->phase=0;
  if(elapsed>=15&&!m->exploding){
   m->exploding=1;float dx=g->x-m->x,dy=g->y-m->y;
   if(w->sound)w->sound(w->sound_context,ZC_SOUND_EXPLOSION,fmaxf(0,.75f-sqrtf(dx*dx+dy*dy)/2000.f));
   blast_players(w,g,m->x-46,m->y-16);
   for(ZCWorldEnemy *n=w->enemies;n;n=n->next){ZCEnemyState *e=&n->enemy.state;if(!e->dead&&overlaps(m->x-46,m->y-16,128,e->x,e->y,e->type==4?16:32))zc_world_hit(w,g,n,15+w->upgrades.level[1]);}
   zc_house_blast_wall(&g->objects,m->x,m->y);
  }
 }
}
void zc_world_render_mines(ZCWorld *w,float dt,ZCMineDraw draw,void *context){
 if(!isfinite(dt)||dt<0)dt=0;
 ZCMine **link=&w->mines;
 while(*link){ZCMine *node=*link;ZCMineState *m=&node->state;int remove=0;
  if(m->exploding){m->animation+=dt;int frame=(int)(m->animation/.075f);if(frame>10)frame=10;if(draw)draw(context,m,2,frame);remove=(int)(m->animation/.075f)>=11;}
  else if(draw)draw(context,m,1,m->phase);
  if(m->created){m->created_time=fminf(.75f,m->created_time+dt);int frame=(int)(m->created_time/.075f);if(frame<9&&draw)draw(context,m,3,frame);if(frame>=10)m->created=0;}
  if(remove){*link=node->next;free(node);if(*link)link=&(*link)->next;}else link=&node->next;
 }
}

int zc_world_generator_in_range(const ZCGame *g){
 const ZCMapDef *def=zc_campaign_map_def(zc_map_id());
 if(!def->has_generator)return 0;
 float gx=def->generator.x-10,gy=def->generator.y-10;
 float dx=gx-g->x,dy=gy-g->y;
 return g->hp>0&&dx*dx+dy*dy<16384&&rect_overlap(gx,gy,74,42,g->x,g->y,32,32);
}
int zc_world_upgrade_in_range(const ZCGame *g){
 const ZCMapDef *def=zc_campaign_map_def(zc_map_id());
 float ux=def->up_a_grade.x-32,uy=def->up_a_grade.y-8;
 float dx=ux-g->x,dy=uy-g->y;
 return g->hp>0&&dx*dx+dy*dy<16384&&rect_overlap(ux,uy,96,64,g->x,g->y,32,32);
}
int zc_world_start_generator(ZCWorld *w,ZCGame *g){
 if(w->upgrades.power||w->crafting.materials[3]<=0||!zc_world_generator_in_range(g))return 0;
 w->crafting.materials[3]--;w->upgrades.power=1;w->upgrades.generator_timer=g->time;
 if(w->sound)w->sound(w->sound_context,ZC_SOUND_POWER_ON,1);
 return 1;
}
int zc_trap_upgrade_cost(const ZCWorld *w,int id){
 const int base[4]={500,500,350,400};return id>=0&&id<4?base[id]*(w->upgrades.level[id]+1):0;
}
int zc_world_buy_trap_upgrade(ZCWorld *w,ZCGame *g,int id){
 if(id<0||id>3||!w->upgrades.power||!zc_world_upgrade_in_range(g)||w->upgrades.level[id]>=5)return 0;
 unsigned required=id==1?1:id==2?2:id==3?4:0;
 int cost=zc_trap_upgrade_cost(w,id);if((required&&!(w->crafting.discovered&required))||g->points<cost)return 0;
 g->points-=cost;w->upgrades.level[id]++;
 if(id==0){float max=100+w->upgrades.level[0]*20;for(int k=0;k<2;k++)for(ZCFloorTrap *t=w->floor_traps[k];t;t=t->next)t->duration=fminf(max,t->duration+20);}
 if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUY,.3f);
 return 1;
}
int zc_world_buy_weapon_upgrade(ZCWorld *w,ZCGame *g,int slot){
 if(!w||!g||!w->upgrades.power||!zc_world_upgrade_in_range(g))return 0;
 if(slot<0||slot>=g->weapons.count)return 0;
 if(!zc_weapon_upgrade_slot(&g->weapons,slot,&g->points,(g->boosters&4)?5:0)){
  if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
  return 0;
 }
 g->reloading=0;g->reload_timer=0;zc_game_sync_weapon(g);
 if(!w->boss_defeated)g->objects.boss_door_locked=1;
 if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUY,.3f);
 return 1;
}

int zc_world_step_extra_player(ZCWorld *w,ZCGame *p1,ZCGame *gp,ZCInput input){
 if(!w||!p1||!gp)return 0;
 int transitioned=0;
 sync_clock(gp,p1->time-1.f/60.f);
 const ZCMapDef *def=zc_campaign_map_def(w->map_id);
 gp->objects=p1->objects;
 gp->bookshelf_moved=p1->bookshelf_moved;
 if(gp->hp>0){
  /* 1. Stairs (House & Campaign maps) */
  if(w->map_id==ZC_MAP_HOUSE){
   int transition=zc_house_stairs(&gp->x,&gp->y,&gp->floor,&gp->stairs_timer,gp->time,32,0,gp->floor);
   if(transition){
    gp->hit_timer=gp->time;
    if(transition<0&&!w->boss_defeated){p1->objects.boss_door_locked=1;gp->objects.boss_door_locked=1;}
    for(ZCWorldEnemy *n=w->enemies;n;n=n->next)n->enemy.state.route_floor=0;
    transitioned=1;
   }
  }else if(gp->time-gp->stairs_timer>1.5f){
   for(int i=0;i<def->stair_count;i++){
    const ZCMapStair *st=&def->stairs[i];
    if(overlaps(st->x,st->y,32,gp->x,gp->y,32)){
     gp->x=st->dx;gp->y=st->dy;gp->floor=st->to_floor;
     gp->stairs_timer=gp->time;gp->hit_timer=gp->time;
     for(ZCWorldEnemy *n=w->enemies;n;n=n->next)n->enemy.state.route_floor=0;
     transitioned=1;
     break;
    }
   }
  }
  /* 2. Lab Teleporters */
  if(w->map_id==ZC_MAP_LAB){
   static const float tps[4][3]={{416,384,1},{2176,1664,-1},{800,1952,2},{2224,464,0}};
   for(int i=0;i<4;i++){
    if((w->campaign.teleporter_active&(1<<i))&&overlaps(tps[i][0]+16,tps[i][1]+14,32,gp->x,gp->y,32)){
     int dst=(!w->upgrades.power&&i==0)?1:(int)random_value(w,4);
     if(dst==i)dst=(i+1)%4;
     gp->x=tps[dst][0]+16;gp->y=tps[dst][1]+16;gp->floor=(int)tps[dst][2];
     w->campaign.teleporter_active=0;w->campaign.teleporter_cooldown=8.f;
     if(w->sound)w->sound(w->sound_context,ZC_SOUND_TELEPORT,1.f);
     transitioned=1;
     break;
    }
   }
  }
  /* 3. Keys & Fuses pickup (shared with P1/campaign state) */
  if(w->map_id==ZC_MAP_HOUSE){
   zc_house_pick_keys(&p1->objects,gp->x,gp->y);
   gp->objects=p1->objects;
  }else{
   for(int i=0;i<def->key_count;i++){
    uint32_t bit=1u<<i;
    if(!(w->campaign.picked_keys&bit)&&overlaps(def->keys[i].x,def->keys[i].y,32,gp->x,gp->y,32)){
     w->campaign.picked_keys|=bit;w->campaign.keys_held|=bit;
    }
   }
   if(w->map_id==ZC_MAP_LAB){
    static const float fuses[3][2]={{480,512},{864,1952},{2256,1504}};
    for(int i=0;i<3;i++){
     uint32_t bit=1u<<i;
     if(!(w->campaign.picked_fuses&bit)&&overlaps(fuses[i][0],fuses[i][1],32,gp->x,gp->y,32)){
      w->campaign.picked_fuses|=bit;w->campaign.fuses_held++;
     }
    }
   }
  }
  /* 4. Material boxes, Doors, Map Objects, Machines & Weapon Crates interaction on X */
  if(input.action){
   for(int i=0;i<def->box_count&&i<8;i++){
    float bx=def->boxes[i].x,by=def->boxes[i].y;
    if(!(w->crafting.opened&(1u<<i))&&overlaps(bx-16,by-16,64,gp->x,gp->y,32)){
     int item=zc_crafting_material(random_value(w,7)+1);
     if(w->crafting.materials[item]<2147483647)w->crafting.materials[item]++;
     w->crafting.opened|=1u<<i;
     if(i<4){w->crafting.item[i]=item+1;w->crafting.rise[i]=0;w->crafting.timer[i]=gp->time;}
     if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUY,.3f);
    }
   }
   if(w->map_id==ZC_MAP_HOUSE){
    uint32_t old_doors=p1->objects.open_doors;
    for(int id=1;id<=9;id++){
     ZCDoorResult dr=team_door(w,p1,gp,id);
     if((dr==ZC_DOOR_NO_KEY||dr==ZC_DOOR_NO_POINTS)&&w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
    }
    gp->objects=p1->objects;
    if(p1->objects.open_doors!=old_doors&&w->sound)w->sound(w->sound_context,ZC_SOUND_DOOR,1.f);
    if(w->upgrades.power&&!p1->bookshelf_moved&&overlaps(1302,1398,64,gp->x,gp->y,32)){
     w->bookshelf_pending=1;
    }
   }else{
    for(int i=0;i<def->door_count;i++){
     if(w->campaign.open_doors&(1u<<i))continue;
     const ZCMapDoor *d=&def->doors[i];
     if(!overlaps(d->x-12,d->y-12,56,gp->x,gp->y,32))continue;
     if(d->key_bit){
      if(w->campaign.keys_held&(uint32_t)d->key_bit){
       w->campaign.keys_held&=~(uint32_t)d->key_bit;
       w->campaign.open_doors|=1u<<i;
       int tx=(int)d->x/32,ty=(int)d->y/32;
       zc_map_clear_cell(tx,ty);if(d->sideways)zc_map_clear_cell(tx,ty+1);
       if(w->sound)w->sound(w->sound_context,ZC_SOUND_DOOR,1.f);
      }else if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
     }else if(team_pay(w,p1,gp,d->cost)){
      w->campaign.open_doors|=1u<<i;
      int tx=(int)d->x/32,ty=(int)d->y/32;
      zc_map_clear_cell(tx,ty);if(d->sideways)zc_map_clear_cell(tx,ty+1);
      if(w->sound)w->sound(w->sound_context,ZC_SOUND_DOOR,1.f);
     }else if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
    }
    if(w->map_id==ZC_MAP_LAB){
     if(!w->upgrades.power&&overlaps(2294,662,52,gp->x,gp->y,32)){
      if(w->campaign.fuses_held>=3){w->campaign.fuses_held=0;w->upgrades.power=1;w->campaign.teleporter_active=15;if(w->sound)w->sound(w->sound_context,ZC_SOUND_POWER_ON,1.f);}
      else if(w->sound)w->sound(w->sound_context,ZC_SOUND_BUZZ,.3f);
     }
     if(!w->campaign.blackboard_solved&&overlaps(3436,684,72,gp->x,gp->y,32)){
      w->campaign.blackboard_solved=1;if(w->sound)w->sound(w->sound_context,ZC_SOUND_POWER_ON,1.f);
     }
    }
    if(w->map_id==ZC_MAP_PLANE){
     if(overlaps(1904,2576,48,gp->x,gp->y,32))w->campaign.note_open=1;
     else if(!w->campaign.flappy_beat&&overlaps(1968,2608,48,gp->x,gp->y,32)){
      w->campaign.flappy_active=1;w->campaign.flappy_y=240;w->campaign.flappy_vy=0;w->campaign.flappy_wall_x=520;w->campaign.flappy_gap_y=200;w->campaign.flappy_score=0;
     }
     else if(w->campaign.plane_going_down&&!w->campaign.autopilot_done&&overlaps(592,2544,48,gp->x,gp->y,32)){
      w->campaign.autopilot_done=1;w->campaign.plane_going_down=0;w->map_completed=1;w->boss_defeated=1;zc_game_add_points(gp,5000);
      if(w->sound)w->sound(w->sound_context,ZC_SOUND_POWER_ON,1.f);
     }
    }
    if(w->map_id==ZC_MAP_CASINO){
     static const float elev[6][2]={{640,992},{1856,992},{3072,992},{608,2240},{2016,2240},{768,3488}};
     for(int i=0;i<6;i++)if(overlaps(elev[i][0]-16,elev[i][1]-16,48,gp->x,gp->y,32)){w->campaign.elevator_open=1;w->campaign.elevator_cursor=0;break;}
    }
   }
   if(!p1->objects.pending_door)zc_world_start_generator(w,gp);
   int mag_level=(gp->boosters&4)?5:0;
   if(!p1->objects.pending_door){
    mag_level=machines_use(w,def,gp);
    crates_buy(w,gp,mag_level);
   }
  }
  /* 5. Power-up drops pickup for extra players */
  ZCDrop **drop=&w->drops;
  while(*drop){ZCDrop *d=*drop;
   if(overlaps(d->x,d->y,32,gp->x,gp->y,32)){zc_game_collect_power(gp,d->id);w->pickups++;w->pickup_serial[d->id]++;w->last_pickup=d->id;*drop=d->next;free(d);continue;}
   drop=&d->next;
  }
  zc_power_expire(&gp->power,gp->time,gp->reloading);
  zc_game_player_step(gp,input);
  step_bullets(w,gp);
 }
 return transitioned;
}

#include "world_snapshot.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
 uint32_t magic,version,size,checksum,rng,enemies,slimes,drops;
 int32_t difficulty,round,left;float spawn_timer;
} Header;
typedef struct {ZCEnemyState state;float death_time;int32_t count,cursor;} EnemyRecord;
typedef struct {float x,y,time,size;int32_t grown;} SlimeRecord;
typedef struct {float x,y,animation,created_time;int32_t exploding,created;} BarrelRecord;
typedef struct {float x,y,duration,timer,animation,created_time;int32_t kind,created;} FloorTrapRecord;
typedef struct {float x,y,born,animation,blink;int32_t id;} DropRecord;
static uint32_t hash(const unsigned char *p,size_t n){uint32_t h=2166136261u;for(size_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
static uint32_t snapshot_hash(const unsigned char *data,size_t size){
 /* The checksum field itself is omitted; all metadata remains authenticated. */
 uint32_t h=hash(data,12);for(size_t i=16;i<size;i++)h=(h^data[i])*16777619u;return h;
}
int zc_world_pack(const ZCWorld *w,void **out,size_t *size){
 if(!w||!out||!size||w->failed)return 0;
 Header h={0};h.magic=0x5a435753;h.version=11;h.rng=w->rng;h.difficulty=w->difficulty;h.round=w->round;h.left=w->left;h.spawn_timer=w->spawn_timer;
 uint32_t barrels=0;size_t bytes=sizeof h+12+sizeof(ZCCrafting)+sizeof(ZCTrapUpgrades);
 uint32_t mines=0;for(ZCMine *m=w->mines;m;m=m->next){mines++;bytes+=sizeof(ZCMineState);}uint32_t floor_traps=0;
 for(int k=0;k<2;k++)for(ZCFloorTrap *t=w->floor_traps[k];t;t=t->next){floor_traps++;bytes+=sizeof(FloorTrapRecord)+4;}
 for(ZCBarrel *b=w->barrels;b;b=b->next){barrels++;bytes+=sizeof(BarrelRecord);}
 for(ZCWorldEnemy *e=w->enemies;e;e=e->next){if(e->enemy.path_count<0||e->enemy.path_count>9000)return 0;bytes+=sizeof(EnemyRecord)+8+(size_t)e->enemy.path_count*4;h.enemies++;}
 for(ZCSlime *s=w->slimes;s;s=s->next){bytes+=sizeof(SlimeRecord);h.slimes++;}
 for(ZCDrop *d=w->drops;d;d=d->next){bytes+=sizeof(DropRecord);h.drops++;}
 if(bytes>8*1024*1024)return 0;
 h.size=(uint32_t)bytes;
 unsigned char *data=malloc(bytes);if(!data)return 0;memcpy(data,&h,sizeof h);size_t offset=sizeof h;memcpy(data+offset,&barrels,4);offset+=4;memcpy(data+offset,&w->crafting,sizeof w->crafting);offset+=sizeof w->crafting;
 for(ZCWorldEnemy *e=w->enemies;e;e=e->next){EnemyRecord r={e->enemy.state,e->death_time,e->enemy.path_count,e->enemy.path_cursor};memcpy(data+offset,&r,sizeof r);offset+=sizeof r;
  memcpy(data+offset,e->enemy.path,(size_t)r.count*4);offset+=(size_t)r.count*4;
 }
 for(ZCSlime *s=w->slimes;s;s=s->next){SlimeRecord r={s->x,s->y,s->time,s->size,s->grown};memcpy(data+offset,&r,sizeof r);offset+=sizeof r;}
 for(ZCDrop *d=w->drops;d;d=d->next){DropRecord r={d->x,d->y,d->born,d->animation,d->blink,d->id};memcpy(data+offset,&r,sizeof r);offset+=sizeof r;}
 for(ZCBarrel *b=w->barrels;b;b=b->next){BarrelRecord r={b->x,b->y,b->animation,b->created_time,b->exploding,b->created};memcpy(data+offset,&r,sizeof r);offset+=sizeof r;}
 memcpy(data+offset,&floor_traps,4);offset+=4;
 for(ZCWorldEnemy *e=w->enemies;e;e=e->next){float effects[2]={e->nail_until,e->oil};memcpy(data+offset,effects,8);offset+=8;}
 for(int k=0;k<2;k++)for(ZCFloorTrap *t=w->floor_traps[k];t;t=t->next){FloorTrapRecord r={t->x,t->y,t->duration,t->timer,t->animation,t->created_time,t->kind,t->created};memcpy(data+offset,&r,sizeof r);offset+=sizeof r;}
 memcpy(data+offset,&mines,4);offset+=4;
 for(ZCMine *m=w->mines;m;m=m->next){memcpy(data+offset,&m->state,sizeof m->state);offset+=sizeof m->state;}
 memcpy(data+offset,&w->upgrades,sizeof w->upgrades);offset+=sizeof w->upgrades;
 for(int k=0;k<2;k++)for(ZCFloorTrap *t=w->floor_traps[k];t;t=t->next){int32_t destroyed=t->destroyed;memcpy(data+offset,&destroyed,4);offset+=4;}
 h.checksum=snapshot_hash(data,bytes);memcpy(data,&h,sizeof h);*out=data;*size=bytes;return 1;
}
int zc_world_unpack(ZCWorld *w,const void *input,size_t size){
 if(!w||!input||size<sizeof(Header)||size>8*1024*1024)return 0;
 const unsigned char *data=input;Header h;memcpy(&h,data,sizeof h);
 if(h.magic!=0x5a435753||(h.version!=6&&h.version!=7&&h.version!=8&&h.version!=9&&h.version!=10&&h.version!=11)||h.size!=size||h.checksum!=snapshot_hash(data,size)||!h.rng||
    h.round<1||h.round>100000||!isfinite(h.spawn_timer)||h.spawn_timer<0||h.enemies>(size-sizeof h)/sizeof(EnemyRecord)||h.slimes>(size-sizeof h)/sizeof(SlimeRecord)||h.drops>(size-sizeof h)/sizeof(DropRecord))return 0;
 uint32_t barrels=0;size_t extra=h.version>=7?4:0;
 if(h.version>=8)extra+=sizeof(ZCCrafting);
 if(size<sizeof h+extra)return 0;
 if(extra)memcpy(&barrels,data+sizeof h,4);
 if(barrels>(size-sizeof h-extra)/sizeof(BarrelRecord))return 0;
 ZCWorld candidate;if(!zc_world_init(&candidate,h.difficulty,h.rng))return 0;
 if(h.version>=8){memcpy(&candidate.crafting,data+sizeof h+4,sizeof candidate.crafting);if(!zc_crafting_valid(&candidate.crafting))goto fail;}
 candidate.round=h.round;
 if(!zc_wave_rules(h.round,h.difficulty,&candidate.wave)||h.left<0||h.left>candidate.wave.count*3)goto fail;
 candidate.left=h.left;candidate.spawn_timer=h.spawn_timer;size_t offset=sizeof h+extra;
 ZCWorldEnemy **tail=&candidate.enemies;
 for(uint32_t i=0;i<h.enemies;i++){
  if(size-offset<sizeof(EnemyRecord))goto fail;
  EnemyRecord r;memcpy(&r,data+offset,sizeof r);offset+=sizeof r;
  if(r.count<0||r.count>9000||r.cursor< -1||r.cursor>= (r.count?r.count:1)||!isfinite(r.death_time)||r.death_time<0||size-offset<(size_t)r.count*4)goto fail;
  ZCWorldEnemy *node=calloc(1,sizeof *node);if(!node)goto fail;
  if(!zc_enemy_restore(&node->enemy,&r.state,100,90)){free(node);goto fail;}
  node->id=++candidate.enemy_serial;
  *tail=node;tail=&node->next;node->enemy.state=r.state;node->enemy.path_count=r.count;node->enemy.path_cursor=r.cursor;node->death_time=r.death_time;
  memcpy(node->enemy.path,data+offset,(size_t)r.count*4);offset+=(size_t)r.count*4;
  for(int k=0;k<r.count;k++)if(node->enemy.path[k]>=9000)goto fail;
 }
 ZCSlime **sl=&candidate.slimes;
 for(uint32_t i=0;i<h.slimes;i++){
  if(size-offset<sizeof(SlimeRecord))goto fail;
  SlimeRecord r;memcpy(&r,data+offset,sizeof r);offset+=sizeof r;
  if(!isfinite(r.x)||!isfinite(r.y)||!isfinite(r.time)||!isfinite(r.size)||r.time<0||r.size<0||r.size>64||(r.grown!=0&&r.grown!=1))goto fail;
  ZCSlime *s=calloc(1,sizeof *s);if(!s)goto fail;s->x=r.x;s->y=r.y;s->time=r.time;s->size=r.size;s->grown=r.grown;*sl=s;sl=&s->next;
 }
 for(uint32_t i=0;i<h.drops;i++){
  if(size-offset<sizeof(DropRecord))goto fail;
  DropRecord r;memcpy(&r,data+offset,sizeof r);offset+=sizeof r;
  if(!isfinite(r.x)||!isfinite(r.y)||!isfinite(r.born)||!isfinite(r.animation)||!isfinite(r.blink)||r.animation<0||r.blink<0||r.born<0||r.id<1||r.id>7)goto fail;
  if(!zc_world_add_drop(&candidate,r.id,r.x,r.y,r.born))goto fail;
  ZCDrop *last=candidate.drops;while(last->next)last=last->next;last->animation=r.animation;last->blink=r.blink;
 }
 for(uint32_t i=0;i<barrels;i++){
  if(size-offset<sizeof(BarrelRecord))goto fail;
  BarrelRecord r;memcpy(&r,data+offset,sizeof r);offset+=sizeof r;
  if(!isfinite(r.x)||!isfinite(r.y)||!isfinite(r.animation)||!isfinite(r.created_time)||r.animation<0||r.created_time<0||r.animation>1||r.created_time>1||(r.exploding!=0&&r.exploding!=1)||(r.created!=0&&r.created!=1))goto fail;
  if(!zc_world_add_barrel(&candidate,r.x,r.y,1))goto fail;
  ZCBarrel *last=candidate.barrels;while(last->next)last=last->next;
  last->animation=r.animation;last->created_time=r.created_time;last->exploding=r.exploding;last->created=r.created;
 }
 if(h.version>=9){
  if(size-offset<4)goto fail;
  uint32_t count;memcpy(&count,data+offset,4);offset+=4;
  if(count>(size-offset)/sizeof(FloorTrapRecord))goto fail;
  for(ZCWorldEnemy *e=candidate.enemies;e;e=e->next){
   if(size-offset<8)goto fail;
   float effects[2];memcpy(effects,data+offset,8);offset+=8;
   if(!isfinite(effects[0])||effects[0]<0||!isfinite(effects[1])||effects[1]<0||effects[1]>.75f)goto fail;
   e->nail_until=effects[0];e->oil=effects[1];
  }
  for(uint32_t i=0;i<count;i++){
   if(size-offset<sizeof(FloorTrapRecord))goto fail;
   FloorTrapRecord r;memcpy(&r,data+offset,sizeof r);offset+=sizeof r;
   if(!isfinite(r.x)||!isfinite(r.y)||!isfinite(r.duration)||r.duration<0||r.duration>200||!isfinite(r.timer)||r.timer<0||!isfinite(r.animation)||r.animation<0||r.animation>.75f||!isfinite(r.created_time)||r.created_time<0||r.created_time>.75f||(r.created!=0&&r.created!=1))goto fail;
   if(!zc_world_add_floor_trap(&candidate,r.kind,r.x,r.y,1))goto fail;
   ZCFloorTrap *last=candidate.floor_traps[r.kind];while(last->next)last=last->next;
   last->duration=r.duration;last->destroyed=r.duration<=0;last->timer=r.timer;last->animation=r.animation;last->created_time=r.created_time;last->created=r.created;
  }
 }
 if(h.version>=10){
  if(size-offset<4)goto fail;
  uint32_t count;memcpy(&count,data+offset,4);offset+=4;
  if(count>(size-offset)/sizeof(ZCMineState))goto fail;
  for(uint32_t i=0;i<count;i++){
   ZCMineState r;memcpy(&r,data+offset,sizeof r);offset+=sizeof r;
   if(!isfinite(r.x)||!isfinite(r.y)||!isfinite(r.born)||r.born<0||!isfinite(r.pip)||r.pip<0||!isfinite(r.blink)||r.blink<0||!isfinite(r.animation)||r.animation<0||r.animation>1.1f||!isfinite(r.created_time)||r.created_time<0||r.created_time>.75f||r.phase<0||r.phase>2||(r.exploding!=0&&r.exploding!=1)||(r.created!=0&&r.created!=1))goto fail;
   ZCGame clock={0};clock.time=r.born;if(!zc_world_add_mine(&candidate,&clock,r.x,r.y,r.floor,1))goto fail;
   ZCMine *last=candidate.mines;while(last->next)last=last->next;last->state=r;
  }
 }
 if(h.version>=11){
  if(size-offset<sizeof(ZCTrapUpgrades))goto fail;
  memcpy(&candidate.upgrades,data+offset,sizeof candidate.upgrades);offset+=sizeof candidate.upgrades;
  if((candidate.upgrades.power!=0&&candidate.upgrades.power!=1)||!isfinite(candidate.upgrades.generator_timer)||candidate.upgrades.generator_timer<0||!isfinite(candidate.upgrades.machine_time)||candidate.upgrades.machine_time<0||candidate.upgrades.machine_time>11.2f)goto fail;
  for(int i=0;i<4;i++)if(candidate.upgrades.level[i]<0||candidate.upgrades.level[i]>5)goto fail;
  for(int k=0;k<2;k++)for(ZCFloorTrap *t=candidate.floor_traps[k];t;t=t->next){
   if(size-offset<4)goto fail;
   int32_t destroyed;memcpy(&destroyed,data+offset,4);offset+=4;
   if(destroyed!=0&&destroyed!=1)goto fail;
   t->destroyed=destroyed;
  }
 }
 if(offset!=size)goto fail;
 candidate.bullet_hit=w->bullet_hit;candidate.bullet_hit_context=w->bullet_hit_context;
 candidate.player_death=w->player_death;candidate.player_death_context=w->player_death_context;
 candidate.player_hit=w->player_hit;candidate.player_hit_context=w->player_hit_context;
 candidate.damage=w->damage;candidate.damage_context=w->damage_context;
 candidate.sound=w->sound;candidate.sound_context=w->sound_context;
 zc_world_destroy(w);*w=candidate;return 1;
fail:zc_world_destroy(&candidate);return 0;
}

#include "save.h"
#include "world_snapshot.h"
#include <athena/memcard.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stddef.h>
#define DIR "/BREW-00005-ZC"
#define LEGACY_DIR "/ZOMBIECUBES"
/* Versioned checkpoint for the implemented player/pistol slice. Extend with
 * all world/entity state before exposing as the original full-game SaveInfo. */
typedef struct {uint32_t magic,version,size,checksum;ZCGame game;} Record;
/* Frozen v8 projectile layout: the only addition in v9 is smoke state. */
typedef struct {float x,y,dx,dy,travel;int active;float hit_x,hit_y;int hit_active;uint32_t order;} Bullet8;
typedef struct {
 float x,y,aim_x,aim_y,time,shot_timer,reload_timer,hit_timer;
 int hp,magazine,reserve,points,reloading,floor;float stairs_timer;uint32_t bullet_serial;
 Bullet8 bullets[ZC_BULLETS];ZCHouseObjects objects;ZCPowerState power;
} Game8;
typedef struct {uint32_t magic,version,size,checksum;Game8 game;} Record8;
static int active_port=-1;
static int format_tried[ATHENA_MEMCARD_PORTS];
static int dir_prepared=0;
static int dir_prepared_port=-1;

int zc_save_active_port(void){
    int rc=athena_memcard_prepare();
    if(rc<0){active_port=-1;dir_prepared=0;return rc;}
    for(int p=0;p<ATHENA_MEMCARD_PORTS;p++){
        AthenaMemcardInfo info;
        if(athena_memcard_get_info(p,&info)==ATHENA_MEMCARD_OK&&
           info.type==ATHENA_MEMCARD_TYPE_PS2&&info.formatted){
            if(active_port!=p)dir_prepared=0;
            active_port=p;
            return p;
        }
    }
    for(int p=0;p<ATHENA_MEMCARD_PORTS;p++){
        if(format_tried[p])continue;
        AthenaMemcardInfo info;
        if(athena_memcard_get_info(p,&info)==ATHENA_MEMCARD_OK&&
           info.type==ATHENA_MEMCARD_TYPE_PS2&&!info.formatted){
            format_tried[p]=1;
            int fr=athena_memcard_format(p);
            if(fr==ATHENA_MEMCARD_OK){
                active_port=p;
                dir_prepared=0;
                return p;
            }
        }
    }
    active_port=-1;
    dir_prepared=0;
    return ATHENA_MEMCARD_ERR_NO_CARD;
}

static uint32_t game_hash(const void *data,size_t size){
 const unsigned char *p=data;uint32_t h=2166136261u;
 for(size_t i=0;i<size;i++)h=(h^p[i])*16777619u;
 return h;
}
static uint32_t checksum(const Record *r){return game_hash(&r->game,sizeof r->game);}
static FILE *open_icon_source(const char *name){
    static const char *const prefixes[]={"assets/save/","cdfs:/assets/save/","cdfs:assets/save/","cdrom0:/assets/save/","host:assets/save/"};
    char source[128];
    for(size_t i=0;i<sizeof(prefixes)/sizeof(prefixes[0]);i++){
        snprintf(source,sizeof source,"%s%s",prefixes[i],name);
        FILE *f=fopen(source,"rb");
        if(f)return f;
    }
    return NULL;
}
static int icon_file(int port,const char *name){
    char target[80];snprintf(target,sizeof target,DIR "/%s",name);
    FILE *f=open_icon_source(name);if(!f)return ATHENA_MEMCARD_ERR_IO;
    if(fseek(f,0,SEEK_END)){fclose(f);return ATHENA_MEMCARD_ERR_IO;}long n=ftell(f);rewind(f);
    if(n<=0||n>1048576){fclose(f);return ATHENA_MEMCARD_ERR_IO;}
    void *data=malloc(n);if(!data){fclose(f);return ATHENA_MEMCARD_ERR_MEMORY;}
    if(fread(data,1,n,f)!=(size_t)n){free(data);fclose(f);return ATHENA_MEMCARD_ERR_IO;}fclose(f);
    AthenaMemcardWriteOptions opt={.create_dirs=true,.atomic=true};int rc=athena_memcard_write_file(port,target,data,n,&opt);free(data);return rc<0?rc:0;
}
static int prepare_directory(void){
    int port=zc_save_active_port();if(port<0)return port;
    if(dir_prepared&&dir_prepared_port==port){
        /* Verify icon.sys still exists in case the Memory Card was swapped */
        void *probe=NULL;size_t pn=0;
        if(athena_memcard_read_file(port,DIR "/icon.sys",&probe,&pn,NULL,NULL)>=0&&pn==ATHENA_MEMCARD_ICON_SYS_SIZE){
            free(probe);return 0;
        }
        free(probe);
        dir_prepared=0;
    }
    int rc;
    if((rc=icon_file(port,"idle.ico"))<0||(rc=icon_file(port,"delete.ico"))<0)return rc;
    AthenaMemcardIconSys icon;athena_memcard_icon_sys_defaults(&icon);
    icon.title="Zombie Cubes";icon.icon="idle.ico";icon.copy_icon="idle.ico";icon.delete_icon="delete.ico";
    unsigned char data[ATHENA_MEMCARD_ICON_SYS_SIZE];rc=athena_memcard_build_icon_sys(&icon,data);if(rc<0)return rc;
    AthenaMemcardWriteOptions opt={.create_dirs=true,.atomic=true};rc=athena_memcard_write_file(port,DIR "/icon.sys",data,sizeof data,&opt);if(rc<0)return rc;
    dir_prepared=1;
    dir_prepared_port=port;
    return 0;
}
int zc_save_prepare_dir(void){
    return prepare_directory();
}
int zc_save_read_file(const char *name,void **data,size_t *size){
    int port=zc_save_active_port();if(port<0)return port;
    char path[96];
    snprintf(path,sizeof path,DIR "/%s",name);
    int rc=athena_memcard_read_file(port,path,data,size,NULL,NULL);
    if(rc>=0)return 0;
    snprintf(path,sizeof path,LEGACY_DIR "/%s",name);
    rc=athena_memcard_read_file(port,path,data,size,NULL,NULL);
    return rc<0?rc:0;
}
int zc_save_write_file(const char *name,const void *data,size_t size){
    int rc=prepare_directory();if(rc<0)return rc;
    char path[96];
    snprintf(path,sizeof path,DIR "/%s",name);
    AthenaMemcardWriteOptions opt={.create_dirs=true,.atomic=true};
    rc=athena_memcard_write_file(active_port,path,data,size,&opt);
    return rc<0?rc:0;
}
int zc_save(const ZCGame *g){
    Record r={0};r.magic=0x5a435331;r.version=10;r.size=sizeof r;r.game=*g;
    for(int i=0;i<ZC_BULLETS;i++)memset(r.game.bullets[i].hit_enemies,0,sizeof r.game.bullets[i].hit_enemies);
    r.checksum=checksum(&r);
    return zc_save_write_file("checkpoint.bin",&r,sizeof r);
}
static int valid_record(const Record *r){
    const ZCGame *v=&r->game;
    if((v->objects.destroyed_walls&~3u)||(v->objects.open_doors&~511u)||(v->objects.keys&~3u)||(v->objects.picked_keys&~3u)||v->objects.pending_door<0||v->objects.pending_door>9)return 0;
    if(v->objects.code_ready!=0&&v->objects.code_ready!=1)return 0;
    for(int i=0;i<4;i++)if(v->objects.code[i]<0||v->objects.code[i]>9)return 0;
    if(v->floor<-2||v->floor>5||!isfinite(v->stairs_timer)||v->stairs_timer<0||(v->objects.boss_door_locked!=0&&v->objects.boss_door_locked!=1))return 0;
    if((v->power.active&~156u)||v->power.armor<0||v->power.armor>2||v->power.time_level<0||v->power.time_level>6||v->power.speed_level<0||v->power.speed_level>5||v->power.health_level<0||v->power.health_level>1||v->power.chance_level<0||v->power.chance_level>5||v->power.luck<0)return 0;
    for(int i=0;i<8;i++)if(!isfinite(v->power.ends[i])||v->power.ends[i]<0)return 0;
    if(r->magic!=0x5a435331||r->version!=10||r->size!=sizeof *r||r->checksum!=checksum(r)||
       !isfinite(v->x)||!isfinite(v->y)||!isfinite(v->aim_x)||!isfinite(v->aim_y)||
       !isfinite(v->time)||!isfinite(v->shot_timer)||!isfinite(v->reload_timer)||!isfinite(v->hit_timer)||
       fabsf(v->aim_x)>1.001f||fabsf(v->aim_y)>1.001f||v->time<0||v->shot_timer<0||v->reload_timer<0||
       v->hp<1||v->hp>10||v->magazine<0||v->magazine>500||v->reserve<0||v->reserve>3000||v->points<0||
       (v->reloading!=0&&v->reloading!=1)||zc_game_blocked(v,v->x+16,v->y+16,0))return 0;
    if(v->weapons.count<1||v->weapons.count>2||v->weapons.active<0||v->weapons.active>=v->weapons.count)return 0;
    for(int s=0;s<v->weapons.count;s++){
        if(v->weapons.slots[s].id<0||v->weapons.slots[s].id>=ZC_WEP_COUNT)return 0;
        if(v->weapons.slots[s].magazine<0||v->weapons.slots[s].magazine>500||v->weapons.slots[s].reserve<0||v->weapons.slots[s].reserve>3000)return 0;
    }
    for(int i=0;i<ZC_BULLETS;i++){
        const ZCBullet *b=&v->bullets[i];
        if((b->active!=0&&b->active!=1)||(b->hit_active!=0&&b->hit_active!=1)||(b->smoke!=0&&b->smoke!=1)||!isfinite(b->smoke_time)||b->smoke_time<0||(b->active&&b->smoke))return 0;
        if(b->hit_active&&(!isfinite(b->hit_x)||!isfinite(b->hit_y)))return 0;
        if((b->active||b->smoke)&&(!isfinite(b->x)||!isfinite(b->y)||!isfinite(b->dx)||!isfinite(b->dy)||!isfinite(b->travel)||b->travel<0||fabsf(b->dx)>32.01f||fabsf(b->dy)>32.01f))return 0;
    }
    return 1;
}
static int decode_record(const void *data,size_t size,Record *out){
 if(size<16)return 0;
 uint32_t header[4];memcpy(header,data,sizeof header);
 if(header[0]!=0x5a435331||header[2]!=size)return 0;
 if(header[1]==10&&size==sizeof *out){memcpy(out,data,size);return valid_record(out);}
 if(header[1]!=8||size!=sizeof(Record8)||sizeof(Record8)!=2744||offsetof(ZCGame,bullets)!=offsetof(Game8,bullets)||offsetof(ZCBullet,smoke_time)!=sizeof(Bullet8))return 0;
 Record8 old;memcpy(&old,data,sizeof old);
 if(old.checksum!=game_hash(&old.game,sizeof old.game))return 0;
 memset(out,0,sizeof *out);out->magic=old.magic;out->version=10;out->size=sizeof *out;
 memcpy(&out->game,&old.game,offsetof(Game8,bullets));
 for(int i=0;i<ZC_BULLETS;i++)memcpy(&out->game.bullets[i],&old.game.bullets[i],sizeof(Bullet8));
 out->game.objects=old.game.objects;out->game.power=old.game.power;
 zc_weapon_inv_reset(&out->game.weapons);
 out->game.weapons.slots[0].magazine=out->game.magazine;
 out->game.weapons.slots[0].reserve=out->game.reserve;
 out->checksum=checksum(out);
 return valid_record(out);
}
int zc_load(ZCGame *g){
 void *data=NULL;size_t n=0;
 int rc=zc_save_read_file("checkpoint.bin",&data,&n);if(rc<0)return rc;
 Record r;int ok=decode_record(data,n,&r);free(data);if(!ok)return ATHENA_MEMCARD_ERR_IO;
 *g=r.game;return 0;
}

/* One atomic file contains player and world, so a failed write cannot pair
 * a new player checkpoint with an old wave. */
typedef struct {uint32_t magic,version,player_size,world_size,checksum;} SessionHeader;
static uint32_t session_hash(const unsigned char *data,size_t size){
    uint32_t h=2166136261u;
    for(size_t i=0;i<size;i++)if(i<16||i>=20)h=(h^data[i])*16777619u;
    return h;
}
int zc_save_session(const ZCGame *g,const ZCWorld *w){
    Record r={0};r.magic=0x5a435331;r.version=10;r.size=sizeof r;r.game=*g;
    for(int i=0;i<ZC_BULLETS;i++)memset(r.game.bullets[i].hit_enemies,0,sizeof r.game.bullets[i].hit_enemies);
    r.checksum=checksum(&r);
    if(!valid_record(&r))return ATHENA_MEMCARD_ERR_ARGUMENT;
    void *world_data=NULL;size_t world_size=0;
    if(!zc_world_pack(w,&world_data,&world_size))return ATHENA_MEMCARD_ERR_MEMORY;
    size_t size=sizeof(SessionHeader)+sizeof r+world_size;
    unsigned char *data=malloc(size);if(!data){free(world_data);return ATHENA_MEMCARD_ERR_MEMORY;}
    SessionHeader header={0x5a435345,1,sizeof r,(uint32_t)world_size,0};
    memcpy(data,&header,sizeof header);memcpy(data+sizeof header,&r,sizeof r);
    memcpy(data+sizeof header+sizeof r,world_data,world_size);free(world_data);
    header.checksum=session_hash(data,size);memcpy(data,&header,sizeof header);
    int rc=zc_save_write_file("session.bin",data,size);
    free(data);return rc<0?rc:0;
}
int zc_load_session(ZCGame *g,ZCWorld *w){
    void *data=NULL;size_t size=0;
    int rc=zc_save_read_file("session.bin",&data,&size);if(rc<0)return rc;
    if(size<sizeof(SessionHeader)+16){free(data);return ATHENA_MEMCARD_ERR_IO;}
    SessionHeader h;Record r;memcpy(&h,data,sizeof h);
    int ok=h.magic==0x5a435345&&h.version==1&&h.player_size>=16&&h.player_size<=size-sizeof h&&
        h.world_size==size-sizeof h-h.player_size&&h.checksum==session_hash(data,size);
    if(ok)ok=decode_record((unsigned char *)data+sizeof h,h.player_size,&r);
    if(ok)ok=zc_world_unpack(w,(unsigned char *)data+sizeof h+h.player_size,h.world_size);
    free(data);if(!ok)return ATHENA_MEMCARD_ERR_IO;*g=r.game;return 0;
}

/* GameScreen.doGameOver clears the resumable run, retaining profile data. */
int zc_forget_session(void){
 int port=zc_save_active_port();if(port<0)return port;
 static const char *const paths[]={
  DIR "/session.bin",DIR "/checkpoint.bin",
  LEGACY_DIR "/session.bin",LEGACY_DIR "/checkpoint.bin"
 };
 int err=0;
 for(size_t i=0;i<sizeof(paths)/sizeof(paths[0]);i++){
  int rc=athena_memcard_remove(port,paths[i],false,NULL,NULL);
  if(rc<0&&rc!=ATHENA_MEMCARD_ERR_NOT_FOUND&&err==0)err=rc;
 }
 return err;
}

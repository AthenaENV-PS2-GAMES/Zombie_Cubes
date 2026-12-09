#include "house_objects.h"
#include <string.h>
#include "house_tiles.h"
/* World.setHouse object list. Input.Keys.F7=250 and ConnectionResult's
 * DRIVE_EXTERNAL_STORAGE_REQUIRED=1500 were recovered from the same APK. */
const ZCHouseDoor zc_house_doors[9]={
 {640,864,0,1000,0,0},{800,608,1,750,0,0},{832,800,0,250,0,0},
 {960,800,0,5000,ZC_KEY_BEDROOM,0},{1056,704,0,300,0,0},
 {1280,640,1,5000,ZC_KEY_GARAGE,0},{2464,1280,0,1000,0,1},
 {1824,1216,1,1200,0,0},{992,1280,0,1500,0,0}
};
static int overlap(float x,float y,int a,int b,int width,int height){return x<a+width&&x+32>a&&y<b+height&&y+32>b;}
void zc_house_objects_reset(ZCHouseObjects *o){memset(o,0,sizeof *o);}
int zc_house_pick_keys(ZCHouseObjects *o,float x,float y){
 if(!o)return 0;
 const int positions[2][2]={{992,896},{608,928}};int picked=0;
 for(int i=0;i<2;i++){uint32_t bit=1u<<i;
  if(!(o->picked_keys&bit)&&overlap(x,y,positions[i][0],positions[i][1],32,32)){o->keys|=bit;o->picked_keys|=bit;picked|=bit;}
 }
 return picked;
}
ZCDoorResult zc_house_door_action(ZCHouseObjects *o,int id,float x,float y,int *points){
 if(!o||!points||id<1||id>9||(o->open_doors&(1u<<(id-1))))return ZC_DOOR_NONE;
 const ZCHouseDoor *d=&zc_house_doors[id-1];
 if(!overlap(x,y,d->x-20,d->y-20,80,80))return ZC_DOOR_NONE;
 if(d->key){if(!(o->keys&d->key))return ZC_DOOR_NO_KEY;o->pending_door=id;return ZC_DOOR_KEY_MINIGAME;}
 if(d->lock){o->pending_door=id;return ZC_DOOR_LOCK_MINIGAME;}
 if(*points<d->cost)return ZC_DOOR_NO_POINTS;
 *points-=d->cost;o->open_doors|=1u<<(id-1);return ZC_DOOR_OPENED;
}
int zc_house_door_finish(ZCHouseObjects *o,int success){
 if(!o||o->pending_door<1||o->pending_door>9)return 0;
 int id=o->pending_door;o->pending_door=0;if(!success)return 0;
 const ZCHouseDoor *d=&zc_house_doors[id-1];
 if(o->open_doors&(1u<<(id-1)))return 0;
 if(d->key){if(!(o->keys&d->key))return 0;o->keys&=~(uint32_t)d->key;}
 o->open_doors|=1u<<(id-1);return id;
}

int zc_house_changed_tile(uint32_t opened,int x,int y,unsigned *visual,unsigned *flags){
 for(unsigned i=0;i<sizeof house_tile_changes/sizeof house_tile_changes[0];i++){
  const int *c=house_tile_changes[i];
  if((opened&(1u<<(c[0]-1)))&&c[1]==x&&c[2]==y){if(visual)*visual=c[3];if(flags)*flags=c[4];return 1;}
 }
 return 0;
}

void zc_house_generate_code(ZCHouseObjects *o,uint32_t seed){
 if(!o||o->code_ready)return;
 uint32_t x=seed?seed:1;
 for(int i=0;i<4;i++){
  do{x^=x<<13;x^=x>>17;x^=x<<5;}while(x<6u);
  o->code[i]=(int)(x%10u);
 }
 o->code_ready=1;
}

uint32_t zc_house_tile_state(const ZCHouseObjects *o){return o->open_doors|(o->boss_door_locked?512u:0u)|(o->destroyed_walls<<10);}

/* Enemy.checkForCrackedWalls: stop at the first surviving tile in this order. */
int zc_house_blast_wall(ZCHouseObjects *o,float x,float y){
 if(!o)return 0;
 const int offsets[][2]={{0,0},{-1,2},{0,2},{1,2},{-1,1},{0,1},{1,1},{-1,0},{1,0},{-1,-1},{0,-1},{1,-1}};
 int tx=(int)(x+16)/32,ty=(int)(y+16)/32;
 for(unsigned j=0;j<sizeof offsets/sizeof offsets[0];j++)
  for(unsigned i=0;i<sizeof house_cracked_walls/sizeof house_cracked_walls[0];i++)
   if(!(o->destroyed_walls&(1u<<i))&&house_cracked_walls[i][0]==tx+offsets[j][0]&&house_cracked_walls[i][1]==ty+offsets[j][1]){o->destroyed_walls|=1u<<i;return 1;}
 return 0;
}

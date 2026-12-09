#ifndef ZC_HOUSE_OBJECTS_H
#define ZC_HOUSE_OBJECTS_H
#include <stdint.h>
enum {ZC_KEY_BEDROOM=1,ZC_KEY_GARAGE=2};
typedef struct {int x,y,sideways,cost,key,lock;} ZCHouseDoor;
typedef struct {uint32_t open_doors,keys,picked_keys,destroyed_walls;int pending_door,code[4],code_ready,boss_door_locked;} ZCHouseObjects;
typedef enum {ZC_DOOR_NONE,ZC_DOOR_OPENED,ZC_DOOR_NO_POINTS,ZC_DOOR_NO_KEY,ZC_DOOR_KEY_MINIGAME,ZC_DOOR_LOCK_MINIGAME} ZCDoorResult;
extern const ZCHouseDoor zc_house_doors[9];
int zc_house_blast_wall(ZCHouseObjects *objects,float x,float y);
uint32_t zc_house_tile_state(const ZCHouseObjects *objects);
int zc_house_changed_tile(uint32_t opened,int x,int y,unsigned *visual,unsigned *flags);
void zc_house_generate_code(ZCHouseObjects *objects,uint32_t seed);
void zc_house_objects_reset(ZCHouseObjects *objects);
int zc_house_pick_keys(ZCHouseObjects *objects,float player_x,float player_y);
ZCDoorResult zc_house_door_action(ZCHouseObjects *objects,int id,float player_x,float player_y,int *points);
/* Called only by the corresponding minigame result. Returns opened door ID. */
int zc_house_door_finish(ZCHouseObjects *objects,int success);
#endif

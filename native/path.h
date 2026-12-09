#ifndef ZC_PATH_H
#define ZC_PATH_H
#include <stdint.h>
typedef struct ZCPathfinder ZCPathfinder;
typedef int (*ZCPathPassable)(int x,int y,void *context);
/* Reusable workspace, independent of enemy count. Result is target-first,
 * excludes the starting cell, matching AStar.getPath() in the APK. */
ZCPathfinder *zc_path_create(int width,int height);
void zc_path_destroy(ZCPathfinder *finder);
/* >=0: path length; -1: invalid input/allocation, -2: output capacity too small. */
int zc_path_find(ZCPathfinder *finder,int start_x,int start_y,int target_x,int target_y,
                 ZCPathPassable passable,void *context,uint32_t *cells,int capacity);
#endif

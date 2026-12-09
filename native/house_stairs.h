#ifndef ZC_HOUSE_STAIRS_H
#define ZC_HOUSE_STAIRS_H
/* Returns +1 going up, -1 down, 0 without transition. Rectangles are Y-up. */
int zc_house_stairs(float *x,float *y,int *floor,float *last_use,float time,int size,int enemy,int target_floor);
#endif

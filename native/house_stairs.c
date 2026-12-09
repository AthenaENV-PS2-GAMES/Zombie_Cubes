#include "house_stairs.h"
int zc_house_stairs(float *x,float *y,int *floor,float *last,float time,int size,int enemy,int target_floor){
 if(!x||!y||!floor||!last)return 0;
 if(enemy&&*floor==target_floor)return 0;
 if(time-*last<=(enemy?1.f:1.1f))return 0;
 const int sx[2]={1120,224},sy[2]={992,2816};const float tx[2]={270,1120},ty[2]={2816,960};
 for(int i=0;i<2;i++){
  if(*x>=sx[i]+32||*x+size<=sx[i]||*y>=sy[i]+32||*y+size<=sy[i])continue;
  /* Controller additionally checks the enemy's top-left distance <64. */
  float dx=*x-sx[i],dy=*y-sy[i];if(enemy&&dx*dx+dy*dy>=4096)continue;
  int direction=i==0?1:-1;*x=tx[i];*y=ty[i];*floor+=direction;*last=time;return direction;
 }
 return 0;
}

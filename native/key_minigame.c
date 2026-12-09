#include "key_minigame.h"
void zc_key_minigame_start(ZCKeyMinigame *g){*g=(ZCKeyMinigame){.y=50,.active=1};}
int zc_key_minigame_step(ZCKeyMinigame *g,float time,float x,float y,int held,int cancel){
 if(!g||!g->active)return 0;
 if(cancel&&g->state!=2){g->active=0;return -1;}
 if(held){
  if(g->state==0&&(g->touching||(x>=367&&x<=431&&y>=g->y&&y<=g->y+128))){
   g->y=y-32;g->touching=1;
   if(g->y>=225){g->y=225;g->state=2;g->end_time=time;}
   else if(g->y<=50)g->y=50;
  }
 }else g->touching=0;
 if(g->state==2&&time-g->end_time>1.5f){g->active=0;return 1;}
 return 0;
}

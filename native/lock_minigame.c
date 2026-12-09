#include "lock_minigame.h"
#include <string.h>
int zc_lock_minigame_start(ZCLockMinigame *g,const int code[4]){
 if(!g||!code)return 0;
 for(int i=0;i<4;i++)if(code[i]<0||code[i]>9)return 0;
 memset(g,0,sizeof *g);memcpy(g->target,code,sizeof g->target);g->active=1;g->pressed_column=-1;return 1;
}
int zc_lock_minigame_step(ZCLockMinigame *g,float time,float x,float y,int pressed,int cancel){
 if(!g||!g->active)return 0;
 g->pressed_column=-1;g->pressed_direction=0;
 if(cancel&&!g->solved){g->active=0;return -1;}
 if(!g->solved){
  const int positions[4]={301,352,399,444};
  if(pressed)for(int i=0;i<4;i++){
   if(x<positions[i]||x>positions[i]+32)continue;
   int direction=y>=220&&y<=252?1:y>=120&&y<=152?-1:0;
   if(direction){g->digits[i]=(g->digits[i]+direction+10)%10;g->pressed_column=i;g->pressed_direction=direction;}
  }
  int match=1;for(int i=0;i<4;i++)if(g->digits[i]!=g->target[i])match=0;
  if(match){g->solved=1;g->end_time=time;}
 }
 if(g->solved&&time-g->end_time>1.5f){g->active=0;return 1;}
 return 0;
}

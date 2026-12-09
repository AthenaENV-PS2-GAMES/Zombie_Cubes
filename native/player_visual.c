#include "player_visual.h"
#include <math.h>
#include <string.h>
void zc_player_visual_reset(ZCPlayerVisual *v,const ZCGame *g){
 memset(v,0,sizeof *v);v->last_frame=-1;
 v->gun_frame=(zc_power_active(&g->power,4)?3:g->hp==2?1:g->hp==1?2:0)*2;
}
void zc_player_visual_death(void *context,int explosive){ZCPlayerVisual *v=context;v->ashes=explosive!=0;}
void zc_player_visual_hit(void *context){ZCPlayerVisual *v=context;v->active=1;}
int zc_player_visual_step(ZCPlayerVisual *v,const ZCGame *g,float dt){
 if(!isfinite(dt)||dt<0)dt=0;
 int kind=zc_power_active(&g->power,4)?3:g->hp==3?0:g->hp==2?1:g->hp==1?2:-1;
 if(kind>=0)v->gun_frame=kind*2+(g->shot_timer<.1f);
 if(v->active){
  v->time+=dt;int frame=(int)(v->time/.1f);if(frame>9)frame=9;
  if(g->hp==3||g->hp==2)v->last_frame=frame%2;
  else if(g->hp==1)v->last_frame=1+frame%2;
  int body=v->last_frame;
  if((int)(v->time/.1f)>=10){v->active=0;v->time=0;}
  return body;
 }
 return g->hp<=0?(v->ashes?4:-1):zc_power_active(&g->power,4)?3:g->hp>=3?0:3-g->hp;
}

/* Player.render advances this clock only while free hands are visible and
 * gameplay menus are closed; standing still selects frame zero without reset. */
int zc_player_hands_step(ZCPlayerVisual *v,const ZCGame *g,float dt,int moving,int shooting,int stopped){
 if(!isfinite(dt)||dt<0)dt=0;
 if(!shooting&&!stopped)v->hands_time=fmodf(v->hands_time+dt,.5f);
 int kind=zc_power_active(&g->power,4)?3:g->hp>=3?0:g->hp==2?1:2;
 return kind*4+(moving?(int)(v->hands_time/.125f):0);
}

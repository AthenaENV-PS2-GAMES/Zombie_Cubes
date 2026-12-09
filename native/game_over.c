#include "game_over.h"
#include <math.h>
void zc_game_over_reset(ZCGameOver *s){*s=(ZCGameOver){0};}
int zc_game_over_step(ZCGameOver *s,int dead,float delta){
 if(!dead){zc_game_over_reset(s);return 0;}
 int started=!s->active;s->active=1;
 if(isfinite(delta)&&delta>0)s->time=fminf(s->time+delta,6);
 return started;
}
float zc_game_over_banner_alpha(const ZCGameOver *s){
 if(!s->active)return 0;
 float t=s->time;return t<2?t/2:t<3?1:t<5?(5-t)/2:0;
}
float zc_game_over_overlay_alpha(const ZCGameOver *s){
 if(!s->active||s->time<=5)return 0;
 return s->time<5.25f?(s->time-5)*4:1;
}

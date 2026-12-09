#ifndef ZC_PLAYER_VISUAL_H
#define ZC_PLAYER_VISUAL_H
#include "game.h"
typedef struct {float time,hands_time;int active,ashes,last_frame,gun_frame;} ZCPlayerVisual;
int zc_player_hands_step(ZCPlayerVisual *visual,const ZCGame *game,float delta,int moving,int shooting,int stopped);
void zc_player_visual_death(void *context,int explosive);
void zc_player_visual_hit(void *context);
void zc_player_visual_reset(ZCPlayerVisual *visual,const ZCGame *game);
/* Render-time animation, including while paused, as Player.render in the APK. */
int zc_player_visual_step(ZCPlayerVisual *visual,const ZCGame *game,float delta);
#endif

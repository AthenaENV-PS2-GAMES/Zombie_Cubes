#ifndef ZC_KEY_MINIGAME_H
#define ZC_KEY_MINIGAME_H
typedef struct {float y,end_time;int state,touching,active;} ZCKeyMinigame;
void zc_key_minigame_start(ZCKeyMinigame *game);
/* Pointer in original 800x480, Y-up UI coordinates. Returns 1 on success,
 * -1 on allowed cancellation, 0 while active. */
int zc_key_minigame_step(ZCKeyMinigame *game,float time,float pointer_x,float pointer_y,int held,int cancel);
#endif

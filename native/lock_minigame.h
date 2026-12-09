#ifndef ZC_LOCK_MINIGAME_H
#define ZC_LOCK_MINIGAME_H
typedef struct {int digits[4],target[4],solved,active,pressed_column,pressed_direction;float end_time;} ZCLockMinigame;
int zc_lock_minigame_start(ZCLockMinigame *game,const int code[4]);
/* Just-pressed is one pointer press, not held/repeated input. UI is Y-up. */
int zc_lock_minigame_step(ZCLockMinigame *game,float time,float pointer_x,float pointer_y,int pressed,int cancel);
#endif

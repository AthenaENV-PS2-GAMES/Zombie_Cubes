#ifndef ZC_SHOT_EFFECTS_H
#define ZC_SHOT_EFFECTS_H
#include <stdint.h>
typedef struct ZCShotEffect {float x,y,time;struct ZCShotEffect *next;} ZCShotEffect;
typedef struct {ZCShotEffect *head;uint32_t rng;unsigned count;int failed;} ZCShotEffects;
typedef void (*ZCShotDraw)(void *context,int frame,float x,float y);
void zc_shot_effects_init(ZCShotEffects *effects,uint32_t seed);
void zc_shot_effects_clear(ZCShotEffects *effects);
void zc_shot_effects_add(void *context,float x,float y);
void zc_shot_effects_render(ZCShotEffects *effects,float delta,ZCShotDraw draw,void *context);
#endif

#include "shot_effects.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
void zc_shot_effects_init(ZCShotEffects *e,uint32_t seed){memset(e,0,sizeof *e);e->rng=seed?seed:1;}
void zc_shot_effects_clear(ZCShotEffects *e){while(e->head){ZCShotEffect *next=e->head->next;free(e->head);e->head=next;}e->count=0;e->failed=0;}
void zc_shot_effects_add(void *context,float x,float y){
 ZCShotEffects *e=context;if(!e||!isfinite(x)||!isfinite(y))return;
 ZCShotEffect *n=calloc(1,sizeof *n);if(!n){e->failed=1;return;}
 uint32_t r=e->rng;r^=r<<13;r^=r>>17;r^=r<<5;e->rng=r;
 float offset=(float)(r%32);n->x=x+offset;n->y=y+offset;
 ZCShotEffect **tail=&e->head;while(*tail)tail=&(*tail)->next;*tail=n;e->count++;
}
void zc_shot_effects_render(ZCShotEffects *e,float delta,ZCShotDraw draw,void *context){
 if(!isfinite(delta)||delta<0)delta=0;
 ZCShotEffect **link=&e->head;
 while(*link){ZCShotEffect *n=*link;n->time+=delta;
  int frame=n->time>=1?13:(int)(n->time/.035f);
  if(draw)draw(context,frame<10?frame:9,n->x-32,n->y-32);
  if(frame>=13){*link=n->next;free(n);e->count--;if(*link)link=&(*link)->next;continue;}
  link=&n->next;
 }
}

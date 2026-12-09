#include "damage_numbers.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static uint32_t random_bounded(ZCDamageNumbers *n,uint32_t bound){
 uint32_t x;do{x=n->rng;x^=x<<13;x^=x>>17;x^=x<<5;n->rng=x;}while(x<((uint32_t)(0-bound)%bound));return x%bound;
}
void zc_damage_numbers_init(ZCDamageNumbers *n,uint32_t seed){memset(n,0,sizeof *n);n->rng=seed?seed:1;}
void zc_damage_numbers_clear(ZCDamageNumbers *n){while(n->head){ZCDamageNumber *next=n->head->next;free(n->head);n->head=next;}n->count=0;n->failed=0;}
void zc_damage_numbers_add(void *context,float x,float y,float damage,float width,float height){
 ZCDamageNumbers *n=context;if(!n||!isfinite(x)||!isfinite(y)||!isfinite(damage)||damage<=0||!isfinite(width)||!isfinite(height))return;
 ZCDamageNumber *d=calloc(1,sizeof *d);if(!d){n->failed=1;return;}
 d->x=x;d->y=y;d->damage=damage;d->fade_in=1;d->offset_x=width;d->offset_y=height;
 if(width>=1&&height>=1&&width<=9000&&height<=9000){d->offset_x=random_bounded(n,(uint32_t)width);d->offset_y=random_bounded(n,(uint32_t)height);}
 ZCDamageNumber **tail=&n->head;while(*tail)tail=&(*tail)->next;*tail=d;n->count++;
}
void zc_damage_numbers_step(ZCDamageNumbers *n,float delta){
 if(!n||!isfinite(delta)||delta<0)return;
 ZCDamageNumber **link=&n->head;
 while(*link){ZCDamageNumber *d=*link;d->y+=.5f;
  if(d->fade_in){d->alpha+=.1f;if(d->alpha>=1)d->fade_in=0;}
  else {d->alpha-=delta;if(d->alpha<=0){*link=d->next;free(d);n->count--;
    /* Controller's forward index skips the next item after removal. */
    if(*link)link=&(*link)->next;
    continue;
  }}
  link=&d->next;
 }
}
void zc_damage_number_text(float damage,char *text,size_t size){
 if(!text||!size)return;
 if(fmodf(damage,1.f)==0){snprintf(text,size,"%.0f",(double)damage);return;}
 /* Smallest significant-digit count that round-trips this float. */
 for(int digits=1;digits<=9;digits++){snprintf(text,size,"%.*g",digits,(double)damage);if(strtof(text,NULL)==damage)return;}
}

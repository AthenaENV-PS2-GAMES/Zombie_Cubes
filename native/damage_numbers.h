#ifndef ZC_DAMAGE_NUMBERS_H
#define ZC_DAMAGE_NUMBERS_H
#include <stdint.h>
#include <stddef.h>
typedef struct ZCDamageNumber {float x,y,offset_x,offset_y,damage,alpha;int fade_in;struct ZCDamageNumber *next;} ZCDamageNumber;
typedef struct {ZCDamageNumber *head;uint32_t rng;unsigned count;int failed;} ZCDamageNumbers;
void zc_damage_numbers_init(ZCDamageNumbers *numbers,uint32_t seed);
void zc_damage_numbers_clear(ZCDamageNumbers *numbers);
void zc_damage_numbers_add(void *context,float x,float y,float damage,float width,float height);
void zc_damage_numbers_step(ZCDamageNumbers *numbers,float delta);
void zc_damage_number_text(float damage,char *text,size_t size);
#endif

#ifndef ZC_CRAFTING_H
#define ZC_CRAFTING_H
#include <stdint.h>
typedef struct {
 int32_t materials[5],traps[4];uint32_t discovered,opened;
 int32_t item[4];float rise[4],timer[4];
} ZCCrafting;
extern const int zc_house_boxes[4][2];
int zc_crafting_material(int roll);
int zc_crafting_recipe(unsigned selected);
int zc_crafting_make(ZCCrafting *state,unsigned selected);
int zc_crafting_valid(const ZCCrafting *state);
#endif

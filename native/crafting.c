#include "crafting.h"
#include <limits.h>
#include <math.h>
const int zc_house_boxes[4][2]={{608,896},{1440,544},{2400,1344},{1792,1088}};
int zc_crafting_material(int roll){const int items[]={0,1,2,3,3,2,4};return roll>=1&&roll<=7?items[roll-1]:-1;}
int zc_crafting_recipe(unsigned selected){const unsigned recipes[]={5,6,12,28};for(int i=0;i<4;i++)if(selected==recipes[i])return i;return -1;}
int zc_crafting_make(ZCCrafting *s,unsigned selected){
 int recipe=zc_crafting_recipe(selected);if(recipe<0||s->traps[recipe]==INT_MAX)return 0;
 for(int i=0;i<5;i++)if((selected&(1u<<i))&&s->materials[i]<=0)return 0;
 for(int i=0;i<5;i++)if(selected&(1u<<i))s->materials[i]--;
 s->traps[recipe]++;s->discovered|=1u<<recipe;return recipe+1;
}
int zc_crafting_valid(const ZCCrafting *s){
 if(s->discovered&~15u||s->opened&~15u)return 0;
 for(int i=0;i<5;i++)if(s->materials[i]<0)return 0;
 for(int i=0;i<4;i++)if(s->traps[i]<0||s->item[i]<0||s->item[i]>5||!isfinite(s->rise[i])||s->rise[i]<0||s->rise[i]>30||!isfinite(s->timer[i])||s->timer[i]<0)return 0;
 return 1;
}

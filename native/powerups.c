#include "powerups.h"
int zc_power_drop_roll(int roll,int level,int luck){return roll>=1&&roll<=100&&(int64_t)roll<=6+(int64_t)level*2+luck;}
float zc_power_duration(int id,int level){const int base[8]={0,0,15,8,10,0,0,12};return id>=1&&id<=7&&base[id]?base[id]+level*2:0;}
int zc_power_active(const ZCPowerState *s,int id){return s&&id>=1&&id<=7&&(s->active&(1u<<id))!=0;}
int zc_power_collect(ZCPowerState *s,int id,float now){
 if(!s||id<1||id>7)return 0;
 float duration=zc_power_duration(id,s->time_level);
 if(duration){s->ends[id]=now+duration;s->active|=1u<<id;}
 if(id==6)s->armor=2;
 return 1;
}
void zc_power_expire(ZCPowerState *s,float now,int reloading){
 const int ids[4]={2,3,4,7};
 for(int i=0;i<4;i++){int id=ids[i];if(zc_power_active(s,id)&&now>s->ends[id]&&!(id==3&&reloading))s->active&=~(1u<<id);}
}

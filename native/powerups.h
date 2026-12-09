#ifndef ZC_POWERUPS_H
#define ZC_POWERUPS_H
#include <stdint.h>
typedef struct {float ends[8];uint32_t active;int armor,time_level,speed_level,health_level,chance_level,luck;} ZCPowerState;
int zc_power_drop_roll(int roll100,int chance_level,int luck);
float zc_power_duration(int id,int level);
int zc_power_collect(ZCPowerState *state,int id,float now);
void zc_power_expire(ZCPowerState *state,float now,int reloading);
int zc_power_active(const ZCPowerState *state,int id);
#endif
